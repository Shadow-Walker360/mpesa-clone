#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
using namespace std;

struct Transaction {
    string type;
    double amount;
};

struct User {
    string name;
    string id;
    string pin;
    double balance;
    vector<Transaction> history;
};

// ================= Persistence =================
void saveUsers(const vector<User>& users) {
    ofstream fout("users.txt");
    for (auto &u : users) {
        fout << u.name << "," << u.id << "," << u.pin << "," << u.balance << endl;
        for (auto &t : u.history) {
            fout << "T:" << t.type << "," << t.amount << endl;
        }
        fout << "END\n";
    }
    fout.close();
}

vector<User> loadUsers() {
    vector<User> users;
    ifstream fin("users.txt");
    if (!fin) return users;

    string line;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        User u;
        getline(ss, u.name, ',');
        getline(ss, u.id, ',');
        getline(ss, u.pin, ',');
        ss >> u.balance;

        // load transactions until END
        while (getline(fin, line) && line != "END") {
            if (line.rfind("T:", 0) == 0) {
                string tline = line.substr(2);
                stringstream ts(tline);
                Transaction t;
                getline(ts, t.type, ',');
                ts >> t.amount;
                u.history.push_back(t);
            }
        }
        users.push_back(u);
    }
    fin.close();
    return users;
}

// ================= Utility =================
int findUser(const vector<User>& users, const string& id) {
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i].id == id) return i;
    }
    return -1;
}

// ================= PDF Export =================
void exportPDF(const User& u) {
    string filename = u.id + "_statement.pdf";
    ofstream pdf(filename, ios::binary);

    // Very simple PDF header
    pdf << "%PDF-1.4\n";
    pdf << "1 0 obj << /Type /Catalog /Pages 2 0 R >> endobj\n";
    pdf << "2 0 obj << /Type /Pages /Kids [3 0 R] /Count 1 >> endobj\n";
    pdf << "3 0 obj << /Type /Page /Parent 2 0 R /MediaBox [0 0 600 800] "
           "/Contents 4 0 R /Resources << >> >> endobj\n";

    // Content stream
    ostringstream content;
    content << "BT /F1 12 Tf 50 750 Td (User Statement) Tj ET\n";
    content << "BT /F1 10 Tf 50 730 Td (Name: " << u.name << ") Tj ET\n";
    content << "BT /F1 10 Tf 50 715 Td (ID: " << u.id << ") Tj ET\n";
    content << "BT /F1 10 Tf 50 700 Td (Balance: " << u.balance << ") Tj ET\n";
    content << "BT /F1 10 Tf 50 680 Td (Transactions:) Tj ET\n";

    int y = 660;
    for (auto &t : u.history) {
        content << "BT /F1 10 Tf 50 " << y << " Td ("
                << t.type << " : " << t.amount << ") Tj ET\n";
        y -= 15;
        if (y < 50) break; // prevent overflow
    }

    string contStr = content.str();
    pdf << "4 0 obj << /Length " << contStr.size() << " >> stream\n";
    pdf << contStr;
    pdf << "endstream endobj\n";

    // Font object
    pdf << "5 0 obj << /Type /Font /Subtype /Type1 /BaseFont /Helvetica >> endobj\n";

    // Cross-reference table
    pdf << "xref\n0 6\n0000000000 65535 f \n";
    pdf << "0000000010 00000 n \n0000000060 00000 n \n0000000117 00000 n \n";
    pdf << "0000000225 00000 n \n0000000400 00000 n \n";
    pdf << "trailer << /Root 1 0 R /Size 6 >>\nstartxref\n500\n%%EOF";

    pdf.close();
    cout << "PDF statement saved as: " << filename << endl;
}

