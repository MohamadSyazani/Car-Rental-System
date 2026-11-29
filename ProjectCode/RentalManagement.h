#ifndef RENTALMANAGEMENT_H
#define RENTALMANAGEMENT_H

#include <string>
#include <mariadb/conncpp.hpp>

std::string generateRentalID();
bool isCarAvailable(const std::string& carId); 
void updateCarStatus(const std::string& carId, const std::string& newStatus); 
void rentCar();
void viewRentStatus(const std::string& customerId);
void rentalManagementMenuAdmin();
void viewAllRentals();
void approveRental();
void returnCar(); 
void updateRentalRecord();
void deleteRental();

extern std::string currentCustomerID;
extern std::string currentAdminID;

#endif 