#include "RentalManagement.h"
#include "DBConnection.h"
#include "CarManagement.h"
#include "Admin.h"
#include "Customer.h"
#include "PaymentManagement.h"
#include "ReportGeneration.h"
#include "Utils.h"
#include "Global.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits> 
#include <string>
#include <mariadb/conncpp.hpp>
#include <ctime>
#include <chrono>

using namespace std;

extern string currentUserRole;

string generateRentalID() {
    string prefix = "R";
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");

        stmt = con->prepareStatement(
            "SELECT Rental_ID FROM Rental WHERE Rental_ID LIKE 'R%' ORDER BY CAST(SUBSTR(Rental_ID, 2) AS SIGNED) DESC LIMIT 1"
        );

        res = stmt->executeQuery();
        int nextIdNum = 1;

        if (res->next()) {
            string lastId = std::string(res->getString("Rental_ID").c_str());
            string numPart = lastId.substr(1);
            nextIdNum = stoi(numPart) + 1;
        }

        delete res; delete stmt; delete con;

        stringstream ss;
        ss << prefix << setfill('0') << setw(3) << nextIdNum;
        return ss.str();
    }
    catch (sql::SQLException& e) {
        cerr << "Rental ID Generation Error: " << e.what() << endl;
        pauseSystem(); // Error Handling Pause
        if (res) delete res;
        if (stmt) delete stmt;
        if (con) delete con;
        return "";
    }
}

bool isCarAvailable(const std::string& carId) {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    bool available = false;

    try {
        con = connectDB();
        con->setSchema("carrental");
        pstmt = con->prepareStatement("SELECT Status FROM Car WHERE Car_ID = ?");
        pstmt->setString(1, carId);
        res = pstmt->executeQuery();

        if (res->next()) {
            string status = res->getString("Status").c_str();
            if (status == "Available") {
                available = true;
            }
        }

        delete res; delete pstmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "Database Error (isCarAvailable): " << e.what() << endl;
        pauseSystem(); // Error Handling Pause
        if (res) delete res;
        if (pstmt) delete pstmt;
        if (con) delete con;
    }
    return available;
}

void updateCarStatus(const std::string& carId, const std::string& newStatus) {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    try {
        con = connectDB();
        con->setSchema("carrental");
        pstmt = con->prepareStatement("UPDATE Car SET Status = ? WHERE Car_ID = ?");
        pstmt->setString(1, newStatus);
        pstmt->setString(2, carId);
        pstmt->executeUpdate();

        delete pstmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "Database Error (updateCarStatus): " << e.what() << endl;
        pauseSystem(); // Error Handling Pause
        if (pstmt) delete pstmt;
        if (con) delete con;
    }
}


// =======================================================================
//                          FUNGSI UNTUK CUSTOMER
// =======================================================================

