#error "gate proof: this line must stop the build"
// BankLite - console bank account manager in C++
//
// Money is kept as whole cents in a 64-bit integer, never as a floating point
// number, so adding 0.10 and 0.20 gives exactly 0.30.
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

typedef long long Cents;

struct Account {
    int id;
    string name;
    Cents balance;  // in cents
    vector<string> history;
};

vector<Account> accounts;
int nextId = 1001;
const string FILE_NAME = "banklite.db";
const Cents MAX_AMOUNT = 1000000000000LL;  // 10,000,000,000.00

string money(Cents cents) {
    string sign;
    unsigned long long v;
    if (cents < 0) { sign = "-"; v = (unsigned long long)(-(cents + 1)) + 1ULL; }
    else { v = (unsigned long long)cents; }
    ostringstream o;
    o << sign << (v / 100) << '.' << setw(2) << setfill('0') << (v % 100);
    return o.str();
}

// Strict money parser: digits with at most two decimals, nothing else.
bool parseMoney(const string& text, Cents& out) {
    if (text.empty()) return false;
    Cents whole = 0;
    int frac = 0, digitsAfterDot = 0;
    bool seenDot = false, seenDigit = false;
    for (char ch : text) {
        if (ch >= '0' && ch <= '9') {
            seenDigit = true;
            if (!seenDot) {
                whole = whole * 10 + (ch - '0');
                if (whole > MAX_AMOUNT) return false;
            } else {
                if (digitsAfterDot == 2) return false;
                frac = frac * 10 + (ch - '0');
                ++digitsAfterDot;
            }
        } else if (ch == '.' && !seenDot) {
            seenDot = true;
        } else {
            return false;
        }
    }
    if (!seenDigit) return false;
    while (digitsAfterDot < 2) { frac *= 10; ++digitsAfterDot; }
    Cents total = whole * 100 + frac;
    if (total > MAX_AMOUNT) return false;
    out = total;
    return true;
}

// Older files wrote balances as floating point text, which can look like
// "1e+06" for a million. Read those without dropping the account.
bool parseMoneyLegacy(const string& text, Cents& out) {
    if (parseMoney(text, out)) return true;
    if (text.empty()) return false;
    size_t used = 0;
    try {
        double value = stod(text, &used);
        if (used != text.size()) return false;
        if (!isfinite(value)) return false;
        double cents = value * 100.0;
        if (cents > (double)MAX_AMOUNT || cents < 0) return false;
        out = (Cents)llround(cents);
        return true;
    } catch (...) {
        return false;
    }
}

bool parseInt(const string& text, int& out) {
    if (text.empty() || text.size() > 9) return false;
    int value = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') return false;
        value = value * 10 + (ch - '0');
    }
    out = value;
    return true;
}

bool validName(const string& name) {
    if (name.empty()) return false;
    for (char ch : name)
        if (ch == '|' || ch == '\n' || ch == '\r') return false;
    return true;
}

// Writes a temporary file and renames it over the old one, so a crash or a
// full disk can never leave a half written or empty banklite.db behind.
bool save() {
    const string tempName = FILE_NAME + ".tmp";
    {
        ofstream out(tempName, ios::trunc);
        if (!out) {
            cout << "Refused: could not open " << tempName << " for writing; the data file was left as it was\n";
            return false;
        }
        for (auto& a : accounts) {
            out << a.id << '|' << a.name << '|' << money(a.balance) << '\n';
            for (auto& h : a.history) out << "  " << h << '\n';
            out << ".\n";
        }
        out.flush();
        if (!out) {
            out.close();
            remove(tempName.c_str());
            cout << "Refused: writing " << tempName << " failed; the data file was left as it was\n";
            return false;
        }
    }
    if (rename(tempName.c_str(), FILE_NAME.c_str()) != 0) {
        remove(tempName.c_str());
        cout << "Refused: could not replace " << FILE_NAME << "; the data file was left as it was\n";
        return false;
    }
    return true;
}

// Returns false when the file exists but cannot be read, so the caller never
// overwrites data it failed to load.
bool load() {
    ifstream in(FILE_NAME);
    if (!in) {
        // No file yet is a fresh start; a file we cannot open is not.
        FILE* probe = fopen(FILE_NAME.c_str(), "r");
        if (!probe) return errno == ENOENT;
        fclose(probe);
        return false;
    }
    string line;
    while (getline(in, line)) {
        if (line.empty() || line == ".") continue;
        if (line.rfind("  ", 0) == 0) {
            if (!accounts.empty()) accounts.back().history.push_back(line.substr(2));
            continue;
        }
        stringstream ss(line);
        string id, name, bal;
        getline(ss, id, '|');
        getline(ss, name, '|');
        getline(ss, bal, '|');
        if (id.empty() || name.empty()) continue;
        int accountId = 0;
        Cents balance = 0;
        if (!parseInt(id, accountId)) continue;
        if (!parseMoneyLegacy(bal, balance)) continue;
        Account a;
        a.id = accountId;
        a.name = name;
        a.balance = balance;
        accounts.push_back(a);
        if (a.id >= nextId) nextId = a.id + 1;
    }
    if (in.bad()) return false;
    return true;
}

