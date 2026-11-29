#include "CarManagement.h"
#include "DBConnection.h"
#include "Admin.h"
#include "Customer.h"
#include "RentalManagement.h"
#include "ReportGeneration.h"
#include "Utils.h"
#include "Global.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <limits> 
#include <mariadb/conncpp.hpp>
#include <string>

using namespace std;

string generateCarID() {
    string prefix = "CR";
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");

        stmt = con->prepareStatement(
            "SELECT Car_ID FROM Car WHERE Car_ID LIKE 'CR%' ORDER BY CAST(SUBSTR(Car_ID, 3) AS SIGNED) DESC LIMIT 1"
        );

        res = stmt->executeQuery();
        int nextIdNum = 1;

        if (res->next()) {
            string lastId = std::string(res->getString("Car_ID").c_str());
            string numPart = lastId.substr(2);
            nextIdNum = stoi(numPart) + 1;
        }

        stringstream ss;
        ss << prefix << setfill('0') << setw(3) << nextIdNum;

        delete res; delete stmt; delete con;
        return ss.str();

    }
    catch (sql::SQLException& e) {
        cerr << "Car ID Generation Error: " << e.what() << endl;
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
        return "";
    }
}

void addCar() {
    string plateNumber, model, status;
    double pricePerDay;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    string carId = generateCarID();

    if (carId.empty()) {
        cout << "\n[!] Error: Could not generate a valid Car ID. Aborting operation.\n";
        pauseSystem(); // Pause Error
        return;
    }

    system("cls");
    cout << "\n----- Add New Car -----\n";
    cout << "Generated Car ID: " << carId << endl;

    try {
        con = connectDB();
        con->setSchema("carrental");

        bool plateExists = true;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        while (plateExists) {
            cout << "Enter Plate Number (e.g., VCP 1234) [0 to cancel]: ";
            getline(cin, plateNumber);

            if (plateNumber == "0") {
                cout << "\nAdd car operation cancelled. Returning to Car Management Menu...\n";
                pauseSystem(); // Pause Cancellation
                delete con;
                return;
            }

            if (plateNumber.empty()) {
                cout << "[!] Plate number cannot be empty!\n";
                continue;
            }

            stmt = con->prepareStatement("SELECT COUNT(*) FROM Car WHERE PlateNumber = ?");
            stmt->setString(1, plateNumber);
            res = stmt->executeQuery();

            if (res->next() && res->getInt(1) > 0) {
                cout << "\n[!] Plate number " << plateNumber << " already exists! Please try again.\n";
                delete res; delete stmt;
            }
            else {
                plateExists = false;
                delete res; delete stmt;
            }
        }

        cout << "Enter Car Model : ";
        getline(cin, model);

        if (model.empty()) {
            cout << "[!] Model cannot be empty!\n";
            pauseSystem(); // Pause Error
            delete con;
            return;
        }

        do {
            cout << "Enter Price Per Day (RM): ";
            if (!(cin >> pricePerDay)) {
                cout << "[!] Invalid input! Please enter numbers only.\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                pricePerDay = -1;
            }
            else if (pricePerDay <= 0) {
                cout << "[!] Invalid price! Please enter a value greater than 0.\n\n";
            }
        } while (pricePerDay <= 0);

        status = "Available";

        stmt = con->prepareStatement(
            "INSERT INTO Car (Car_ID, PlateNumber, Model, Status, PricePerDay, isDeleted) "
            "VALUES (?, ?, ?, ?, ?, 0)"
        );

        stmt->setString(1, carId);
        stmt->setString(2, plateNumber);
        stmt->setString(3, model);
        stmt->setString(4, status);
        stmt->setDouble(5, pricePerDay);
        stmt->executeUpdate();

        cout << "\n====================================\n";
        cout << " Car " << carId << " successfully registered!\n";
        cout << " Plate No : " << plateNumber << "\n";
        cout << " Model    : " << model << "\n";
        cout << " Price    : RM " << fixed << setprecision(2) << pricePerDay << " / day\n";
        cout << "====================================\n";

        pauseSystem(); // Pause Success
        delete stmt;
        delete con;
    }
    catch (sql::SQLException& e) {
        cout << "\n[!] Database Error while adding car: " << e.what() << endl;
        pauseSystem(); // Pause Error
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
    }
}