void rentCar() {
    string carId, pickupDate;
    int durationDays = 0;
    double pricePerDay = 0.0;
    double totalCharge = 0.0;
    string carModel = "";
    char confirmation;

    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // LOOP: Kekal di sini jika salah ID
        system("cls");
        if (currentCustomerID.empty()) {
            cout << "\n[!] Please log in as a customer to rent a car.\n";
            pauseSystem();
            return;
        }

        cout << "\n\n----- NEW CAR RENTAL REQUEST -----\n";
        viewAllCars(true);

        cout << "Please select an 'Available' car (or enter 0 to cancel): ";
        cin >> carId;
        if (carId == "0") return;

        try {
            con = connectDB();
            con->setSchema("carrental");
            pstmt = con->prepareStatement("SELECT Model, PricePerDay, Status FROM Car WHERE Car_ID = ? AND isDeleted = 0");
            pstmt->setString(1, carId);
            res = pstmt->executeQuery();

            if (res->next()) {
                string status = res->getString("Status").c_str();
                if (status != "Available") {
                    cout << "\n[!] Error: Car ID " << carId << " is " << status << ".\n";
                    pauseSystem();
                    delete res; delete pstmt; delete con;
                    continue; // Pusing balik
                }
                carModel = res->getString("Model").c_str();
                pricePerDay = res->getDouble("PricePerDay");

                delete res; delete pstmt;
                break; // ID sah, keluar loop untuk proses tarikh
            }
            else {
                cout << "\n[!] Error: Car ID " << carId << " not found.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue; // Pusing balik
            }
        }
        catch (sql::SQLException& e) {
            cerr << "[!] Database Error: " << e.what() << endl;
            pauseSystem();
            return;
        }
    }

    // Sambungan proses selepas ID sah
    cout << "Enter Pickup Date (YYYY-MM-DD): ";
    cin >> pickupDate;
    cout << "Enter Rental Duration (Days): ";
    if (!(cin >> durationDays) || durationDays <= 0) {
        cout << "\n[!] Invalid duration. Request aborted.\n";
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        pauseSystem();
        delete con; return;
    }

    totalCharge = durationDays * pricePerDay;

    cout << "\n====================================\n";
    cout << "            REQUEST SUMMARY          \n";
    cout << "====================================\n";
    cout << "Selected Car    : " << carModel << " (" << carId << ")\n";
    cout << "Price Per Day   : RM" << fixed << setprecision(2) << pricePerDay << "\n";
    cout << "Rental Duration : " << durationDays << " Day(s)\n";
    cout << "Pickup Date     : " << pickupDate << "\n";
    cout << "------------------------------------\n";
    cout << "TOTAL CHARGE    : RM" << fixed << setprecision(2) << totalCharge << "\n";
    cout << "------------------------------------\n";

    cout << "\nConfirm this request? (y/n): ";
    cin >> confirmation;

    if (confirmation != 'y' && confirmation != 'Y') {
        cout << "\n[!] Request cancelled.\n";
        pauseSystem();
        delete con; return;
    }

    string newRentalId = generateRentalID();
    try {
        pstmt = con->prepareStatement("INSERT INTO Rental (Rental_ID, Customer_ID, Car_ID, DurationDays, TotalCharge, RentalStatus, PendingRental, PickupDate) VALUES (?, ?, ?, ?, 0.00, 'Pending Approval', TRUE, ?)");
        pstmt->setString(1, newRentalId);
        pstmt->setString(2, currentCustomerID);
        pstmt->setString(3, carId);
        pstmt->setInt(4, durationDays);
        pstmt->setString(5, pickupDate);
        pstmt->executeUpdate();

        updateCarStatus(carId, "Pending");
        cout << "\n[Success] Rental ID " << newRentalId << " submitted successfully!\n";
        pauseSystem();
        delete pstmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "[!] Submission Error: " << e.what() << endl;
        pauseSystem();
    }
}

void viewRentStatus(const std::string& customerId) {
    system("cls");
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    cout << "\n----- Rental Status for Customer ID: " << customerId << " -----\n";

    try {
        con = connectDB();
        con->setSchema("carrental");
        pstmt = con->prepareStatement("SELECT r.Rental_ID, c.Model, r.PickupDate, r.DurationDays, r.TotalCharge, r.RentalStatus FROM Rental r JOIN Car c ON r.Car_ID = c.Car_ID WHERE r.Customer_ID = ? ORDER BY r.RentalStatus, r.PickupDate DESC");
        pstmt->setString(1, customerId);
        res = pstmt->executeQuery();

        if (!res->next()) {
            cout << "No rental records found.\n";
            pauseSystem(); // Info Pause
            delete res; delete pstmt; delete con; return;
        }

        cout << setfill('-') << setw(120) << "" << endl;
        cout << setfill(' ') << left << setw(15) << "RENT ID" << setw(30) << "CAR MODEL" << setw(15) << "PICKUP DATE" << setw(10) << "DAYS" << setw(15) << "CHARGE" << setw(20) << "STATUS" << endl;
        cout << setfill('-') << setw(120) << "" << endl;

        do {
            cout << setfill(' ') << left << setw(15) << res->getString("Rental_ID") << setw(30) << res->getString("Model") << setw(15) << res->getString("PickupDate") << setw(10) << res->getInt("DurationDays") << "RM" << setw(13) << fixed << setprecision(2) << res->getDouble("TotalCharge") << setw(20) << res->getString("RentalStatus") << endl;
        } while (res->next());

        cout << setfill('-') << setw(120) << "" << endl;
        pauseSystem(); // Success Display Pause
        delete res; delete pstmt; delete con;
    }

    catch (sql::SQLException& e) {
        cerr << "\nError: " << e.what() << endl;
        pauseSystem(); // Error Handling Pause
        if (res) delete res; if (pstmt) delete pstmt; if (con) delete con;
    }
}



