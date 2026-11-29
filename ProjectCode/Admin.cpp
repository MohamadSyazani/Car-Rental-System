#include "Admin.h"
#include "DBConnection.h"
#include "CarManagement.h"
#include "RentalManagement.h"
#include "Customer.h"
#include "PaymentManagement.h"
#include "MaintenanceManagement.h"
#include "ReportGeneration.h"
#include "Utils.h"
#include "Global.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits> 
#include <string>
#include <mariadb/conncpp.hpp>

using namespace std;

extern string currentAdminID;
extern string currentUserRole;
extern string currentUserName;

string generateAdminID(const string& role) {
    string prefix;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    if (role == "Manager") prefix = "M";
    else if (role == "Staff") prefix = "S";
    else return "";

    try {
        con = connectDB();
        con->setSchema("carrental");
        stmt = con->prepareStatement(
            "SELECT Administrator_ID FROM Administrators WHERE Administrator_ID LIKE ? ORDER BY CAST(SUBSTR(Administrator_ID, 2) AS SIGNED) DESC LIMIT 1"
        );
        stmt->setString(1, prefix + "%");
        res = stmt->executeQuery();
        int nextIdNum = 1;
        if (res->next()) {
            string lastId = std::string(res->getString("Administrator_ID").c_str());
            string numPart = lastId.substr(1);
            nextIdNum = stoi(numPart) + 1;
        }
        delete res; delete stmt; delete con;
        stringstream ss;
        ss << prefix << setfill('0') << setw(2) << nextIdNum;
        return ss.str();
    }
    catch (sql::SQLException& e) {
        cerr << "ID Generation Error: " << e.what() << endl;
        pauseSystem(); // Pause untuk error handling
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
        return "";
    }
}

void registerAdmin() {
    string name, pass, role;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    system("cls");
    cout << "\n=======================================";
    cout << "\n     NEW ADMINISTRATOR REGISTRATION";
    cout << "\n     (Press '0' at Name to Cancel)";
    cout << "\n=======================================\n";
    cout << "Enter Full Name : ";
    getline(cin, name);

    if (name == "0") {
        cout << "\n[!] Registration cancelled.\n";
        pauseSystem();
        return;
    }

    while (true) {
        cout << "Enter Password (Min 7 chars, Caps, Num, Special) or '0' to cancel: ";
        cin >> pass;
        if (pass == "0") {
            cout << "\n[!] Registration cancelled.\n";
            pauseSystem();
            return;
        }
        if (isPasswordStrong(pass)) break;
        cout << "\n[!] Password does not meet criteria. Please try again.\n";
    }

    while (true) {
        cout << "Enter Role (Manager or Staff) or '0' to cancel: ";
        cin >> role;
        if (role == "0") {
            cout << "\n[!] Registration cancelled.\n";
            pauseSystem();
            return;
        }
        if (role == "manager" || role == "Manager") { role = "Manager"; break; }
        else if (role == "staff" || role == "Staff") { role = "Staff"; break; }
        else cout << "\n[!] Invalid role. Please enter 'Manager' or 'Staff'.\n";
    }

    string newAdminId = generateAdminID(role);
    if (newAdminId.empty()) {
        cout << "\nRegistration Failed! Could not generate a valid ID.\n";
        pauseSystem();
        return;
    }

    try {
        con = connectDB();
        con->setSchema("carrental");
        stmt = con->prepareStatement("INSERT INTO Administrators (Administrator_ID, Username, Password, Role) VALUES (?, ?, ?, ?)");
        stmt->setString(1, newAdminId);
        stmt->setString(2, name);
        stmt->setString(3, pass);
        stmt->setString(4, role);
        stmt->executeUpdate();

        cout << "\n====================================\n";
        cout << "Registration Successful!\n";
        cout << "Admin ID : " << newAdminId << "\n";
        cout << "Role     : " << role << "\n";
        cout << "====================================\n";
        pauseSystem(); // Pause selepas berjaya
        delete stmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "Registration Error: " << e.what() << endl;
        pauseSystem(); // Pause untuk error handling
        if (stmt) delete stmt;
        if (con) delete con;
    }
}

