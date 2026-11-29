#include "MaintenanceManagement.h"
#include "PaymentManagement.h"
#include "DBConnection.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <string>
#include <vector>
#include "Admin.h"
#include "CarManagement.h"
#include "RentalManagement.h"
#include "Customer.h"
#include "ReportGeneration.h"
#include "Global.h"
#include "Utils.h"
#include <mariadb/conncpp.hpp>

using namespace std;

sql::Connection* connectDB();

string generateMaintenanceID() {
    string prefix = "V";
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");
        stmt = con->prepareStatement(
            "SELECT Maintenance_ID FROM Maintenance WHERE Maintenance_ID LIKE 'V%' ORDER BY CAST(SUBSTR(Maintenance_ID, 2) AS SIGNED) DESC LIMIT 1"
        );

        res = stmt->executeQuery();
        int nextIdNum = 1;

        if (res->next()) {
            string lastId = string(res->getString("Maintenance_ID").c_str());
            string numPart = lastId.substr(1);
            nextIdNum = stoi(numPart) + 1;
        }
        delete res; delete stmt; delete con;

        stringstream ss;
        ss << prefix << setfill('0') << setw(3) << nextIdNum;
        return ss.str();
    }
    catch (sql::SQLException& e) {
        cerr << "Maintenance ID Generation Error: " << e.what() << endl;
        pauseSystem(); // Error Handling Pause
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
        return "";
    }
}

void displayMaintenanceTable(sql::Connection* con, const string& carId) {
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    string sqlQuery;

    // KEMASKINI: Menukar ORDER BY kepada Maintenance_ID ASC
    if (carId.empty()) {
        sqlQuery = "SELECT m.Maintenance_ID, m.Car_ID, c.Model, m.ServiceDate, m.Description, m.Cost "
            "FROM Maintenance m JOIN Car c ON m.Car_ID = c.Car_ID "
            "ORDER BY m.Maintenance_ID ASC";
        pstmt = con->prepareStatement(sqlQuery);
    }
    else {
        sqlQuery = "SELECT m.Maintenance_ID, m.Car_ID, c.Model, m.ServiceDate, m.Description, m.Cost "
            "FROM Maintenance m JOIN Car c ON m.Car_ID = c.Car_ID "
            "WHERE m.Car_ID = ? ORDER BY m.Maintenance_ID ASC";
        pstmt = con->prepareStatement(sqlQuery);
        pstmt->setString(1, carId);
    }

    try {
        res = pstmt->executeQuery();

        if (!res->next()) {
            cout << "\n[!] No maintenance records found for CAR ID: " << (carId.empty() ? "all" : carId) << ".\n";
            pauseSystem(); //
            if (res) delete res;
            if (pstmt) delete pstmt;
            return;
        }

        cout << setfill('-') << setw(110) << "" << endl;
        cout << setfill(' ') << left
            << setw(15) << "MAIN ID"
            << setw(10) << "CAR ID"
            << setw(20) << "CAR MODEL"
            << setw(15) << "DATE"
            << setw(35) << "DESCRIPTION"
            << setw(9) << "COST (RM)" << endl;
        cout << setfill('-') << setw(110) << "" << endl;

        do {
            cout << setfill(' ') << left
                << setw(15) << res->getString("Maintenance_ID")
                << setw(10) << res->getString("Car_ID")
                << setw(20) << res->getString("Model")
                << setw(15) << res->getString("ServiceDate")
                << setw(35) << res->getString("Description")
                << "RM " << fixed << setprecision(2) << res->getDouble("Cost")
                << endl;
        } while (res->next());

        cout << setfill('-') << setw(110) << "" << endl;
        pauseSystem(); // Memberi peluang user melihat data sebelum kembali ke loop carian
    }
    catch (sql::SQLException& e) {
        cerr << "Error displaying maintenance records: " << e.what() << endl;
        pauseSystem(); //
    }

    if (res) delete res;
    if (pstmt) delete pstmt;
}