// =======================================================================
//                            FUNGSI UNTUK ADMIN
// =======================================================================

void viewAllRentals() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string searchInput;

    while (true) { // Gelung utama untuk kekal dalam skrin View
        system("cls");
        cout << "\n===============================================\n";
        cout << "              VIEW RENTAL RECORDS\n";
        cout << "   (Press ENTER to view all, 0 to cancel)\n";
        cout << "===============================================\n";
        cout << "Enter Rent ID or Car ID : ";

        if (cin.peek() == '\n') cin.ignore(numeric_limits<streamsize>::max(), '\n');
        getline(cin, searchInput);

        if (searchInput == "0") return; // Satu-satunya jalan keluar ke menu

        try {
            con = connectDB(); con->setSchema("carrental");
            string query = "SELECT r.Rental_ID, r.Customer_ID, cust.Name AS CustomerName, r.Car_ID, car.Model AS CarModel, r.DurationDays, r.TotalCharge, r.RentalStatus, r.PickupDate FROM Rental r JOIN Customer cust ON r.Customer_ID = cust.Customer_ID JOIN Car car ON r.Car_ID = car.Car_ID WHERE r.isDeleted = 0 ";

            if (!searchInput.empty()) {
                query += "AND (r.Rental_ID = ? OR r.Car_ID = ?) ";
            }
            query += "ORDER BY r.Rental_ID ASC";

            pstmt = con->prepareStatement(query);
            if (!searchInput.empty()) {
                pstmt->setString(1, searchInput);
                pstmt->setString(2, searchInput);
            }

            res = pstmt->executeQuery();
            if (!res->next()) {
                cout << "\n[!] No records found for: " << searchInput << "\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue;
            }

            cout << setfill('-') << setw(120) << "" << endl;
            cout << setfill(' ') << left << setw(10) << "RENT ID" << setw(15) << "CUST ID" << setw(10) << "CAR ID" << setw(15) << "MODEL" << setw(15) << "DATE" << setw(10) << "DAYS" << setw(15) << "CHARGE" << setw(20) << "STATUS" << endl;
            cout << setfill('-') << setw(120) << "" << endl;

            do {
                cout << setfill(' ') << left << setw(10) << res->getString("Rental_ID") << setw(15) << res->getString("Customer_ID") << setw(10) << res->getString("Car_ID") << setw(15) << res->getString("CarModel") << setw(15) << res->getString("PickupDate") << setw(10) << res->getInt("DurationDays") << "RM" << setw(13) << fixed << setprecision(2) << res->getDouble("TotalCharge") << setw(20) << res->getString("RentalStatus") << endl;
            } while (res->next());

            cout << setfill('-') << setw(120) << "" << endl;
            pauseSystem();

            delete res; delete pstmt; delete con;
            // PADAM 'break' di sini supaya loop pusing semula untuk carian ID lain
        }
        catch (sql::SQLException& e) {
            cerr << "\n[!] DB Error: " << e.what() << endl;
            pauseSystem(); return;
        }
    }
}

