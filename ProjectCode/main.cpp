#include <iostream>
#include <stdlib.h>
#include <string>
#include <limits> 
#include <mariadb/conncpp.hpp>
#include "DBConnection.h"
#include "Admin.h"
#include "Customer.h"
#include "CarManagement.h"
#include "RentalManagement.h"
#include "ReportGeneration.h"
#include "Global.h"

string currentAdminID = "";
string currentUserRole = "";
string currentUserName = "";
string currentCustomerID = "";

using namespace std; 

void mainMenu() {
    int choice;

    do {
        system("cls");
        cout << "\n====================================\n";
        cout << "    CAR RENTAL SYSTEM MAIN MENU     ";
        cout << "\n====================================\n";
        cout << "1. Administrator Login/Register\n";
        cout << "2. Customer Login/Register\n";
        cout << "0. Exit Program\n";
        cout << "Choose an option: ";

        if (!(cin >> choice)) {
            cout << "\nInvalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
        case 1:
            adminMenu();
            break;
        case 2:
            customerMenu();
            break;
        case 0:
            cout << "Exiting program...\n";
            break;
        default:
            cout << "Invalid choice! Try again.\n";
        }
    } while (choice != 0);
}


int main() {
    //cout << "Connecting to database...\n";
    sql::Connection* test = nullptr;
    try {
        test = connectDB();
        delete test;
        //cout << "Database connection OK.\n\n";
        mainMenu();
    }
    catch (sql::SQLException& e) {
        cout << "Connection failed: " << e.what() << endl;
        if (test) delete test;
    }

    system("pause");
    return 0;
}