// ================= Main =================
int main() {
    vector<User> users = loadUsers();

    cout << "--- C++ M-Pesa Clone ---\n";
    cout << "1. Register\n2. Login\nChoice: ";
    int option; cin >> option;

    int currentUser = -1;

    if (option == 1) {
        User u;
        cout << "Enter your name: ";
        cin >> u.name;
        cout << "Enter your ID: ";
        cin >> u.id;
        cout << "Choose a 4-digit PIN: ";
        cin >> u.pin;
        u.balance = 500.0;
        users.push_back(u);
        currentUser = users.size() - 1;
        cout << "Registration successful! Now login with your ID.\n";
    } else if (option == 2) {
        string id, pin;
        cout << "Enter ID: "; cin >> id;
        int idx = findUser(users, id);
        if (idx == -1) { cout << "User not found.\n"; return 0; }
        cout << "Enter PIN: "; cin >> pin;
        if (pin == users[idx].pin) {
            cout << "Login successful. Welcome " << users[idx].name << "!\n";
            currentUser = idx;
        } else {
            cout << "Wrong PIN.\n";
            return 0;
        }
    } else {
        cout << "Invalid option.\n";
        return 0;
    }

    // If logged in
    int choice;
    while (true && currentUser != -1) {
        cout << "\n--- USSD MENU ---\n";
        cout << "1. Airtime\n2. Mobile Money\n3. Data Bundles\n";
        cout << "4. My Transactions\n5. Export PDF Statement\n";
        cout << "6. Change PIN\n7. Exit\nChoice: ";
        cin >> choice;

        User &u = users[currentUser];

        switch (choice) {
            case 1: {
                double amt; cout << "Enter airtime amount: "; cin >> amt;
                if (amt <= u.balance) {
                    u.balance -= amt;
                    u.history.push_back({"Airtime", amt});
                    cout << "Airtime bought: " << amt << ". Balance: " << u.balance << endl;
                } else cout << "Insufficient balance.\n";
                break;
            }
            case 2: {
                cout << "1. Send Money\n2. Withdraw\n3. Check Balance\n";
                int sub; cin >> sub;
                double amt;
                if (sub == 1) {
                    cout << "Enter amount: "; cin >> amt;
                    if (amt <= u.balance) {
                        u.balance -= amt;
                        u.history.push_back({"Send", amt});
                        cout << "Sent " << amt << ". Balance: " << u.balance << endl;
                    } else cout << "Insufficient.\n";
                } else if (sub == 2) {
                    cout << "Enter withdraw amount: "; cin >> amt;
                    if (amt <= u.balance) {
                        u.balance -= amt;
                        u.history.push_back({"Withdraw", amt});
                        cout << "Withdrew " << amt << ". Balance: " << u.balance << endl;
                    } else cout << "Insufficient.\n";
                } else if (sub == 3) {
                    cout << "Your balance: " << u.balance << endl;
                }
                break;
            }
            case 3: {
                cout << "1. Daily (20)\n2. Weekly (100)\n3. Monthly (300)\n";
                int sub; cin >> sub;
                double amt = (sub==1?20:(sub==2?100:300));
                string type = (sub==1?"DailyBundle":(sub==2?"WeeklyBundle":"MonthlyBundle"));
                if (amt <= u.balance) {
                    u.balance -= amt;
                    u.history.push_back({type, amt});
                    cout << type << " bought. Balance: " << u.balance << endl;
                } else cout << "Insufficient funds.\n";
                break;
            }
            case 4: {
                cout << "--- Transaction History ---\n";
                for (auto &t : u.history) cout << t.type << " : " << t.amount << endl;
                if (u.history.empty()) cout << "No transactions.\n";
                break;
            }
            case 5:
                exportPDF(u);
                break;
            case 6: {
                string oldPin, newPin;
                cout << "Enter old PIN: "; cin >> oldPin;
                if (oldPin == u.pin) {
                    cout << "Enter new PIN: "; cin >> newPin;
                    u.pin = newPin;
                    cout << "PIN changed successfully.\n";
                } else cout << "Wrong PIN.\n";
                break;
            }
            case 7:
                saveUsers(users);
                cout << "Goodbye!\n";
                return 0;
            default:
                cout << "Invalid.\n";
        }
    }
}