void approveRental() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string rentalId;

    while (true) {
        system("cls");
        if (currentUserRole != "Manager") {
            cout << "\n[!] ACCESS DENIED. Manager role required.\n";
            pauseSystem();
            return;
        }

        try {
            con = connectDB();
            con->setSchema("carrental");

            // Kueri untuk mengambil data pending
            pstmt = con->prepareStatement(
                "SELECT r.Rental_ID, cust.Name, car.Model, r.PickupDate, r.DurationDays "
                "FROM Rental r "
                "JOIN Customer cust ON r.Customer_ID = cust.Customer_ID "
                "JOIN Car car ON r.Car_ID = car.Car_ID "
                "WHERE r.PendingRental = TRUE AND r.RentalStatus = 'Pending Approval' "
                "ORDER BY r.PickupDate ASC"
            );
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[i] Information: No pending rental requests found.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                return;
            }

            // --- PAPARAN JADUAL KEMAS ---
            cout << "\n===============================================================================\n";
            cout << "                         LIST OF PENDING RENTAL REQUESTS\n";
            cout << "===============================================================================\n";
            cout << left << setw(10) << "ID"
                << setw(20) << "CUSTOMER"
                << setw(20) << "CAR MODEL"
                << setw(15) << "PICKUP DATE"
                << setw(10) << "DAYS" << endl;
            cout << setfill('-') << setw(79) << "" << setfill(' ') << endl;

            do {
                cout << left << setw(10) << res->getString("Rental_ID")
                    << setw(20) << res->getString("Name")
                    << setw(20) << res->getString("Model")
                    << setw(15) << res->getString("PickupDate")
                    << setw(10) << res->getInt("DurationDays") << endl;
            } while (res->next());

            cout << setfill('-') << setw(79) << "" << setfill(' ') << endl;

            // --- INPUT UNTUK PROSES ---
            cout << "\nEnter Rental ID to process (0 to cancel): ";
            cin >> rentalId;
            if (rentalId == "0") {
                delete res; delete pstmt; delete con;
                return;
            }

            // Semak semula ID yang dipilih untuk mendapatkan kos
            delete res; delete pstmt;
            pstmt = con->prepareStatement(
                "SELECT r.Car_ID, r.DurationDays, car.PricePerDay "
                "FROM Rental r JOIN Car car ON r.Car_ID = car.Car_ID "
                "WHERE r.Rental_ID = ? AND r.PendingRental = TRUE"
            );
            pstmt->setString(1, rentalId);
            res = pstmt->executeQuery();

            if (res->next()) {
                double total = res->getInt("DurationDays") * res->getDouble("PricePerDay");
                string carId = res->getString("Car_ID").c_str();
                int action;

                cout << "\n------------------------------------";
                cout << "\nSelected ID : " << rentalId;
                cout << "\nTotal Charge: RM" << fixed << setprecision(2) << total;
                cout << "\n------------------------------------";
                cout << "\n[1] Approve\n[2] Reject\n[0] Back to List";
                cout << "\nAction: ";
                cin >> action;

                if (action == 1) {
                    pstmt = con->prepareStatement("UPDATE Rental SET RentalStatus = 'Confirmed', PendingRental = FALSE, TotalCharge = ? WHERE Rental_ID = ?");
                    pstmt->setDouble(1, total);
                    pstmt->setString(2, rentalId);
                    pstmt->executeUpdate();
                    cout << "\n[Success] Rental ID " << rentalId << " has been Approved.\n";
                    pauseSystem();
                    delete res; delete pstmt; delete con;
                    // Break dibuang supaya Manager boleh approve permintaan lain terus
                }
                else if (action == 2) {
                    pstmt = con->prepareStatement("UPDATE Rental SET RentalStatus = 'Rejected', PendingRental = FALSE WHERE Rental_ID = ?");
                    pstmt->setString(1, rentalId);
                    pstmt->executeUpdate();
                    updateCarStatus(carId, "Available"); // Set kereta kembali available
                    cout << "\n[Success] Rental ID " << rentalId << " has been Rejected.\n";
                    pauseSystem();
                    delete res; delete pstmt; delete con;
                }
                else continue;
            }
            else {
                cout << "\n[!] Error: Rental ID " << rentalId << " not found or already processed.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue;
            }
        }
        catch (sql::SQLException& e) {
            cerr << "\n[!] DB Error: " << e.what() << endl;
            pauseSystem();
            return;
        }
    }
}

