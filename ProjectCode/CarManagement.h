#ifndef CARMANAGEMENT_H
#define CARMANAGEMENT_H

#include <string>

using namespace std;

string generateCarID();
void addCar();
void viewAllCars(bool selectionMode = false, bool forCustomer = false);
void editCar();
void deleteCar();
void carManagementMenu();

#endif 