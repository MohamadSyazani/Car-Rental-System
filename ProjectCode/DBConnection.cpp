#include "DBConnection.h"
#include "Admin.h"
#include "CarManagement.h"
#include "Customer.h"
#include "RentalManagement.h"
#include "ReportGeneration.h"

#include <iostream>

using namespace std;

std::string server = "jdbc:mariadb://127.0.0.1:3306/carrental";
std::string username = "root";
std::string password = "";

sql::Connection* connectDB() {
    sql::Driver* driver = sql::mariadb::get_driver_instance();
    return driver->connect(server, username, password);
}