void returnCar() {
    string rentalId;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // LOOP: Kekal di sini sehingga user tekan 0
        system("cls");
        cout << "\n===========================================================\n";
        cout << "              RECORD CAR AS RETURN (CLOSE RENTAL)\n";
        cout << "===========================================================\n";

        try {
            con = connectDB();
            con->setSchema("carrental");

            // Ambil senarai aktif untuk dipaparkan dalam jadual
            pstmt = con->prepareStatement(
                "SELECT r.Rental_ID, r.Car_ID, c.Model, r.PickupDate, cust.Name "
                "FROM Rental r "
                "JOIN Car c ON r.Car_ID = c.Car_ID "
                "JOIN Customer cust ON r.Customer_ID = cust.Customer_ID "
                "WHERE r.RentalStatus = 'Active' AND r.isDeleted = 0"
            );
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[i] No cars are currently marked as 'Active' in the system.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                return;
            }

            // --- PAPARAN JADUAL KEMAS ---
            cout << left << setw(12) << "RENT ID"
                << setw(12) << "CAR ID"
                << setw(15) << "MODEL"
                << setw(15) << "PICKUP DATE"
                << "CUSTOMER" << endl;
            cout << setfill('-') << setw(70) << "" << setfill(' ') << endl;

            do {
                cout << left << setw(12) << res->getString("Rental_ID")
                    << setw(12) << res->getString("Car_ID")
                    << setw(15) << res->getString("Model")
                    << setw(15) << res->getString("PickupDate")
                    << res->getString("Name") << endl;
            } while (res->next());

            cout << setfill('-') << setw(70) << "" << setfill(' ') << endl;

            cout << "\nEnter Rental ID to record return (0 to cancel): ";
            cin >> rentalId;

            if (rentalId == "0") {
                delete res; delete pstmt; delete con;
                return;
            }

            // Semak ID yang dimasukkan
            delete res; delete pstmt;
            pstmt = con->prepareStatement("SELECT Car_ID FROM Rental WHERE Rental_ID = ? AND RentalStatus = 'Active' AND isDeleted = 0");
            pstmt->setString(1, rentalId);
            res = pstmt->executeQuery();

            if (res->next()) {
                string carId = res->getString("Car_ID").c_str();

                // 1. Kemaskini status sewaan kepada 'Completed'
                pstmt = con->prepareStatement("UPDATE Rental SET RentalStatus = 'Completed' WHERE Rental_ID = ?");
                pstmt->setString(1, rentalId);
                pstmt->executeUpdate();

                // 2. Kemaskini status kereta kepada 'Available'
                updateCarStatus(carId, "Available");

                cout << "\n[Success] Return recorded for Rental ID: " << rentalId << endl;
                cout << "[Status] Car " << carId << " is now 'Available'.\n";

                pauseSystem();
                delete res; delete pstmt; delete con;
                break; // Kembali ke menu selepas berjaya
            }
            else {
                cout << "\n[!] Error: Invalid ID or the rental is not currently 'Active'.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue; // Pusing balik untuk input semula
            }
        }
        catch (sql::SQLException& e) {
            cerr << "\n[!] Database Error: " << e.what() << endl;
            pauseSystem();
            if (res) delete res; if (pstmt) delete pstmt; if (con) delete con;
            return;
        }
    }
}