void addMaintenanceRecord() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string newId = generateMaintenanceID();
    string carId, serviceDate, description;
    double cost;
    char confirmation;

    while (true) { // LOOP: Kekal di sini sehingga ID sah ditemui
        system("cls");
        cout << "\n----- ADD NEW MAINTENANCE RECORD -----\n";
        cout << "\nNew Maintenance ID: " << newId << "\n";

        // Paparkan senarai kereta untuk rujukan admin
        viewAllCars(true);

        cout << "Enter Car ID (or press '0' to cancel): ";
        cin >> carId;

        if (carId == "0") return;

        try {
            con = connectDB();
            con->setSchema("carrental");

            // SEMAKAN: Adakah ID wujud dalam database?
            pstmt = con->prepareStatement("SELECT Car_ID FROM Car WHERE Car_ID = ? AND isDeleted = 0");
            pstmt->setString(1, carId);
            res = pstmt->executeQuery();

            if (res->next()) {
                // ID DITEMUI: Keluar dari gelung untuk proses seterusnya
                delete res; delete pstmt;
                break;
            }
            else {
                // ID TIDAK DITEMUI: Papar ralat mesra pengguna
                cout << "\n[!] Error: Car ID " << carId << " not found in the system.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue; // Pusing balik minta ID baru
            }
        }
        catch (sql::SQLException& e) {
            cerr << "\nDatabase Error: " << e.what() << endl;
            pauseSystem();
            return;
        }
    }

    // --- PROSES SETERUSNYA JIKA ID SAH ---
    while (true) {
        cout << "Enter Service Date (YYYY-MM-DD) [0 to cancel]: ";
        cin >> serviceDate;
        if (serviceDate == "0") return;
        if (serviceDate.length() != 10) {
            cout << "[!] Invalid format. Please use YYYY-MM-DD.\n";
            continue;
        }
        break;
    }

    cout << "Enter Description/Service Details: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, description);

    cout << "Enter Maintenance Cost (RM): ";
    if (!(cin >> cost)) {
        cout << "\n[!] Invalid cost input.\n";
        cin.clear(); pauseSystem(); return;
    }

    cout << "\nConfirm adding this record? (y/n): ";
    cin >> confirmation;

    if (confirmation == 'y' || confirmation == 'Y') {
        try {
            // Gunakan 'con' yang sedia ada
            pstmt = con->prepareStatement("INSERT INTO Maintenance (Maintenance_ID, Car_ID, ServiceDate, Description, Cost) VALUES (?, ?, ?, ?, ?)");
            pstmt->setString(1, newId);
            pstmt->setString(2, carId);
            pstmt->setString(3, serviceDate);
            pstmt->setString(4, description);
            pstmt->setDouble(5, cost);
            pstmt->executeUpdate();
            delete pstmt;

            // Tukar status kereta secara automatik
            pstmt = con->prepareStatement("UPDATE Car SET Status = 'Unavailable' WHERE Car_ID = ?");
            pstmt->setString(1, carId);
            pstmt->executeUpdate();

            cout << "\n====================================\n";
            cout << "Maintenance Record " << newId << " Added Successfully!\n";
            cout << "Car " << carId << " status updated to 'Unavailable'.\n";
            cout << "====================================\n";
            pauseSystem();
            delete pstmt; delete con;
        }
        catch (sql::SQLException& e) {
            cerr << "\nDatabase Error: " << e.what() << endl;
            pauseSystem();
        }
    }
}

