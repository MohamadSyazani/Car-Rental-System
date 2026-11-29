#include "Utils.h"
#include <iostream>
#include <ctime>
#include <sstream>

using namespace std;

bool isPasswordStrong(const string& password) {
    if (password.length() < 7) {
        cout << "[!] Password must be at least 7 characters long.\n";
        return false;
    }

    bool hasUpper = false;
    bool hasDigit = false;
    bool hasSpecial = false;

    for (char ch : password) {
        if (isupper(ch)) hasUpper = true;
        else if (isdigit(ch)) hasDigit = true;
        else if (!isalnum(ch)) hasSpecial = true;
    }

    if (!hasUpper) {
        cout << "[!] Password must contain at least one uppercase letter.\n";
        return false;
    }
    if (!hasDigit) {
        cout << "[!] Password must contain at least one digit.\n";
        return false;
    }
    if (!hasSpecial) {
        cout << "[!] Password must contain at least one special character.\n";
        return false;
    }
    return true;
}

void pauseSystem() {
    cout << "\nPress Enter to continue...";
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    string dummy;
    getline(cin, dummy); // tunggu Enter sekali je
}
