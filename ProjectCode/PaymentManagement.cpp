#include "PaymentManagement.h"
#include "DBConnection.h"
#include "Utils.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <string>
#include <vector>
#include "Global.h"
#include <mariadb/conncpp.hpp>

using namespace std;

string generatePaymentID() {
    string prefix = "P";
    sql::Connection* con = nullptr;
    sql::PreparedStatement* stmt = nullptr;
    sql::ResultSet* res = nullptr;

    try {
        con = connectDB();
        con->setSchema("carrental");

        stmt = con->prepareStatement(
            "SELECT Payment_ID FROM Payment WHERE Payment_ID LIKE 'P%' ORDER BY CAST(SUBSTR(Payment_ID, 2) AS SIGNED) DESC LIMIT 1"
        );

        res = stmt->executeQuery();
        int nextIdNum = 1;

        if (res->next()) {
            string lastId = std::string(res->getString("Payment_ID").c_str());
            string numPart = lastId.substr(1);
            nextIdNum = stoi(numPart) + 1;
        }

        delete res; delete stmt; delete con;

        stringstream ss;
        ss << prefix << setfill('0') << setw(3) << nextIdNum;
        return ss.str();
    }
    catch (sql::SQLException& e) {
        cerr << "Payment ID Generation Error: " << e.what() << endl;
        if (con) delete con;
        return "";
    }
}

// =======================================================================
//                            FUNGSI UNTUK CUSTOMER
// =======================================================================
void makePayment(const std::string& customerId) {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    int selection = 0;

    try {
        con = connectDB();
        con->setSchema("carrental");

        while (true) {
            system("cls");
            cout << "\n----- MAKE PAYMENT: PENDING INVOICES -----\n";

            pstmt = con->prepareStatement(
                "SELECT r.Rental_ID, r.Car_ID, car.Model, r.TotalCharge, r.PickupDate "
                "FROM Rental r "
                "JOIN Car car ON r.Car_ID = car.Car_ID "
                "LEFT JOIN Payment p ON r.Rental_ID = p.Rental_ID "
                "WHERE r.Customer_ID = ? AND r.RentalStatus = 'Confirmed' AND p.Payment_ID IS NULL "
                "ORDER BY r.PickupDate ASC"
            );
            pstmt->setString(1, customerId);
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "No pending invoices found for payment at this time.\n";
                pauseSystem();
                delete res; delete pstmt; delete con;
                return;
            }

            cout << setfill('-') << setw(100) << "" << endl;
            cout << setfill(' ') << left << setw(5) << "#" << setw(15) << "RENTAL ID"
                << setw(30) << "CAR MODEL" << setw(15) << "PICKUP DATE" << setw(15) << "AMOUNT DUE" << endl;
            cout << setfill('-') << setw(100) << "" << endl;

            vector<pair<string, string>> pendingData; // Store Rental_ID and Car_ID
            int index = 1;
            do {
                pendingData.push_back({ res->getString("Rental_ID").c_str(), res->getString("Car_ID").c_str() });
                cout << setfill(' ') << left << setw(5) << index++ << setw(15) << res->getString("Rental_ID")
                    << setw(30) << res->getString("Model") << setw(15) << res->getString("PickupDate")
                    << "RM" << setw(13) << fixed << setprecision(2) << res->getDouble("TotalCharge") << endl;
            } while (res->next());
            cout << setfill('-') << setw(100) << "" << endl;

            delete res; delete pstmt;

            cout << "\nEnter invoice number (#) to pay (or 0 to go back): ";
            if (!(cin >> selection)) {
                cout << "\n[!] Invalid input. Please enter a number.\n";
                cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                pauseSystem();
                continue;
            }

            if (selection == 0) { delete con; return; }
            if (selection < 1 || selection >= index) {
                cout << "\n[!] Choice out of range.\n";
                pauseSystem();
                continue;
            }

            string rentalIdToPay = pendingData[selection - 1].first;
            string carId = pendingData[selection - 1].second;
            double amountDue = 0.0;

            pstmt = con->prepareStatement("SELECT TotalCharge FROM Rental WHERE Rental_ID = ?");
            pstmt->setString(1, rentalIdToPay);
            res = pstmt->executeQuery();
            if (res->next()) amountDue = res->getDouble("TotalCharge");
            delete res; delete pstmt;

            char choice;
            cout << "\nConfirm payment for Rental ID " << rentalIdToPay << " (RM " << amountDue << ")?\n";
            cout << "[A] Pay Now | [R] Reject & Cancel Booking | [C] Back: ";
            cin >> choice;

            if (choice == 'R' || choice == 'r') {
                pstmt = con->prepareStatement("UPDATE Rental SET RentalStatus = 'Cancelled' WHERE Rental_ID = ?");
                pstmt->setString(1, rentalIdToPay);
                pstmt->executeUpdate();
                delete pstmt;

                pstmt = con->prepareStatement("UPDATE Car SET Status = 'Available' WHERE Car_ID = ?");
                pstmt->setString(1, carId);
                pstmt->executeUpdate();
                cout << "\n[!] Invoice rejected. Booking cancelled.\n";
                pauseSystem();
                delete pstmt; delete con; return;
            }
            else if (choice == 'A' || choice == 'a') {
                string paymentRef;
                cout << "\n==========================================";
                cout << "\n       OFFICIAL BANK TRANSFER INFO";
                cout << "\n==========================================";
                cout << "\nBank Name      : MAYBANK";
                cout << "\nAccount Name   : CAR RENTAL SDN BHD";
                cout << "\nAccount Number : 151267238943"; 
                cout << "\n------------------------------------------\n";

                cout << "(Example : 111122223333 (Maybank)\n";
                cout << "Enter Your Bank Name / Payment Reference: ";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                getline(cin, paymentRef);

                string newPaymentId = generatePaymentID();
                pstmt = con->prepareStatement("INSERT INTO Payment (Payment_ID, Rental_ID, PaymentDate, Amount, PaymentReferences) VALUES (?, ?, CURDATE(), ?, ?)");
                pstmt->setString(1, newPaymentId);
                pstmt->setString(2, rentalIdToPay);
                pstmt->setDouble(3, amountDue);
                pstmt->setString(4, paymentRef); 
                pstmt->executeUpdate();

                cout << "\n[Success] Payment Successful! ID: " << newPaymentId << endl;
                pauseSystem();
                delete pstmt; delete con; return;
            }
        }
    }
    catch (sql::SQLException& e) {
        cerr << "\nError: " << e.what() << endl;
        pauseSystem();
        if (con) delete con;
    }
}