void editMaintenanceRecord() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string idToEdit, newCarId, newDescription, newCostStr, newDateStr;

    while (true) { // Kekal di sini sehingga user tekan 0
        system("cls");
        cout << "\n----- EDIT MAINTENANCE RECORD -----\n";

        try {
            con = connectDB(); con->setSchema("carrental");
            displayMaintenanceTable(con, "");

            cout << "\nEnter Maintenance ID to edit (or '0' to cancel): ";
            cin >> idToEdit;

            if (idToEdit == "0") { delete con; return; } // Kembali ke menu

            pstmt = con->prepareStatement("SELECT Car_ID, ServiceDate, Description, Cost FROM Maintenance WHERE Maintenance_ID = ?");
            pstmt->setString(1, idToEdit);
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[!] Error: Maintenance ID " << idToEdit << " not found.\n";
                pauseSystem(); delete res; delete pstmt; delete con; continue;
            }

            // Simpan data lama
            string currentCarId = res->getString("Car_ID").c_str();
            string currentDate = res->getString("ServiceDate").c_str();
            string currentDesc = res->getString("Description").c_str();
            double currentCost = res->getDouble("Cost");

            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\n[Current Car ID: " << currentCarId << "]\nEnter New Car ID (Enter to skip): ";
            getline(cin, newCarId);
            cout << "[Current Date: " << currentDate << "]\nEnter New Date (Enter to skip): ";
            getline(cin, newDateStr);
            cout << "[Current Description: " << currentDesc << "]\nEnter New Description (Enter to skip): ";
            getline(cin, newDescription);
            cout << "[Current Cost: RM" << fixed << setprecision(2) << currentCost << "]\nEnter New Cost (Enter to skip): ";
            getline(cin, newCostStr);

            string finalCarId = newCarId.empty() ? currentCarId : newCarId;
            string finalDate = newDateStr.empty() ? currentDate : newDateStr;
            string finalDesc = newDescription.empty() ? currentDesc : newDescription;
            double finalCost = newCostStr.empty() ? currentCost : stod(newCostStr);

            cout << "\nConfirm update for " << idToEdit << "? (y/n): ";
            char conf; cin >> conf;

            if (conf == 'y' || conf == 'Y') {
                delete pstmt;
                pstmt = con->prepareStatement("UPDATE Maintenance SET Car_ID = ?, ServiceDate = ?, Description = ?, Cost = ? WHERE Maintenance_ID = ?");
                pstmt->setString(1, finalCarId);
                pstmt->setString(2, finalDate);
                pstmt->setString(3, finalDesc);
                pstmt->setDouble(4, finalCost);
                pstmt->setString(5, idToEdit);
                pstmt->executeUpdate();
                cout << "\n[Success] Record updated successfully.\n";
            }
            pauseSystem();
            delete res; delete pstmt; delete con;
            // Loop akan berpusing semula untuk ID seterusnya
        }
        catch (sql::SQLException& e) {
            cerr << "\n[!] Error: " << e.what() << endl;
            pauseSystem(); if (con) delete con; return;
        }
    }
}

void viewMaintenanceRecords() {
    sql::Connection* con = nullptr;
    string carIdToSearch;

    while (true) { // Kekal di sini sehingga user tekan 0
        system("cls");
        cout << "\n===============================================";
        cout << "\n          VIEW MAINTENANCE RECORDS";
        cout << "\n         (Press Enter to view all)";
        cout << "\n        (Type '0' to return to menu)";
        cout << "\n===============================================\n";

        cout << "Enter Car ID to search : ";
        if (cin.peek() == '\n') cin.ignore();
        getline(cin, carIdToSearch);

        if (carIdToSearch == "0") return; // Kembali ke menu

        try {
            con = connectDB(); con->setSchema("carrental");

            if (!carIdToSearch.empty()) {
                sql::PreparedStatement* pstmt = con->prepareStatement("SELECT COUNT(*) FROM Car WHERE Car_ID = ? AND isDeleted = 0");
                pstmt->setString(1, carIdToSearch);
                sql::ResultSet* res = pstmt->executeQuery();
                res->next();
                if (res->getInt(1) == 0) {
                    cout << "\n[!] Error: Car ID " << carIdToSearch << " not found.\n";
                    pauseSystem(); delete res; delete pstmt; delete con; continue;
                }
                delete res; delete pstmt;
            }

            displayMaintenanceTable(con, carIdToSearch);
            delete con;
            // Padam 'break' di sini supaya pentadbir boleh cari ID lain terus
        }
        catch (sql::SQLException& e) {
            cerr << "\nDB Error: " << e.what() << endl;
            pauseSystem(); if (con) delete con; return;
        }
    }
}