bool loginAdmin() {
    string adminId, pass;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // Tambah loop untuk paksa Admin stay jika salah
        system("cls");
        cout << "\n===============================================";
        cout << "\n                ADMIN LOGIN";
        cout << "\n   (Press '0' at Administrator ID to Cancel)";
        cout << "\n===============================================\n";
        cout << "Administrator ID : ";
        cin >> adminId;

        if (adminId == "0") {
            cout << "\nLogin cancelled. Returning to main menu...\n";
            pauseSystem();
            return false;
        }

        cout << "Password: ";
        cin >> pass;

        try {
            con = connectDB();
            con->setSchema("carrental");
            stmt = con->prepareStatement("SELECT Username, Role FROM Administrators WHERE Administrator_ID = ? AND Password = ?");
            stmt->setString(1, adminId);
            stmt->setString(2, pass);
            res = stmt->executeQuery();

            if (res->next()) {
                // --- JIKA BERJAYA ---
                currentAdminID = adminId;
                currentUserRole = res->getString("Role").c_str();
                string loggedInUsername = res->getString("Username").c_str();

                cout << "\n====================================\n";
                cout << "Login Successful!\n";
                cout << "Welcome, " << loggedInUsername << "!\n";
                cout << "Role: " << currentUserRole << "\n";
                cout << "====================================\n";

                cout << "\nPress Enter to enter Dashboard...";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cin.get();

                delete res; delete stmt; delete con;

                adminMainMenu(); // Masuk ke dashboard admin

                // Reset sesi selepas logout dari dashboard
                currentAdminID = "";
                currentUserRole = "";
                return true;
            }
            else {
                // --- JIKA GAGAL (Salah ID/Pass) ---
                cout << "\n[!] Login Failed! Incorrect ID or password.\n";
                cout << "Please try again or press '0' to cancel.\n";
                pauseSystem();

                // Bersihkan pointer sebelum loop pusing balik (mencegah memory leak)
                delete res; delete stmt; delete con;
                res = nullptr; stmt = nullptr; con = nullptr;

                continue; // Pusing balik ke atas untuk minta input ID semula
            }
        }
        catch (sql::SQLException& e) {
            cerr << "\nLogin Error: " << e.what() << endl;
            pauseSystem();
            if (res) delete res;
            if (stmt) delete stmt;
            if (con) delete con;
            return false;
        }
    }
}

void adminMenu() {
    int choice;
    do {
        system("cls");
        cout << "\n=========== ADMINISTRATOR MENU ===========\n";
        cout << "1. Register Administrator\n";
        cout << "2. Login Administrator\n";
        cout << "0. Back to Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem(); // Pause untuk invalid input
            continue;
        }

        switch (choice) {
        case 1: registerAdmin(); break;
        case 2: loginAdmin(); break;
        case 0: cout << "\nReturning to the Main Application Menu...\n"; pauseSystem(); break;
        default: cout << "Invalid choice! Try again.\n"; pauseSystem();
        }
    } while (choice != 0);
}

