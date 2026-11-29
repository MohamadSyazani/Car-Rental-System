#ifndef PAYMENTMANAGEMENT_H
#define PAYMENTMANAGEMENT_H

#include <string>
#include <mariadb/conncpp.hpp>
#include <vector>

std::string generatePaymentID();
void makePayment(const std::string& customerId);
void viewPaymentHistory(const std::string& customerId);
void paymentManagementMenuAdmin();
void viewAllPayments();
void updatePaymentDetails();
void deletePayment();
extern std::string currentCustomerID;

#endif 
