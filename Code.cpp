/*
Bank Management System - Full C++ Project
Single-file implementation: bank_management.cpp
Features:
 - Create Account
 - Deposit
 - Withdraw
 - Transfer
 - Check Balance
 - Display Account Details
 - Display All Accounts
 - Persistent storage (accounts.txt)
 - Simple authentication (PIN)
 - Input validation
 - OOP design: Account, Bank

Compile: g++ -std=c++17 bank_management.cpp -o bank
Run: ./bank

File format (accounts.txt) CSV:
accNo,name,pin,balance

*/

#include <bits/stdc++.h>
using namespace std;

// ------------------------- Account Class -------------------------
class Account {
private:
    int accNo;
    string name;
    int pin; // simple 4-digit PIN (for demo only)
    double balance;

public:
    Account() : accNo(0), name(""), pin(0), balance(0.0) {}
    Account(int accNo, const string &name, int pin, double balance)
        : accNo(accNo), name(name), pin(pin), balance(balance) {}

    // Getters
    int getAccNo() const { return accNo; }
    string getName() const { return name; }
    int getPin() const { return pin; }
    double getBalance() const { return balance; }

    // Setters
    void setName(const string &n) { name = n; }
    void setPin(int p) { pin = p; }
    void setBalance(double b) { balance = b; }

    // Operations
    void deposit(double amount) {
        if (amount <= 0) throw runtime_error("Deposit amount must be positive");
        balance += amount;
    }

    void withdraw(double amount) {
        if (amount <= 0) throw runtime_error("Withdraw amount must be positive");
        if (amount > balance) throw runtime_error("Insufficient balance");
        balance -= amount;
    }

    string serialize() const {
        // CSV-safe simplistic serialization: accNo,name,pin,balance
        // Note: name should not contain commas in this simple format.
        ostringstream oss;
        oss << accNo << "," << escapeCommas(name) << "," << pin << "," << fixed << setprecision(2) << balance;
        return oss.str();
    }

    static Account deserialize(const string &line) {
        // parse CSV accNo,name,pin,balance
        vector<string> parts = splitCSV(line);
        if (parts.size() < 4) throw runtime_error("Corrupt account record");
        int acc = stoi(parts[0]);
        string nm = unescapeCommas(parts[1]);
        int p = stoi(parts[2]);
        double b = stod(parts[3]);
        return Account(acc, nm, p, b);
    }

    void display() const {
        cout << "----------------------------\n";
        cout << "Account Number : " << accNo << '\n';
        cout << "Name           : " << name << '\n';
        cout << "Balance        : ";
        cout.setf(ios::fixed); cout<<setprecision(2)<<balance<<"\n";
        cout << "----------------------------\n";
    }

private:
    // helper functions for naive CSV escaping (replace ',' with '\\,' )
    static string escapeCommas(const string &s) {
        string out;
        for (char c : s) {
            if (c == ',') out.push_back('\\');
            out.push_back(c);
        }
        return out;
    }
    static string unescapeCommas(const string &s) {
        string out;
        bool esc = false;
        for (size_t i = 0; i < s.size(); ++i) {
            if (!esc && s[i] == '\\') { esc = true; continue; }
            out.push_back(s[i]);
            esc = false;
        }
        return out;
    }
    static vector<string> splitCSV(const string &s) {
        vector<string> parts;
        string cur;
        bool escaped = false;
        for (size_t i = 0; i < s.size(); ++i) {
            char c = s[i];
            if (!escaped && c == ',') {
                parts.push_back(cur);
                cur.clear();
            } else if (!escaped && c == '\\') {
                escaped = true; // next char is literal
            } else {
                cur.push_back(c);
                escaped = false;
            }
        }
        parts.push_back(cur);
        return parts;
    }
};

// ------------------------- Bank Class -------------------------
class Bank {
private:
    vector<Account> accounts;
    string storageFile;

public:
    Bank(const string &filename = "accounts.txt") : storageFile(filename) {
        loadFromFile();
    }

    ~Bank() {
        saveToFile();
    }

    bool accountExists(int accNo) const {
        return (findAccountIndex(accNo) != -1);
    }

    void createAccount(int accNo, const string &name, int pin, double initialBalance) {
        if (accNo <= 0) throw runtime_error("Account number must be positive");
        if (accountExists(accNo)) throw runtime_error("Account number already exists");
        if (pin < 1000 || pin > 9999) throw runtime_error("PIN must be a 4-digit number");
        Account a(accNo, name, pin, initialBalance);
        accounts.push_back(a);
        cout << "Account created successfully.\n";
        saveToFile();
    }

    void deposit(int accNo, double amount) {
        int idx = findAccountIndex(accNo);
        if (idx == -1) throw runtime_error("Account not found");
        accounts[idx].deposit(amount);
        cout << "Deposit successful. New balance: ";
        cout.setf(ios::fixed); cout<<setprecision(2)<<accounts[idx].getBalance()<<"\n";
        saveToFile();
    }

