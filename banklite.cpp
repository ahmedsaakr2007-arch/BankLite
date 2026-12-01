// BankLite - console bank account manager in C++
#include <fstream>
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

void save() {
    ofstream out(FILE_NAME);
    for (auto& a : accounts) {
        out << a.id << '|' << a.name << '|' << a.balance << '\n';
        for (auto& h : a.history) out << "  " << h << '\n';
        out << ".\n";
    }
}

Account* findAccount(int id) {
    for (auto& a : accounts)
        if (a.id == id) return &a;
    return nullptr;
}

void createAccount(const string& name, double first) {
    Account a{nextId++, name, first, {}};
    a.history.push_back("account opened with " + to_string(first));
    accounts.push_back(a);
    cout << "Account created. ID: " << a.id << "\n";
}

bool deposit(int id, double amount) {
    Account* a = findAccount(id);
    if (!a || amount <= 0) return false;
    a->balance += amount;
    a->history.push_back("deposit +" + to_string(amount));
    return true;
}

bool withdraw(int id, double amount) {
    Account* a = findAccount(id);
    if (!a || amount <= 0 || amount > a->balance) return false;
    a->balance -= amount;
    a->history.push_back("withdraw -" + to_string(amount));
    return true;
}

void show(const Account& a) {
    cout << "[" << a.id << "] " << a.name << "  balance: " << a.balance << "\n";
    for (auto& h : a.history) cout << "   - " << h << "\n";
}

int main() {
    createAccount("Ahmed Sakr", 500);
    deposit(1001, 250);
    withdraw(1001, 100);
    withdraw(1001, 10000); // refused: over balance
    for (auto& a : accounts) show(a);
    save();
    cout << "Saved " << accounts.size() << " account(s) to " << FILE_NAME << "\n";
    return 0;
}
