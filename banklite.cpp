// BankLite - console bank account manager in C++
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

struct Account {
    int id;
    string name;
    double balance;
    vector<string> history;
};

vector<Account> accounts;
int nextId = 1001;
const string FILE_NAME = "banklite.db";

string money(double v) {
    ostringstream o;
    o << fixed << setprecision(2) << v;
    return o.str();
}

void save() {
    ofstream out(FILE_NAME);
    for (auto& a : accounts) {
        out << a.id << '|' << a.name << '|' << a.balance << '\n';
        for (auto& h : a.history) out << "  " << h << '\n';
        out << ".\n";
    }
}

void load() {
    ifstream in(FILE_NAME);
    if (!in) return;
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
        Account a;
        a.id = stoi(id);
        a.name = name;
        a.balance = stod(bal);
        accounts.push_back(a);
        if (a.id >= nextId) nextId = a.id + 1;
    }
}

Account* findAccount(int id) {
    for (auto& a : accounts)
        if (a.id == id) return &a;
    return nullptr;
}

void createAccount(const string& name, double first) {
    Account a{nextId++, name, first, {}};
    a.history.push_back("account opened with " + money(first));
    accounts.push_back(a);
    cout << "Account created. ID: " << a.id << "  balance: " << money(first) << "\n";
}

void deposit(int id, double amount) {
    Account* a = findAccount(id);
    if (!a) { cout << "Refused: no account with ID " << id << "\n"; return; }
    if (amount <= 0) { cout << "Refused: amount must be more than 0.00\n"; return; }
    a->balance += amount;
    a->history.push_back("deposit +" + money(amount));
    cout << "Deposited " << money(amount) << " into [" << a->id << "] " << a->name
         << ". Balance: " << money(a->balance) << "\n";
}

void withdraw(int id, double amount) {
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
         << "Data is kept in banklite.db next to the program.\n";
}

int main(int argc, char** argv) {
    load();
    if (argc < 2) { help(); return 0; }
    string cmd = argv[1];
    if (cmd == "help") { help(); return 0; }
    if (cmd == "open") {
        if (argc < 4) { cout << "Usage: open <name> <amount>\n"; return 1; }
        createAccount(argv[2], stod(argv[3]));
    } else if (cmd == "deposit") {
        if (argc < 4) { cout << "Usage: deposit <id> <amount>\n"; return 1; }
        deposit(stoi(argv[2]), stod(argv[3]));
    } else if (cmd == "withdraw") {
        if (argc < 4) { cout << "Usage: withdraw <id> <amount>\n"; return 1; }
        withdraw(stoi(argv[2]), stod(argv[3]));
    } else if (cmd == "show") {
        if (argc < 3) { cout << "Usage: show <id>\n"; return 1; }
        show(stoi(argv[2]));
    } else if (cmd == "list") {
        list();
    } else {
        cout << "Unknown command: " << cmd << "\n";
        help();
        return 1;
    }
    save();
    return 0;
}