Account* findAccount(int id) {
    for (auto& a : accounts)
        if (a.id == id) return &a;
    return nullptr;
}

void createAccount(const string& name, Cents first) {
    Account a{nextId++, name, first, {}};
    a.history.push_back("account opened with " + money(first));
    accounts.push_back(a);
    cout << "Account created. ID: " << a.id << "  balance: " << money(first) << "\n";
}

void deposit(int id, Cents amount) {
    Account* a = findAccount(id);
    if (!a) { cout << "Refused: no account with ID " << id << "\n"; return; }
    if (amount <= 0) { cout << "Refused: amount must be more than 0.00\n"; return; }
    if (a->balance > MAX_AMOUNT - amount) {
        cout << "Refused: the balance on [" << a->id << "] " << a->name << " would pass "
             << money(MAX_AMOUNT) << "\n";
        return;
    }
    a->balance += amount;
    a->history.push_back("deposit +" + money(amount));
    cout << "Deposited " << money(amount) << " into [" << a->id << "] " << a->name
         << ". Balance: " << money(a->balance) << "\n";
}

void withdraw(int id, Cents amount) {
    Account* a = findAccount(id);
    if (!a) { cout << "Refused: no account with ID " << id << "\n"; return; }
    if (amount <= 0) { cout << "Refused: amount must be more than 0.00\n"; return; }
    if (amount > a->balance) {
        cout << "Refused: withdrawal of " << money(amount) << " is more than the balance of "
             << money(a->balance) << " on [" << a->id << "] " << a->name << "\n";
        a->history.push_back("refused withdrawal " + money(amount) + " (over balance)");
        return;
    }
    a->balance -= amount;
    a->history.push_back("withdraw -" + money(amount));
    cout << "Withdrew " << money(amount) << " from [" << a->id << "] " << a->name
         << ". Balance: " << money(a->balance) << "\n";
}

void show(int id) {
    Account* a = findAccount(id);
    if (!a) { cout << "Refused: no account with ID " << id << "\n"; return; }
    cout << "[" << a->id << "] " << a->name << "  balance: " << money(a->balance) << "\n";
    for (auto& h : a->history) cout << "   - " << h << "\n";
}

void list() {
    if (accounts.empty()) { cout << "No accounts yet.\n"; return; }
    cout << left << setw(6) << "ID" << setw(21) << "Name" << right << setw(12) << "Balance" << "\n";
    cout << "----------------------------------------\n";
    for (auto& a : accounts)
        cout << left << setw(6) << a.id << setw(21) << a.name << right << setw(12) << money(a.balance) << "\n";
}

void help() {
    cout << "BankLite - console bank account manager\n"
         << "Usage: ./banklite <command> [arguments]\n\n"
         << "  open <name> <amount>      open an account with a first deposit\n"
         << "  deposit <id> <amount>     add money to an account\n"
         << "  withdraw <id> <amount>    take money out; refused if it is more than the balance\n"
         << "  show <id>                 one account with its full history\n"
         << "  list                      every account and its balance\n"
         << "  help                      this text\n\n"
         << "Amounts are digits with up to two decimals, for example 25 or 25.50.\n"
         << "Data is kept in banklite.db next to the program.\n";
}

int main(int argc, char** argv) {
    if (!load()) {
        cout << "Refused: " << FILE_NAME << " exists but could not be read; nothing was changed\n";
        return 1;
    }
    if (argc < 2) { help(); return 0; }
    string cmd = argv[1];
    if (cmd == "help") { help(); return 0; }
    if (cmd == "list") { list(); return 0; }
    if (cmd == "show") {
        int id = 0;
        if (argc < 3) { cout << "Usage: show <id>\n"; return 1; }
        if (!parseInt(argv[2], id)) {
            cout << "Refused: '" << argv[2] << "' is not an account ID (numbers only)\n";
            return 1;
        }
        show(id);
        return 0;
    }
    if (cmd == "open") {
        Cents amount = 0;
        if (argc < 4) { cout << "Usage: open <name> <amount>\n"; return 1; }
        if (!validName(argv[2])) {
            cout << "Refused: the name cannot be empty and cannot contain | or a line break\n";
            return 1;
        }
        if (!parseMoney(argv[3], amount)) {
            cout << "Refused: '" << argv[3] << "' is not an amount (digits with up to two decimals, no minus sign)\n";
            return 1;
        }
        createAccount(argv[2], amount);
        return save() ? 0 : 1;
    }
    if (cmd == "deposit" || cmd == "withdraw") {
        int id = 0;
        Cents amount = 0;
        if (argc < 4) { cout << "Usage: " << cmd << " <id> <amount>\n"; return 1; }
        if (!parseInt(argv[2], id)) {
            cout << "Refused: '" << argv[2] << "' is not an account ID (numbers only)\n";
            return 1;
        }
        if (!parseMoney(argv[3], amount)) {
            cout << "Refused: '" << argv[3] << "' is not an amount (digits with up to two decimals, no minus sign)\n";
            return 1;
        }
        if (cmd == "deposit") deposit(id, amount); else withdraw(id, amount);
        return save() ? 0 : 1;
    }
    cout << "Unknown command: " << cmd << "\n";
    help();
    return 1;
}