void removeCarFromMaintenance() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string maintenanceId;

    try {
        con = connectDB();
        con->setSchema("carrental");

        // Guna loop untuk benarkan user cuba lagi jika ID salah
        while (true) {
            system("cls");
            cout << "\n----- REMOVE CAR FROM MAINTENANCE -----\n";

            string query = "SELECT m.Maintenance_ID, c.Car_ID, c.Model, c.PlateNumber, c.Status FROM Car c JOIN Maintenance m ON c.Car_ID = m.Car_ID WHERE c.Status = 'Unavailable' AND m.Maintenance_ID = (SELECT MAX(m2.Maintenance_ID) FROM Maintenance m2 WHERE m2.Car_ID = c.Car_ID)";
            pstmt = con->prepareStatement(query);
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "No cars with 'Unavailable' status found in maintenance records.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                return;
            }

            // Papar Jadual
            cout << setfill('-') << setw(85) << "" << endl;
            cout << setfill(' ') << left << setw(15) << "MAINT ID" << setw(15) << "CAR ID" << setw(20) << "PLATE NO" << setw(20) << "MODEL" << setw(15) << "STATUS" << endl;
            cout << setfill('-') << setw(85) << "" << endl;

            do {
                cout << setfill(' ') << left << setw(15) << res->getString("Maintenance_ID") << setw(15) << res->getString("Car_ID") << setw(20) << res->getString("PlateNumber") << setw(20) << res->getString("Model") << setw(15) << res->getString("Status") << endl;
            } while (res->next());
            cout << setfill('-') << setw(85) << "" << endl;

            delete res; delete pstmt; res = nullptr; pstmt = nullptr;

            cout << "\nEnter Maintenance ID to release (or press '0' to cancel): ";
            cin >> maintenanceId;

            if (maintenanceId == "0") {
                cout << "\n[!] Operation cancelled.\n";
                pauseSystem();
                delete con;
                return;
            }

            // Proses Update
            pstmt = con->prepareStatement("UPDATE Car SET Status = 'Available' WHERE Car_ID = (SELECT Car_ID FROM Maintenance WHERE Maintenance_ID = ?) AND Status = 'Unavailable'");
            pstmt->setString(1, maintenanceId);
            int rowsAffected = pstmt->executeUpdate();

            if (rowsAffected > 0) {
                cout << "\n[Success] Car linked to Maintenance ID " << maintenanceId << " is now Available.\n";
                pauseSystem();
                delete pstmt; delete con;
                return; // Berjaya, keluar dari fungsi dan balik ke menu
            }
            else {
                cout << "\n[!] Error: Maintenance ID '" << maintenanceId << "' not found. Sila cuba lagi.\n";
                delete pstmt; pstmt = nullptr; // Padam pstmt supaya boleh loop semula
                pauseSystem();
                // Loop akan bermula semula dari 'while(true)'
            }
        }
    }
    catch (sql::SQLException& e) {
        cerr << "\nUpdate Error: " << e.what() << endl;
        pauseSystem();
        if (con) delete con;
    }
}

void viewUnavailableCars() {
    sql::Connection* con = nullptr;
    sql::Statement* stmt = nullptr;
    sql::ResultSet* res = nullptr;
    system("cls");
    cout << "\n--- LIST OF UNAVAILABLE CARS ---\n";

    try {
        con = connectDB();
        con->setSchema("carrental");
        stmt = con->createStatement();
        res = stmt->executeQuery("SELECT Car_ID, PlateNumber, Model, Status, PricePerDay FROM Car WHERE Status = 'Unavailable' AND isDeleted = 0 ORDER BY Car_ID");

        if (!res->next()) {
            cout << "No cars currently have 'Unavailable' status.\n";
            pauseSystem(); // Info/Empty Pause
            delete res; delete stmt; delete con;
            return;
        }

        cout << setfill('-') << setw(100) << "" << endl;
        cout << setfill(' ') << left << setw(15) << "CAR ID" << setw(15) << "PLATE NO." << setw(35) << "MODEL" << setw(15) << "STATUS" << setw(10) << "PRICE/DAY" << endl;
        cout << setfill('-') << setw(100) << "" << endl;

        do {
            cout << setfill(' ') << left << setw(15) << res->getString("Car_ID") << setw(15) << res->getString("PlateNumber") << setw(35) << res->getString("Model") << setw(15) << res->getString("Status") << "RM" << setw(8) << fixed << setprecision(2) << res->getDouble("PricePerDay") << endl;
        } while (res->next());
        cout << setfill('-') << setw(100) << "" << endl;

        pauseSystem(); // Display Pause
        delete res; delete stmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "\n[!] Error: " << e.what() << endl;
        pauseSystem(); // Error Handling Pause
        if (res) delete res; if (stmt) delete stmt; if (con) delete con;
    }
}

