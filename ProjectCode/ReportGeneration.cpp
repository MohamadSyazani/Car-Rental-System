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


void viewRevenueGraphicReport() {
    system("cls");
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    cout << "\n========================================================";
    cout << "\n           MONTHLY REVENUE BAR CHART (RM)";
    cout << "\n========================================================\n\n";

    try {
        con = connectDB();
        con->setSchema("carrental");

        pstmt = con->prepareStatement(
            "SELECT DATE_FORMAT(PaymentDate, '%b %y') AS Month, SUM(Amount) AS Total "
            "FROM Payment GROUP BY Month ORDER BY PaymentDate ASC"
        );
        res = pstmt->executeQuery();

        if (!res->next()) {
            cout << "No revenue records found.\n";
        }
        else {
            do {
                string month = res->getString("Month").c_str();
                double total = res->getDouble("Total");
                int barLength = static_cast<int>(total / 100);

                cout << left << setw(10) << month << " | ";
                for (int i = 0; i < barLength; i++) cout << "#";
                cout << "  RM " << fixed << setprecision(2) << total << endl;
            } while (res->next());
        }

        cout << "\n          | scale: # = RM 100" << endl;
        cout << "========================================================\n";

        delete res; delete pstmt; delete con;
        pauseSystem();
    }
    catch (sql::SQLException& e) {
        cerr << "Report Error: " << e.what() << endl;
        pauseSystem();
    }
}

void viewCarPopularityReport() {
    system("cls");
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    cout << "\n========================================================================================";
    cout << "\n                       CAR RENTAL POPULARITY & USAGE REPORT";
    cout << "\n========================================================================================\n\n";

    try {
        con = connectDB();
        con->setSchema("carrental");

        // Query mengambil Model, jumlah transaksi (TotalRentals), dan jumlah hari (TotalDays)
        pstmt = con->prepareStatement(
            "SELECT c.Model, COUNT(r.Rental_ID) AS TotalRentals, SUM(r.DurationDays) AS TotalDays "
            "FROM Car c "
            "LEFT JOIN Rental r ON c.Car_ID = r.Car_ID "
            "GROUP BY c.Model "
            "ORDER BY TotalRentals DESC"
        );
        res = pstmt->executeQuery();

        // Header jadual: Graf digabungkan dengan column Rental Count
        cout << left << setw(20) << "Car Model"
            << " | " << setw(12) << "Total Days"
            << " | " << "Rentals (Graph)" << endl;
        cout << "----------------------------------------------------------------------------------------" << endl;

        if (!res->next()) {
            cout << "No rental records found.\n";
        }
        else {
            do {
                string model = res->getString("Model").c_str();
                int count = res->getInt("TotalRentals");
                int totalDays = res->isNull("TotalDays") ? 0 : res->getInt("TotalDays");

                // Paparan Model dan Total Days
                cout << left << setw(20) << model << " | "
                    << setw(12) << to_string(totalDays) + " Days" << " | ";

                // Paparan "Jumlah (Bintang)" di ruangan yang sama
                cout << "(" << count << ") ";
                for (int i = 0; i < count; i++) {
                    cout << "*";
                }
                cout << endl;

            } while (res->next());
        }

        cout << "----------------------------------------------------------------------------------------" << endl;
        cout << "Legend: (X) *** -> X is the number of rentals, each '*' represents 1 transaction." << endl;
        cout << "========================================================================================\n";

        delete res; delete pstmt; delete con;
        pauseSystem();
    }
    catch (sql::SQLException& e) {
        cerr << "Popularity Report Error: " << e.what() << endl;
        if (res) delete res;
        if (pstmt) delete pstmt;
        if (con) delete con;
        pauseSystem();
    }
}

void viewMaintenanceCostReport() {
    system("cls");
    sql::Connection* con = nullptr;
    sql::PreparedStatement* pstmt = nullptr;
    sql::ResultSet* res = nullptr;

    cout << "\n========================================================";
    cout << "\n           TOTAL MAINTENANCE COST BY CAR";
    cout << "\n========================================================\n\n";

    try {
        con = connectDB();
        con->setSchema("carrental");

        pstmt = con->prepareStatement(
            "SELECT c.Car_ID, c.Model, SUM(m.Cost) AS TotalCost "
            "FROM Car c "
            "JOIN Maintenance m ON c.Car_ID = m.Car_ID "
            "GROUP BY c.Car_ID, c.Model "
            "ORDER BY TotalCost DESC"
        );
        res = pstmt->executeQuery();

        cout << left << setw(10) << "ID" << setw(15) << "Model" << " | " << "Cost Graph (Scale: # = RM 200)" << endl;
        cout << "--------------------------------------------------------" << endl;

        if (!res->next()) {
            cout << "No maintenance records found.\n";
        }
        else {
            do {
                string id = res->getString("Car_ID").c_str();
                string model = res->getString("Model").c_str();
                double cost = res->getDouble("TotalCost");

                cout << setfill(' ') << left << setw(10) << id << setw(15) << model << " | ";
                int barLength = static_cast<int>(cost / 200);
                for (int i = 0; i < barLength; i++) cout << "#";
                cout << " RM " << fixed << setprecision(2) << cost << endl;
            } while (res->next());
        }

        cout << "\nLegend: Each '#' represents RM 200 in maintenance cost." << endl;
        cout << "========================================================\n";

        delete res; delete pstmt; delete con;
        pauseSystem();
    }
    catch (sql::SQLException& e) {
        cerr << "Maintenance Report Error: " << e.what() << endl;
        pauseSystem();
    }
}

void reportGenerationMenu() {
    if (currentUserRole != "Manager") {
        system("cls");
        cout << "\n[!] ACCESS DENIED: This module is restricted to Managers only.\n";
        // Pause untuk makluman Access Denied
        cout << "\nPress Enter to continue...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cin.get();
        return;
    }

    int choice;
    do {
        system("cls");
        cout << "\n\n======== REPORT GENERATION MENU ========\n";
        cout << "1. Monthly Revenue Report\n";
        cout << "2. Car Popularity Report\n";
        cout << "3. Maintenance Report\n";
        cout << "0. Back to Admin Main Menu\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
        case 1:
            viewRevenueGraphicReport();
            break;
        case 2:
            viewCarPopularityReport();
            break;
        case 3:
            viewMaintenanceCostReport();
            break;
        case 0:
            break;
        default:
            cout << "Choice Invalid! \n";
            // Pause sekejap untuk mesej invalid
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
        }
    } while (choice != 0);
}