void viewPaymentHistory(const std::string& customerId) {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    system("cls");
    cout << "\n----- PAYMENT HISTORY (CUSTOMER ID: " << customerId << ") -----\n";

    try {
        con = connectDB();
        con->setSchema("carrental");
        pstmt = con->prepareStatement("SELECT p.Payment_ID, p.Rental_ID, p.PaymentDate, p.Amount, p.PaymentReferences, r.RentalStatus FROM Payment p JOIN Rental r ON p.Rental_ID = r.Rental_ID WHERE r.Customer_ID = ? ORDER BY p.PaymentDate DESC");
        pstmt->setString(1, customerId);
        res = pstmt->executeQuery();

        if (!res->next()) {
            cout << "Tiada rekod pembayaran ditemui.\n";
            pauseSystem();
        }
        else {
            cout << setfill('-') << setw(115) << "" << endl;
            cout << setfill(' ') << left << setw(15) << "PAYMENT ID" << setw(15) << "RENTAL ID" << setw(15) << "DATE" << setw(16) << "AMOUNT (RM)" << setw(19) << " REFERENCE" << setw(25) << "RENTAL STATUS" << endl;
            cout << setfill('-') << setw(115) << "" << endl;
            do {
                cout << setfill(' ') << left << setw(15) << res->getString("Payment_ID") << setw(15) << res->getString("Rental_ID") << setw(15) << res->getString("PaymentDate") << "RM" << setw(15) << fixed << setprecision(2) << res->getDouble("Amount") << setw(19) << res->getString("PaymentReferences") << setw(25) << res->getString("RentalStatus") << endl;
            } while (res->next());
            cout << setfill('-') << setw(115) << "" << endl;
            pauseSystem();
        }
        delete res; delete pstmt; delete con;
    }
    catch (sql::SQLException& e) {
        cerr << "\nError: " << e.what() << endl;
        pauseSystem();
        if (con) delete con;
    }
}