void viewAllCars(bool selectionMode, bool forCustomer) {
    string title = selectionMode ? "--- Select a Car ID for Action ---" : "--- All Car Records ---";
    if (forCustomer) title = "--- Available Cars for Rent ---";

    cout << "\n" << title << "\n";

    sql::Connection* con = nullptr;
    sql::Statement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");
        stmt = con->createStatement();

        string query = "SELECT Car_ID, PlateNumber, Model, Status, PricePerDay FROM Car WHERE isDeleted = 0";

        if (forCustomer) {
            query += " AND Status = 'Available'";
        }

        query += " ORDER BY Car_ID";
        res = stmt->executeQuery(query);

        if (!res->next()) {
            cout << (forCustomer ? "No cars are currently available for rent.\n" : "No active car records found.\n");
            pauseSystem(); // Pause info
            delete res; delete stmt; delete con;
            return;
        }

        cout << setfill('-') << setw(100) << "" << endl;
        cout << setfill(' ') << left
            << setw(15) << "CAR ID"
            << setw(15) << "PLATE NO."
            << setw(35) << "MODEL"
            << setw(15) << "STATUS"
            << setw(10) << "PRICE/DAY" << endl;
        cout << setfill('-') << setw(100) << "" << endl;

        do {
            cout << setfill(' ') << left
                << setw(15) << res->getString("Car_ID")
                << setw(15) << res->getString("PlateNumber")
                << setw(35) << res->getString("Model")
                << setw(15) << res->getString("Status")
                << "RM" << setw(8) << fixed << setprecision(2) << res->getDouble("PricePerDay") << endl;
        } while (res->next());

        cout << setfill('-') << setw(100) << "" << endl;

        delete res; delete stmt; delete con;

        if (!selectionMode) {
            pauseSystem(); // Pause after viewing
        }
    }
    catch (sql::SQLException& e) {
        cout << "\nError viewing cars: " << e.what() << endl;
        pauseSystem(); // Pause Error
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
    }
}

void editCar() {
    string carIdToEdit;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::PreparedStatement* selectStmt = nullptr;
    sql::ResultSet* rs = nullptr;

    while (true) { // Gelung utama untuk kekal dalam skrin Edit
        system("cls");
        viewAllCars(true);

        cout << "\n----- Edit Car Details -----\n";
        cout << "Enter Car ID to edit [0 to cancel]: ";
        cin >> carIdToEdit;

        if (carIdToEdit == "0") return;

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        try {
            con = connectDB();
            con->setSchema("carrental");

            selectStmt = con->prepareStatement("SELECT PlateNumber, Model, Status, PricePerDay FROM Car WHERE Car_ID = ? AND isDeleted = 0");
            selectStmt->setString(1, carIdToEdit);
            rs = selectStmt->executeQuery();

            if (!rs->next()) {
                cout << "\n[!] Error: Car ID " << carIdToEdit << " not found.\n";
                pauseSystem();
                delete rs; delete selectStmt; delete con;
                continue; // Pusing balik untuk minta ID lain
            }

            // --- PROSES KEMASKINI ---
            string oldPlate = rs->getString("PlateNumber").c_str();
            string oldModel = rs->getString("Model").c_str();
            string oldStatus = rs->getString("Status").c_str();
            double oldPrice = rs->getDouble("PricePerDay");

            string input, newPlate, newModel, newStatus;
            double newPrice;

            cout << "\nEditing Car: " << carIdToEdit << endl;
            cout << "Enter new Plate Number [" << oldPlate << "] (press ENTER to keep): ";
            getline(cin, input);
            newPlate = input.empty() ? oldPlate : input;

            cout << "Enter new Model [" << oldModel << "] (press ENTER to keep): ";
            getline(cin, input);
            newModel = input.empty() ? oldModel : input;

            cout << "Enter new Status [" << oldStatus << "] (Available / Rented / Maintenance, press ENTER to keep): ";
            getline(cin, input);
            newStatus = input.empty() ? oldStatus : input;

            cout << "Enter new Price Per Day [RM " << oldPrice << "] (press ENTER to keep): ";
            getline(cin, input);

            if (input.empty()) newPrice = oldPrice;
            else {
                try { newPrice = stod(input); }
                catch (...) {
                    cout << "\n[!] Invalid price. Update failed.\n";
                    pauseSystem();
                    delete rs; delete selectStmt; delete con;
                    continue;
                }
            }

            stmt = con->prepareStatement("UPDATE Car SET PlateNumber=?, Model=?, Status=?, PricePerDay=? WHERE Car_ID=?");
            stmt->setString(1, newPlate);
            stmt->setString(2, newModel);
            stmt->setString(3, newStatus);
            stmt->setDouble(4, newPrice);
            stmt->setString(5, carIdToEdit);
            stmt->executeUpdate();

            cout << "\n[Success] Car " << carIdToEdit << " updated successfully.\n";
            pauseSystem();

            delete rs; delete selectStmt; delete stmt; delete con;
            // Loop akan pusing semula ke atas untuk Edit ID lain
        }
        catch (sql::SQLException& e) {
            cout << "\nError: " << e.what() << endl;
            pauseSystem();
            return;
        }
    }
}