void updateRentalRecord() {
    string rentalId;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // Kekal di sini sehingga tekan 0
        system("cls");
        cout << "\n--- UPDATE RENTAL (COMPLETED ONLY) ---\n";
        cout << "Enter ID to edit (0 to cancel): ";
        cin >> rentalId;
        if (rentalId == "0") return;

        try {
            con = connectDB(); con->setSchema("carrental");
            pstmt = con->prepareStatement("SELECT RentalStatus, PickupDate FROM Rental WHERE Rental_ID = ? AND isDeleted = 0");
            pstmt->setString(1, rentalId);
            res = pstmt->executeQuery();

            if (res->next()) {
                string status = res->getString("RentalStatus").c_str();
                string oldDate = res->getString("PickupDate").c_str();

                if (status == "Completed") {
                    string input, newDate;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "\nCurrent Pickup Date: " << oldDate << endl;
                    cout << "Enter New Pickup Date (YYYY-MM-DD) [Press ENTER to keep old date]: ";
                    getline(cin, input);
                    newDate = input.empty() ? oldDate : input;

                    pstmt = con->prepareStatement("UPDATE Rental SET PickupDate = ? WHERE Rental_ID = ?");
                    pstmt->setString(1, newDate); pstmt->setString(2, rentalId);
                    pstmt->executeUpdate();

                    cout << "\n[Success] Record updated to: " << newDate << "\n";
                    pauseSystem();
                }
                else {
                    cout << "\n[!] ACCESS DENIED: Only 'Completed' records allowed.\n";
                    pauseSystem();
                }
            }
            else {
                cout << "\n[!] Error: ID " << rentalId << " not found.\n";
                pauseSystem();
            }
            delete res; delete pstmt; delete con;
            // Loop akan berpusing semula secara automatik
        }
        catch (sql::SQLException& e) {
            cerr << "\nDB Error: " << e.what() << endl;
            pauseSystem(); return;
        }
    }
}

void deleteRental() {
    string rentalId;
    char confirm;
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    while (true) { // Kekal di sini sehingga pilih untuk keluar
        system("cls");
        cout << "\n--- DELETE RENTAL RECORD ---\n";
        cout << "Enter ID to delete (0 to cancel): ";
        cin >> rentalId;
        if (rentalId == "0") return;

        try {
            con = connectDB(); con->setSchema("carrental");
            pstmt = con->prepareStatement("SELECT Rental_ID FROM Rental WHERE Rental_ID = ? AND isDeleted = 0");
            pstmt->setString(1, rentalId);
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[!] Error: Rental record ID " << rentalId << " not found or already deleted.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                continue;
            }

            cout << "\nAre you sure you want to delete record " << rentalId << "? (y/n): ";
            cin >> confirm;

            if (confirm == 'y' || confirm == 'Y') {
                delete pstmt;
                pstmt = con->prepareStatement("UPDATE Rental SET isDeleted = 1 WHERE Rental_ID = ?");
                pstmt->setString(1, rentalId);
                pstmt->executeUpdate();
                cout << "\n[Success] Record " << rentalId << " has been deleted.\n";
            }
            else {
                cout << "\n[!] Deletion cancelled.\n";
            }

            pauseSystem();
            delete res; delete pstmt; delete con;
            // PADAM 'break' supaya pentadbir boleh memadam rekod lain terus
        }
        catch (sql::SQLException& e) {
            cerr << "\nError: " << e.what() << endl;
            pauseSystem(); return;
        }
    }
}

