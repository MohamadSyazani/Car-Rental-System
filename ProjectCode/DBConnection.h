#ifndef DBCONNECTION_H
#define DBCONNECTION_H

#include <mariadb/conncpp.hpp>

using namespace std;

extern std::string server;
extern std::string username;
extern std::string password;

sql::Connection* connectDB();

#endif 