// =======================================================================
//                            FUNGSI UNTUK ADMIN
// =======================================================================
void updatePaymentDetails() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string paymentIdToEdit;

    try {
        con = connectDB(); con->setSchema("carrental");

        while (true) { // Kekal di dalam skrin Update
            system("cls");
            cout << "\n----- UPDATE PAYMENT DETAILS -----\n";
            cout << "Enter Payment ID to update (or '0' to cancel): ";
            cin >> paymentIdToEdit;
            if (paymentIdToEdit == "0") { delete con; return; }

            pstmt = con->prepareStatement("SELECT Amount, PaymentReferences FROM Payment WHERE Payment_ID = ?");
            pstmt->setString(1, paymentIdToEdit);
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[!] Error: Payment ID not found.\n";
                pauseSystem(); delete res; delete pstmt; continue;
            }

            double currentAmount = res->getDouble("Amount");
            string currentRef = res->getString("PaymentReferences").c_str();
            delete res; delete pstmt;

            string newAmountStr, newRef;
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Bersihkan buffer
            cout << "Current Amount: RM" << currentAmount << "\nNew Amount (Enter to skip): ";
            getline(cin, newAmountStr);
            cout << "Current Ref: " << currentRef << "\nNew Ref (Enter to skip): ";
            getline(cin, newRef);

            double finalAmount = newAmountStr.empty() ? currentAmount : stod(newAmountStr);
            string finalRef = newRef.empty() ? currentRef : newRef;

            cout << "\nConfirm update? (y/n): ";
            char conf; cin >> conf;
            if (conf == 'y' || conf == 'Y') {
                pstmt = con->prepareStatement("UPDATE Payment SET Amount = ?, PaymentReferences = ? WHERE Payment_ID = ?");
                pstmt->setDouble(1, finalAmount);
                pstmt->setString(2, finalRef);
                pstmt->setString(3, paymentIdToEdit);
                pstmt->executeUpdate();
                cout << "\n[Success] Record " << paymentIdToEdit << " updated.\n";
            }
            else {
                cout << "\n[!] Update cancelled.\n";
            }
            pauseSystem();
            delete pstmt; // Tidak menggunakan return supaya boleh update ID lain
        }
    }
    catch (std::exception& e) {
        cerr << "\nError: " << e.what() << endl;
        pauseSystem(); if (con) delete con;
    }
}

void deletePayment() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string paymentIdToDelete;

    try {
        con = connectDB(); con->setSchema("carrental");

        while (true) { // Kekal di dalam skrin Delete
            system("cls");
            cout << "\n----- DELETE PAYMENT RECORD -----\n";
            cout << "Enter Payment ID to delete (or '0' to cancel): ";
            cin >> paymentIdToDelete;

            if (paymentIdToDelete == "0") { delete con; return; }

            pstmt = con->prepareStatement("SELECT Payment_ID FROM Payment WHERE Payment_ID = ?");
            pstmt->setString(1, paymentIdToDelete);
            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[!] Error: Payment ID not found.\n";
                pauseSystem(); delete res; delete pstmt; continue;
            }
            delete res; delete pstmt;

            cout << "Confirm permanent delete for " << paymentIdToDelete << "? (y/n): ";
            char conf; cin >> conf;

            if (conf == 'y' || conf == 'Y') {
                pstmt = con->prepareStatement("DELETE FROM Payment WHERE Payment_ID = ?");
                pstmt->setString(1, paymentIdToDelete);
                pstmt->executeUpdate();
                cout << "\n[Success] Payment record " << paymentIdToDelete << " deleted.\n";
                delete pstmt;
            }
            else {
                cout << "\n[!] Deletion cancelled.\n";
            }
            pauseSystem(); // Kembali ke permulaan loop untuk ID seterusnya
        }
    }
    catch (sql::SQLException& e) {
        cerr << "\nError: " << e.what() << endl;
        pauseSystem(); if (con) delete con;
    }
}