void viewReturnedCarDetails() {
    string searchInput;

    do {
        system("cls");
        sql::Connection* con = nullptr;
        sql::PreparedStatement* pstmt = nullptr;
        sql::ResultSet* res = nullptr;

        cout << "\n===============================================================================\n";
        cout << "                         DETAILED CAR RETURN RECORDS\n";
        cout << "===============================================================================\n";
        cout << " [1] Enter Car ID / Rental ID to search\n";
        cout << " [2] Press ENTER to view ALL records\n";
        cout << " [0] Back to Menu\n";
        cout << "-------------------------------------------------------------------------------\n";
        cout << "Search / Option: ";

        // Membersihkan buffer sebelum mengambil input baru
        if (cin.peek() == '\n') cin.ignore();
        getline(cin, searchInput);

        // Jika user tekan 0, keluar dari loop
        if (searchInput == "0") {
            break;
        }

        try {
            con = connectDB();
            con->setSchema("carrental");

            // Base query: Tapis yang 'Completed' sahaja & ikut susunan menaik (ASC)
            string query = "SELECT r.Rental_ID, r.Car_ID, c.Model, r.PickupDate, "
                "DATE_ADD(r.PickupDate, INTERVAL r.DurationDays DAY) AS ReturnDate, "
                "r.TotalCharge "
                "FROM Rental r JOIN Car c ON r.Car_ID = c.Car_ID "
                "WHERE r.RentalStatus = 'Completed' AND r.isDeleted = 0 ";

            // Tambah filter jika user masukkan ID
            if (!searchInput.empty()) {
                query += "AND (r.Rental_ID = ? OR r.Car_ID = ?) ";
            }

            query += "ORDER BY ReturnDate ASC";

            pstmt = con->prepareStatement(query);

            if (!searchInput.empty()) {
                pstmt->setString(1, searchInput);
                pstmt->setString(2, searchInput);
            }

            res = pstmt->executeQuery();

            cout << "\n--- RESULTS (SORTED BY RETURN DATE ASC) ---\n\n";

            if (!res->next()) {
                cout << "[!] No completed records found for: " << (searchInput.empty() ? "All" : searchInput) << endl;
            }
            else {
                cout << left << setw(10) << "RENT ID" << setw(10) << "CAR ID" << setw(15) << "MODEL"
                    << setw(15) << "PICKUP" << setw(15) << "RETURN" << "CHARGE" << endl;
                cout << setfill('-') << setw(80) << "" << setfill(' ') << endl;

                do {
                    cout << left << setw(10) << res->getString("Rental_ID")
                        << setw(10) << res->getString("Car_ID")
                        << setw(15) << res->getString("Model")
                        << setw(15) << res->getString("PickupDate")
                        << setw(15) << res->getString("ReturnDate")
                        << "RM" << fixed << setprecision(2) << res->getDouble("TotalCharge") << endl;
                } while (res->next());

                cout << setfill('-') << setw(80) << "" << setfill(' ') << endl;
            }

            delete res; delete pstmt; delete con;

            cout << "\nPress Enter to search again or '0' to exit...";
            string cont;
            getline(cin, cont);
            if (cont == "0") break;

        }
        catch (sql::SQLException& e) {
            cerr << "\nError: " << e.what() << endl;
            if (con) delete con;
            pauseSystem();
            break;
        }

    } while (true); 
}

void rentalManagementMenuAdmin() {

    int choice;
    do {
        system("cls");
        cout << "\n\n====== RENTAL MANAGEMENT MENU (ADMIN) ======\n";
        cout << "1. View All Rental Records\n";
        cout << "2. Record Car Return (Mark as Completed)\n";
        cout << "3. Update Rental Record\n";
        cout << "4. Delete Rental Record\n";
        cout << "5. View Returned Car Details\n";
        if (currentUserRole == "Manager") cout << "6. [MANAGER] Approve Pending Requests\n";
        cout << "0. Back\n";
        cout << "Choice: ";

        if (!(cin >> choice)) {
            cout << "\n[!] Invalid input!\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem(); continue;
        }

        switch (choice) {
        case 1: viewAllRentals(); break;
        case 2: returnCar(); break;
        case 3: updateRentalRecord(); break;
        case 4: deleteRental(); break;
        case 5: viewReturnedCarDetails(); break;
        case 6: if (currentUserRole == "Manager") approveRental(); else { cout << "\n[!] Denied.\n"; pauseSystem(); } break;
        case 0: break;
        default: cout << "\n[!] Invalid choice!\n"; pauseSystem();
        }
    } while (choice != 0);
}