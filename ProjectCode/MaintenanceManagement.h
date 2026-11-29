#ifndef MAINTENANCE_MANAGEMENT_H
#define MAINTENANCE_MANAGEMENT_H

#include <iostream>
#include <string>
#include <iomanip>
#include <limits> 
#include <mariadb/conncpp.hpp> 

std::string generateMaintenanceID();
void maintenanceManagementMenuAdmin();
void addMaintenanceRecord();
void viewMaintenanceRecords();
void editMaintenanceRecord();
void removeCarFromMaintenance(); 
void deleteMaintenanceRecord();

#endif 