void paymentManagementMenuAdmin() {
    int choice;
    do {
        system("cls");
        cout << "\n\n====== PAYMENT MANAGEMENT MENU (ADMIN) ======\n";
        cout << "1. View Payment Records\n";
        cout << "2. Update Payment Details\n";
        cout << "3. Delete Payment Record\n";
        cout << "0. Back to Admin Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            pauseSystem();
            continue;
        }

        switch (choice) {
        case 1:
            viewAllPayments();
            break;
        case 2:
            updatePaymentDetails();
            break;
        case 3:
            deletePayment();
            break;
        case 0:
            cout << "\nReturning to Admin Main Menu.\n";
            break;
        default:
            cout << "\nInvalid choice! Please select 0-3.\n";
            pauseSystem();
        }
    } while (choice != 0);
}

void viewAllPayments() {
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;
    string searchInput;

    try {
        con = connectDB(); //
        con->setSchema("carrental");

        while (true) {
            system("cls");
            cout << "\n===============================================";
            cout << "\n               VIEW PAYMENT RECORDS";
            cout << "\n       (Press Enter to view all, 0 to cancel)";
            cout << "\n===============================================\n";

            cout << "Search by Payment ID or Rental ID: ";

            // --- PEMBETULAN BUFFER PINTAR ---
            if (cin.peek() == '\n') cin.ignore(numeric_limits<streamsize>::max(), '\n'); //

            getline(cin, searchInput);

            if (searchInput == "0") {
                cout << "\nReturning to main menu...";
                pauseSystem(); //
                delete con;
                return;
            }

            string query = "SELECT p.Payment_ID, p.Rental_ID, r.Customer_ID, p.PaymentDate, p.Amount, p.PaymentReferences, r.RentalStatus "
                "FROM Payment p JOIN Rental r ON p.Rental_ID = r.Rental_ID ";

            if (!searchInput.empty()) {
                query += "WHERE p.Payment_ID = ? OR p.Rental_ID = ? ";
            }

            // --- KEMASKINI: Ditukar kepada ASC untuk susunan MENAIK ---
            // Ini akan menyusun tarikh dari yang paling lama ke yang terbaru
            query += "ORDER BY p.Payment_ID ASC";

            pstmt = con->prepareStatement(query);
            if (!searchInput.empty()) {
                pstmt->setString(1, searchInput);
                pstmt->setString(2, searchInput);
            }

            res = pstmt->executeQuery();

            if (!res->next()) {
                cout << "\n[!] No payment records found for: " << (searchInput.empty() ? "All" : searchInput) << endl;
                pauseSystem(); //
                delete res; delete pstmt;
                res = nullptr; pstmt = nullptr;
                continue;
            }

            // Paparan Jadual
            cout << setfill('-') << setw(115) << "" << endl;
            cout << setfill(' ') << left << setw(15) << "PAY ID" << setw(15) << "RENT ID" << setw(15) << "CUST ID"
                << setw(15) << "DATE" << setw(15) << "AMOUNT" << setw(20) << "REF" << setw(18) << "STATUS" << endl;
            cout << setfill('-') << setw(115) << "" << endl;

            do {
                cout << setfill(' ') << left << setw(15) << res->getString("Payment_ID")
                    << setw(15) << res->getString("Rental_ID")
                    << setw(15) << res->getString("Customer_ID")
                    << setw(15) << res->getString("PaymentDate")
                    << "RM" << setw(13) << fixed << setprecision(2) << res->getDouble("Amount")
                    << setw(20) << res->getString("PaymentReferences")
                    << setw(18) << res->getString("RentalStatus") << endl;
            } while (res->next());

            cout << setfill('-') << setw(115) << "" << endl;

            delete res; delete pstmt;
            res = nullptr; pstmt = nullptr;

            cout << "\nSearch completed. Press Enter to search again or '0' to exit.";
            pauseSystem(); //
        }
    }
    catch (sql::SQLException& e) {
        cerr << "\n[!] DB Error: " << e.what() << endl;
        pauseSystem(); //
        if (con) delete con;
    }
}