#ifndef ADMIN_H
#define ADMIN_H

#include <string>

using namespace std;

string generateAdminID(const string& role);
void registerAdmin();
bool loginAdmin();
void adminMenu(); 
void adminMainMenu(); 
void customerManagementMenu();
void viewAllCustomers();

#endif 