void deleteMaintenanceRecord() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string idToDelete;
    char confirmation;

    while (true) { // Kekal dalam loop sehingga tekan 0
        system("cls");
        cout << "\n----- DELETE MAINTENANCE RECORD -----\n";

        try {
            con = connectDB(); //
            con->setSchema("carrental");

            // Papar jadual supaya user boleh nampak Maintenance ID yang ada
            displayMaintenanceTable(con, "");

            cout << "\nEnter Maintenance ID to delete (or '0' to cancel): ";
            cin >> idToDelete;

            if (idToDelete == "0") {
                delete con;
                return; // Balik ke menu
            }

            // CARIAN BERDASARKAN MAINTENANCE ID
            // Gunakan alias 'm' dan 'c' untuk elakkan ralat 'ambiguous' pada Car_ID
            pstmt = con->prepareStatement(
                "SELECT m.Maintenance_ID, m.Car_ID, c.Status "
                "FROM Maintenance m "
                "JOIN Car c ON m.Car_ID = c.Car_ID "
                "WHERE m.Maintenance_ID = ?"
            );
            pstmt->setString(1, idToDelete);
            res = pstmt->executeQuery();

            if (!res->next()) {
                // Jika Maintenance ID tidak wujud
                cout << "\n[!] Error: Maintenance ID '" << idToDelete << "' not found. Sila cuba lagi.\n";
                pauseSystem(); //
                delete res; delete pstmt; delete con;
                res = nullptr; pstmt = nullptr; con = nullptr;
                continue; // Pusing balik minta ID semula
            }

            // Jika jumpa, simpan data kereta berkaitan
            string carId = res->getString("Car_ID").c_str();
            string status = res->getString("Status").c_str();

            delete res; delete pstmt;
            res = nullptr; pstmt = nullptr;

            cout << "\nConfirm delete Maintenance ID " << idToDelete << "? (y/n): ";
            cin >> confirmation;

            if (confirmation == 'y' || confirmation == 'Y') {
                // Proses pemadaman kekal dari database
                pstmt = con->prepareStatement("DELETE FROM Maintenance WHERE Maintenance_ID = ?");
                pstmt->setString(1, idToDelete);
                pstmt->executeUpdate();

                cout << "\n[Success] Record " << idToDelete << " has been deleted.\n";
                delete pstmt; pstmt = nullptr;

                // Jika kereta tersebut Unavailable, tanya untuk set semula kepada Available
                if (status == "Unavailable") {
                    cout << "\nSet car " << carId << " back to 'Available'? (y/n): ";
                    cin >> confirmation;
                    if (confirmation == 'y' || confirmation == 'Y') {
                        pstmt = con->prepareStatement("UPDATE Car SET Status = 'Available' WHERE Car_ID = ?");
                        pstmt->setString(1, carId);
                        pstmt->executeUpdate();
                        cout << "[Status Updated] Car " << carId << " is now Available.\n";
                        delete pstmt; pstmt = nullptr;
                    }
                }
            }
            else {
                cout << "\n[!] Deletion cancelled for " << idToDelete << ".\n";
            }

            pauseSystem(); //
            delete con; con = nullptr;
            // Loop pusing semula untuk benarkan pemadaman ID lain
        }
        catch (sql::SQLException& e) {
            cerr << "\n[!] DB Error: " << e.what() << endl;
            pauseSystem();
            if (res) delete res; if (pstmt) delete pstmt; if (con) delete con;
            return;
        }
    }
}

void maintenanceManagementMenuAdmin() {
    int choice;
    do {
        system("cls");
        cout << "\n\n====== MAINTENANCE MANAGEMENT MENU (ADMIN) ======\n";
        cout << "1. Add New Maintenance Record\n";
        cout << "2. Edit Maintenance Record\n";
        cout << "3. View Maintenance Records (by Car ID)\n";
        cout << "4. Remove Car From Maintenance\n";
        cout << "5. View Unavailable Car\n";
        cout << "6. Delete Maintenance Record\n";
        cout << "0. Back to Admin Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem(); // Error Input Pause
            continue;
        }

        switch (choice) {
        case 1:
            addMaintenanceRecord();
            break;
        case 2:
            editMaintenanceRecord();
            break;
        case 3:
            viewMaintenanceRecords();
            break;
        case 4:
            removeCarFromMaintenance();
            break;
        case 5:
            viewUnavailableCars();
            break;
        case 6:
            deleteMaintenanceRecord();
            break;
        case 0:
            cout << "\nReturning to Admin Main Menu.\n";
            break;
        default:
            cout << "\nInvalid choice! Please select an option from 0 to 6.\n";
            pauseSystem(); // Error Choice Pause
        }
    } while (choice != 0);
}