void adminMainMenu() {
    int choice;
    string assignedCustomers = "None";

    // 1. Ambil senarai ID pelanggan yang ditugaskan kepada staf ini
    try {
        sql::Connection* con = connectDB();
        con->setSchema("carrental");

        // Mengambil semua Customer_ID dan menggabungkannya dengan koma
        sql::PreparedStatement* pstmt = con->prepareStatement(
            "SELECT GROUP_CONCAT(Customer_ID SEPARATOR ', ') AS CustList "
            "FROM customer WHERE Administrator_ID = ?"
        );
        pstmt->setString(1, currentAdminID);
        sql::ResultSet* res = pstmt->executeQuery();

        if (res->next()) {
            // Jika ada data, ambil string hasil gabungan
            string list = res->getString("CustList").c_str();
            if (!list.empty()) assignedCustomers = list;
        }

        delete res; delete pstmt; delete con;
    }
    catch (sql::SQLException& e) {
        assignedCustomers = "Error Loading Data";
    }

    do {
        system("cls");
        cout << "\n\n======== ADMIN MENU ========\n";
        cout << "Logged in as     : " << currentAdminID << " (" << currentUserRole << ")\n";
        cout << "Assigned Customer: " << assignedCustomers << "\n";
        cout << "------------------------------------\n";

        cout << "1. Car Management\n";
        cout << "2. Customer Management\n";
        cout << "3. Rental Management\n";
        cout << "4. Payment Management\n";
        cout << "5. Maintenance Management\n";
        if (currentUserRole == "Manager") 
            cout << "6. Report Generation\n";
        cout << "0. Log Out\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem();
            continue;
        }

        switch (choice) {
        case 1: carManagementMenu(); break;
        case 2: customerManagementMenu(); break;
        case 3: rentalManagementMenuAdmin(); break;
        case 4: paymentManagementMenuAdmin(); break;
        case 5: maintenanceManagementMenuAdmin(); break;
        case 6:
            if (currentUserRole == "Manager") reportGenerationMenu();
            else { cout << "\n[!] Access Denied!\n"; pauseSystem(); }
            break;
        case 0: cout << "\nLogging out...\n"; pauseSystem(); break;
        default: cout << "\nInvalid choice!\n"; pauseSystem();
        }
    } while (choice != 0);
}

void customerManagementMenu() {
    int choice;
    do {
        system("cls");
        cout << "\n\n====== CUSTOMER MANAGEMENT MENU ======\n";
        cout << "1. View All Customer Details\n";
        cout << "0. Back to Admin Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input!\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem();
            continue;
        }
        switch (choice) {
        case 1: viewAllCustomers(); break;
        case 0: break;
        default: cout << "\nInvalid choice!\n"; pauseSystem();
        }
    } while (choice != 0);
}

void viewAllCustomers() {
    system("cls");
    cout << "\n--- ALL CUSTOMER RECORDS (MANAGED BY STAFF) ---\n";
    sql::Connection* con = nullptr;
    sql::Statement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");
        stmt = con->createStatement();
        res = stmt->executeQuery("SELECT c.Customer_ID, c.Name, c.ContactNumber, c.LicenseDetails, a.Username AS StaffName FROM Customer c LEFT JOIN Administrators a ON c.Administrator_ID = a.Administrator_ID ORDER BY c.Customer_ID");

        if (!res->next()) {
            cout << "No customer records found in the database.\n";
            pauseSystem(); // Pause jika tiada data
            delete res; delete stmt; delete con;
            return;
        }

        cout << setfill('-') << setw(120) << "" << endl;
        cout << setfill(' ') << left << setw(12) << "CUST ID" << setw(25) << "CUSTOMER NAME" << setw(15) << "CONTACT NO." << setw(25) << "LICENSE DETAILS" << setw(20) << "MANAGED BY (STAFF)" << endl;
        cout << setfill('-') << setw(120) << "" << endl;

        do {
            string staff = res->getString("StaffName").length() > 0 ? res->getString("StaffName").c_str() : "Not Assigned";
            cout << setfill(' ') << left << setw(12) << res->getString("Customer_ID").c_str() << setw(25) << res->getString("Name").c_str() << setw(15) << res->getString("ContactNumber").c_str() << setw(25) << res->getString("LicenseDetails").c_str() << setw(20) << staff << endl;
        } while (res->next());

        cout << setfill('-') << setw(120) << "" << endl;
        pauseSystem(); // Pause sebelum keluar function
        delete res; delete stmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "\nError viewing customers: " << e.what() << endl;
        pauseSystem(); // Pause untuk error handling
        if (res) delete res; if (stmt) delete stmt; if (con) delete con;
    }
}