    void withdraw(int accNo, int pin, double amount) {
        int idx = authenticate(accNo, pin);
        accounts[idx].withdraw(amount);
        cout << "Withdrawal successful. New balance: ";
        cout.setf(ios::fixed); cout<<setprecision(2)<<accounts[idx].getBalance()<<"\n";
        saveToFile();
    }

    void transfer(int fromAcc, int fromPin, int toAcc, double amount) {
        int idxFrom = authenticate(fromAcc, fromPin);
        int idxTo = findAccountIndex(toAcc);
        if (idxTo == -1) throw runtime_error("Destination account not found");
        if (amount <= 0) throw runtime_error("Transfer amount must be positive");
        accounts[idxFrom].withdraw(amount);
        accounts[idxTo].deposit(amount);
        cout << "Transfer successful. New balance of sender: ";
        cout.setf(ios::fixed); cout<<setprecision(2)<<accounts[idxFrom].getBalance()<<"\n";
        saveToFile();
    }

    void displayAccount(int accNo, int pin) const {
        int idx = findAccountIndex(accNo);
        if (idx == -1) throw runtime_error("Account not found");
        if (accounts[idx].getPin() != pin) throw runtime_error("Authentication failed: wrong PIN");
        accounts[idx].display();
    }

    void displayAll() const {
        if (accounts.empty()) {
            cout << "No accounts to display.\n";
            return;
        }
        for (const auto &a : accounts) a.display();
    }

private:
    int findAccountIndex(int accNo) const {
        for (size_t i = 0; i < accounts.size(); ++i)
            if (accounts[i].getAccNo() == accNo) return (int)i;
        return -1;
    }

    int authenticate(int accNo, int pin) {
        int idx = findAccountIndex(accNo);
        if (idx == -1) throw runtime_error("Account not found");
        if (accounts[idx].getPin() != pin) throw runtime_error("Authentication failed: wrong PIN");
        return idx;
    }

    void loadFromFile() {
        ifstream fin(storageFile);
        if (!fin) return; // no file yet
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            try {
                Account a = Account::deserialize(line);
                accounts.push_back(a);
            } catch (...) {
                // ignore malformed lines
            }
        }
    }

    void saveToFile() const {
        ofstream fout(storageFile, ios::trunc);
        for (const auto &a : accounts) {
            fout << a.serialize() << '\n';
        }
    }
};

// ------------------------- Utility functions -------------------------
static void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

static int readInt(const string &prompt) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x) { clearInput(); return x; }
        cout << "Invalid input. Please enter a number.\n";
        clearInput();
    }
}

static double readDouble(const string &prompt) {
    double x;
    while (true) {
        cout << prompt;
        if (cin >> x) { clearInput(); return x; }
        cout << "Invalid input. Please enter a number.\n";
        clearInput();
    }
}

static string readLine(const string &prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

// ------------------------- main (UI) -------------------------
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Bank bank("accounts.txt");
    cout << "===== Bank Management System (C++) =====\n";

    while (true) {
        cout << "\nMenu:\n";
        cout << "1. Create Account\n";
        cout << "2. Deposit\n";
        cout << "3. Withdraw\n";
        cout << "4. Transfer\n";
        cout << "5. Check Account Details\n";
        cout << "6. Display All Accounts\n";
        cout << "7. Exit\n";

        int choice = readInt("Enter choice: ");

        try {
            if (choice == 1) {
                int acc = readInt("Enter new account number: ");
                string name = readLine("Enter account holder name: ");
                int pin = readInt("Set 4-digit PIN: ");
                double bal = readDouble("Enter initial balance: ");
                bank.createAccount(acc, name, pin, bal);
            } else if (choice == 2) {
                int acc = readInt("Enter account number: ");
                double amt = readDouble("Enter deposit amount: ");
                bank.deposit(acc, amt);
            } else if (choice == 3) {
                int acc = readInt("Enter account number: ");
                int pin = readInt("Enter PIN: ");
                double amt = readDouble("Enter withdraw amount: ");
                bank.withdraw(acc, pin, amt);
            } else if (choice == 4) {
                int from = readInt("Enter your account number: ");
                int pin = readInt("Enter your PIN: ");
                int to = readInt("Enter destination account number: ");
                double amt = readDouble("Enter transfer amount: ");
                bank.transfer(from, pin, to, amt);
            } else if (choice == 5) {
                int acc = readInt("Enter account number: ");
                int pin = readInt("Enter PIN: ");
                bank.displayAccount(acc, pin);
            } else if (choice == 6) {
                bank.displayAll();
            } else if (choice == 7) {
                cout << "Saving data and exiting...\n";
                break;
            } else {
                cout << "Invalid choice. Try again.\n";
            }
        } catch (const exception &ex) {
            cout << "Error: " << ex.what() << "\n";
        }
    }

    return 0;
}
