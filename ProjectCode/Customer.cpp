#include "Customer.h"
#include "CarManagement.h" 
#include "DBConnection.h"
#include "Admin.h"
#include "RentalManagement.h"
#include "PaymentManagement.h"
#include "ReportGeneration.h"
#include "Utils.h"
#include "Global.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <limits> 
#include <mariadb/conncpp.hpp>
#include <string>

extern std::string currentCustomerID;

using namespace std;

void pauseCustomer() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

string generateCustomerID() {
    string prefix = "CU";
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");

        stmt = con->prepareStatement(
            "SELECT Customer_ID FROM Customer WHERE Customer_ID LIKE 'CU%' ORDER BY CAST(SUBSTR(Customer_ID, 3) AS SIGNED) DESC LIMIT 1"
        );

        res = stmt->executeQuery();
        int nextIdNum = 1;

        if (res->next()) {
            string lastId = std::string(res->getString("Customer_ID").c_str());
            string numPart = lastId.substr(2);
            nextIdNum = stoi(numPart) + 1;
        }

        delete res; delete stmt; delete con;

        stringstream ss;
        ss << prefix << setfill('0') << setw(3) << nextIdNum;
        return ss.str();
    }
    catch (sql::SQLException& e) {
        cerr << "Customer ID Generation Error: " << e.what() << endl;
        pauseCustomer(); // Pause Error
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
        return "";
    }
}

void registerCustomer() {
    string name, pass, contact, license;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    system("cls");
    cout << "\n==========================================";
    cout << "\n       NEW CUSTOMER REGISTRATION";
    cout << "\n    (Press '0' at Name to Cancel)";
    cout << "\n==========================================\n";

    cout << "Enter Full Name: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, name);

    if (name == "0") {
        cout << "\n[!] Registration cancelled\n";
        pauseCustomer(); // Pause Cancellation
        return;
    }

    while (true) {
        cout << "Enter Contact Number (Min 10 digits): ";
        cin >> contact;
        if (contact == "0") return;
        bool isAllDigits = true;
        for (char c : contact) { if (!isdigit(c)) isAllDigits = false; }

        if (contact.length() >= 10 && isAllDigits) break;
        cout << "[!] Error: Must be digits only and at least 10 characters long.\n";
    }

    while (true) {
        cout << "Enter License Details (e.g., A12345678): ";
        cin >> license;
        if (license == "0") return;

        bool nextEightAreDigits = true;
        if (license.length() == 9) {
            for (int i = 1; i <= 8; i++) {
                if (!isdigit(license[i])) { nextEightAreDigits = false; break; }
            }
        }

        if (license.length() == 9 && isupper(license[0]) && nextEightAreDigits) break;
        cout << "[!] Error: Invalid format! Must be 1 Capital Letter followed by 8 Digits.\n";
    }

    while (true) {
        cout << "Create Password: ";
        cin >> pass;
        if (pass == "0") return;
        if (isPasswordStrong(pass)) break;
    }

    string newCustomerId = generateCustomerID();

    try {
        con = connectDB();
        con->setSchema("carrental");

        string assignedAdmin = "";
        string queryAdmin =
            "SELECT a.Administrator_ID, COUNT(c.Customer_ID) AS TotalCustomer "
            "FROM Administrators a "
            "LEFT JOIN Customer c ON a.Administrator_ID = c.Administrator_ID "
            "WHERE a.Role = 'Staff' "
            "GROUP BY a.Administrator_ID "
            "ORDER BY TotalCustomer ASC LIMIT 1";

        pstmt = con->prepareStatement(queryAdmin);
        res = pstmt->executeQuery();

        if (res->next()) {
            assignedAdmin = res->getString("Administrator_ID").c_str();
        }
        else {
            sql::Statement* stmtBackup = con->createStatement();
            sql::ResultSet* resBackup = stmtBackup->executeQuery("SELECT Administrator_ID FROM Administrators LIMIT 1");
            if (resBackup->next()) assignedAdmin = resBackup->getString("Administrator_ID").c_str();
            delete resBackup; delete stmtBackup;
        }
        delete res; delete pstmt;

        pstmt = con->prepareStatement(
            "INSERT INTO Customer (Customer_ID, Administrator_ID, Name, ContactNumber, LicenseDetails, Password) "
            "VALUES (?, ?, ?, ?, ?, ?)"
        );

        pstmt->setString(1, newCustomerId);
        pstmt->setString(2, assignedAdmin);
        pstmt->setString(3, name);
        pstmt->setString(4, contact);
        pstmt->setString(5, license);
        pstmt->setString(6, pass);
        pstmt->executeUpdate();

        cout << "\n------------------------------------------";
        cout << "\n   REGISTRATION SUCCESSFUL!";
        cout << "\n------------------------------------------";
        cout << "\nYour Customer ID    : " << newCustomerId;
        cout << "\nAssigned Staff (AM) : " << assignedAdmin;
        cout << "\n------------------------------------------\n";

        pauseCustomer(); // Pause Success
        delete pstmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "\nRegistration Error: " << e.what() << endl;
        pauseCustomer(); // Pause Error
        if (pstmt) delete pstmt;
        if (con) delete con;
    }
}