void deleteCar() {
    string carIdToDelete;
    char confirmation;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // Kekal di sini sehingga user tekan 0
        system("cls");
        viewAllCars(true);

        cout << "\n----- DELETE CAR RECORD -----\n";
        cout << "Enter Car ID to delete [0 to cancel]: ";
        cin >> carIdToDelete;

        if (carIdToDelete == "0") return;

        try {
            con = connectDB(); con->setSchema("carrental");
            pstmt = con->prepareStatement("SELECT Status, isDeleted FROM Car WHERE Car_ID = ?");
            pstmt->setString(1, carIdToDelete);
            res = pstmt->executeQuery();

            if (!res->next() || res->getInt("isDeleted") == 1) {
                cout << "\n[!] Error: Car ID not found or already deleted.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue;
            }

            string status = res->getString("Status").c_str();
            if (status == "Rented" || status == "Pending") {
                cout << "\n[!] ERROR: Car " << carIdToDelete << " is currently " << status << ".\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue;
            }

            cout << "\nConfirm Delete Car ID " << carIdToDelete << "? (y/n): ";
            cin >> confirmation;

            if (confirmation == 'y' || confirmation == 'Y') {
                delete pstmt;
                pstmt = con->prepareStatement("UPDATE Car SET isDeleted = 1, Status = 'Unavailable' WHERE Car_ID = ?");
                pstmt->setString(1, carIdToDelete);
                pstmt->executeUpdate();
                cout << "\n[Success] Car " << carIdToDelete << " hidden from system.\n";
            }
            else {
                cout << "\nDeletion cancelled.\n";
            }

            pauseSystem();
            delete res; delete pstmt; delete con;
            // Tidak menggunakan break supaya user boleh delete ID lain terus
        }
        catch (sql::SQLException& e) {
            cerr << "\nError: " << e.what() << endl;
            pauseSystem();
            return;
        }
    }
}

void searchCar() {
    string searchInput;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { 
        system("cls");
        cout << "\n----- Search Car -----\n";
        cout << "Enter Car ID or Plate Number to search [0 to cancel]: ";

        if (cin.peek() == '\n') cin.ignore(numeric_limits<streamsize>::max(), '\n');

        getline(cin, searchInput);

        if (searchInput.empty() || searchInput == "0") return;

        try {
            con = connectDB(); //
            con->setSchema("carrental");

            pstmt = con->prepareStatement(
                "SELECT Car_ID, PlateNumber, Model, Status, PricePerDay FROM Car WHERE (Car_ID = ? OR PlateNumber = ?) AND isDeleted = 0"
            );
            pstmt->setString(1, searchInput);
            pstmt->setString(2, searchInput);
            res = pstmt->executeQuery();

            if (res->next()) {
                cout << "\n[ Car Found ]" << endl;
                cout << setfill('-') << setw(50) << "" << endl;
                cout << setfill(' ') << left << setw(15) << "Car ID" << ": " << res->getString("Car_ID") << endl;
                cout << setfill(' ') << left << setw(15) << "Plate No." << ": " << res->getString("PlateNumber") << endl;
                cout << setfill(' ') << left << setw(15) << "Model" << ": " << res->getString("Model") << endl;
                cout << setfill(' ') << left << setw(15) << "Status" << ": " << res->getString("Status") << endl;
                cout << setfill(' ') << left << setw(15) << "Price/Day" << ": RM " << fixed << setprecision(2) << res->getDouble("PricePerDay") << endl;
                cout << setfill('-') << setw(50) << "" << endl;

                pauseSystem(); 
                delete res; delete pstmt; delete con;
            }
            else {
                cout << "\n[!] No active car record found for: " << searchInput << endl;
                pauseSystem(); 
                delete res; delete pstmt; delete con;
            }
        }
        catch (sql::SQLException& e) {
            cerr << "\nSearch Error: " << e.what() << endl;
            pauseSystem(); //
            if (res) delete res; if (pstmt) delete pstmt; if (con) delete con;
            return;
        }
    }
}

void carManagementMenu() {
    int choice;
    do {
        system("cls");
        cout << "\n\n======== CAR MANAGEMENT MENU ========\n";
        cout << "1. Add New Car\n";
        cout << "2. Edit Car Details\n";
        cout << "3. View All Car Details\n";
        cout << "4. Delete Car\n";
        cout << "5. Search Car\n";
        cout << "0. Back to Admin Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\n[!] Invalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem(); // Pause Error
            continue;
        }

        switch (choice) {
        case 1: addCar(); break;
        case 2: editCar(); break;
        case 3: viewAllCars(false, false); break;
        case 4: deleteCar(); break;
        case 5: searchCar(); break;
        case 0: break;
        default:
            cout << "\n[!] Invalid choice! Please select 0-5.\n";
            pauseSystem(); // Pause Error
        }
    } while (choice != 0);
}