bool loginCustomer() {
    string customerId, pass;
    string loggedInName = "";
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // Tambah loop untuk paksa user stay kalau salah
        system("cls");
        cout << "\n==========================================";
        cout << "\n             CUSTOMER LOGIN";
        cout << "\n   (Press '0' at Customer ID to Cancel)";
        cout << "\n==========================================\n";
        cout << "Customer ID : ";
        cin >> customerId;

        if (customerId == "0") {
            cout << "\nLogin cancelled. \n";
            pauseCustomer();
            return false; // Keluar ke menu sebelum ini
        }

        cout << "Password: ";
        cin >> pass;

        try {
            con = connectDB();
            con->setSchema("carrental");

            stmt = con->prepareStatement(
                "SELECT Name FROM Customer WHERE Customer_ID = ? AND Password = ?"
            );

            stmt->setString(1, customerId);
            stmt->setString(2, pass);

            res = stmt->executeQuery();

            if (res->next()) {
                // --- JIKA BERJAYA ---
                loggedInName = res->getString("Name").c_str();
                currentCustomerID = customerId;

                cout << "\n====================================\n";
                cout << "          Login Successful!\n";
                cout << "Welcome back, " << loggedInName << " (ID: " << customerId << ")!\n";
                cout << "====================================\n";

                cout << "\nPress Enter to enter Dashboard...";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cin.get();

                delete res; delete stmt; delete con;

                customerMainMenu(); // Masuk ke dashboard

                currentCustomerID = "";
                return true; // Keluar dari function selepas logout dari dashboard
            }
            else {
                // --- JIKA SALAH ID/PASS ---
                cout << "\n[!] Login Failed! Incorrect ID or password.\n";
                cout << "Please try again or press '0' to cancel.";
                pauseCustomer();

                // Bersihkan pointer sebelum loop pusing balik
                delete res; delete stmt; delete con;
                res = nullptr; stmt = nullptr; con = nullptr;

                continue; // Pusing balik ke atas (stay kat tempat sama)
            }
        }
        catch (sql::SQLException& e) {
            cerr << "\nLogin Error: " << e.what() << endl;
            pauseCustomer();
            if (res) delete res;
            if (stmt) delete stmt;
            if (con) delete con;
            return false;
        }
    }
}

void customerMainMenu() {
    int choice;

    do {
        system("cls");
        cout << "\n\n======== CUSTOMER MAIN MENU ========\n";
        cout << "Logged in as  : " << currentCustomerID << "\n";
        cout << "------------------------------------\n";

        cout << "1. View Available Cars\n";
        cout << "2. Rent Car\n";
        cout << "3. View Rent Request Status\n";
        cout << "4. Make Payment\n";
        cout << "5. View Payment History\n";
        cout << "0. Log Out\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\n[!] Invalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseCustomer();
            continue;
        }

        switch (choice) {
        case 1: viewAllCars(false, true); break;
        case 2: rentCar(); break;
        case 3: viewRentStatus(currentCustomerID); break;
        case 4: makePayment(currentCustomerID); break;
        case 5: viewPaymentHistory(currentCustomerID); break;
        case 0: break;
        default:
            cout << "\n[!] Invalid choice!\n";
            pauseCustomer();
        }
    } while (choice != 0);
}

void customerMenu() {
    int choice;
    do {
        system("cls");
        cout << "\n=========== CUSTOMER MENU ===========\n";
        cout << "1. Register New Customer\n";
        cout << "2. Login Customer\n";
        cout << "0. Back to Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseCustomer();
            continue;
        }

        switch (choice) {
        case 1: registerCustomer(); break;
        case 2: loginCustomer(); break;
        case 0: cout << "\nReturning to the Main Application Menu...\n"; pauseCustomer(); break;
        default: cout << "Invalid choice! Try again.\n"; pauseCustomer();
        }
    } while (choice != 0);
}