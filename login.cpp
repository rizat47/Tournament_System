#include "login.h"
#include <iostream>
#include <conio.h>
using namespace std;

extern MYSQL* conn;

string inputPassword() {
    string password;
    char ch;

    while ((ch = _getch()) != '\r') { // Enter key
        if (ch == '\b') { // Backspace
            if (!password.empty()) {
                password.pop_back();
                cout << "\b \b";
            }
        }
        else {
            password += ch;
            cout << '*';
        }
    }
    cout << endl;
    return password;
}

string generateOrganizerID(MYSQL* conn) {
    MYSQL_RES* res;
    MYSQL_ROW row;
    string lastID = "O000";

    if (mysql_query(conn, "SELECT organizerID FROM organizer ORDER BY organizerID DESC LIMIT 1"))
        return "O001";

    res = mysql_store_result(conn);
    if (res && (row = mysql_fetch_row(res))) lastID = row[0];
    if (res) mysql_free_result(res);

    int num = stoi(lastID.substr(1)) + 1;
    char buf[10];
    sprintf_s(buf, sizeof(buf), "O%03d", num);
    return string(buf);
}

void signUpOrganizer(MYSQL* conn) {
    Organizer org;
    cout << "\n=== SIGN UP (Organizer) ===\n";
    cout << "Organizer Name: "; getline(cin, org.organizerName);
    cout << "Email: "; getline(cin, org.email);
    cout << "Password: "; org.password = inputPassword();
    cout << "Phone: "; getline(cin, org.phone);

    org.organizerID = generateOrganizerID(conn);

    string q = "INSERT INTO organizer (organizerID, organizerName, email, password, phone) VALUES ('" +
        org.organizerID + "','" + org.organizerName + "','" + org.email + "','" + org.password + "','" + org.phone + "')";

    if (mysql_query(conn, q.c_str())) {
        cerr << "Sign up failed: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Sign up successful. Your Organizer ID is " << org.organizerID << ".\n";
}

void resetOrganizerPassword(MYSQL* conn) {
    string email, newPass;

    cout << "\n=== RESET PASSWORD ===\n";
    cout << "Enter your email: ";
    getline(cin, email);

    string checkQ = "SELECT organizerID FROM organizer WHERE email='" + email + "'";
    if (mysql_query(conn, checkQ.c_str())) {
        cerr << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        cout << "Email not found.\n";
        if (res) mysql_free_result(res);
        return;
    }
    mysql_free_result(res);

    cout << "Enter new password: ";
    newPass = inputPassword();

    string updateQ = "UPDATE organizer SET password='" + newPass + "' WHERE email='" + email + "'";
    if (mysql_query(conn, updateQ.c_str())) {
        cerr << mysql_error(conn) << endl;
        return;
    }

    cout << "Password reset successful.\n";
}


bool loginOrganizer(MYSQL* conn, Organizer& loggedIn) {
    string email;
    cout << "\n=== LOGIN (Organizer) ===\n";
    cout << "Email: ";
    getline(cin, email);

    // --- Step 0: Check if account is on lockdown ---
    string qCheckLock = "SELECT password FROM organizer WHERE email='" + email + "' LIMIT 1";
    if (mysql_query(conn, qCheckLock.c_str())) {
        cerr << "Query failed: " << mysql_error(conn) << endl;
        return false;
    }
    MYSQL_RES* resLock = mysql_store_result(conn);
    MYSQL_ROW rowLock = mysql_fetch_row(resLock);
    bool isLocked = false;
    if (rowLock && rowLock[0] && string(rowLock[0]) == "RESET_REQUIRED") {
        isLocked = true;
    }
    if (resLock) mysql_free_result(resLock);

    if (isLocked) {
        cout << "\nYour account is on lockdown due to multiple failed login attempts.\n";
        cout << "Please verify your phone number to reset your password.\n";

        string phoneInput;
        cout << "Enter registered phone number: ";
        getline(cin, phoneInput);

        string qVerify =
            "SELECT organizerID FROM organizer WHERE email='" + email +
            "' AND phone='" + phoneInput + "' LIMIT 1";

        if (mysql_query(conn, qVerify.c_str())) {
            cerr << "Verification failed: " << mysql_error(conn) << endl;
            return false;
        }

        MYSQL_RES* resVerify = mysql_store_result(conn);
        if (!resVerify || mysql_num_rows(resVerify) == 0) {
            cout << "Phone number verification failed. Returning to main menu.\n";
            if (resVerify) mysql_free_result(resVerify);
            return false;
        }
        mysql_free_result(resVerify);

        // Phone verified, allow reset
        string newPassword;
        cout << "Enter new password: ";
        newPassword = inputPassword();

        string qUpdate = "UPDATE organizer SET password='" + newPassword +
            "' WHERE email='" + email + "'";
        if (mysql_query(conn, qUpdate.c_str())) {
            cerr << "Password reset failed: " << mysql_error(conn) << endl;
            return false;
        }

        cout << "Password reset successful. Please log in again.\n";
        return false;  // force login again
    }

    // --- Normal login flow ---
    int attempts = 0;
    string password;
    while (attempts < 3) {
        cout << "Password: ";
        password = inputPassword();

        string qLogin = "SELECT organizerID, organizerName, phone "
            "FROM organizer WHERE email='" + email +
            "' AND password='" + password + "' LIMIT 1";

        if (mysql_query(conn, qLogin.c_str())) {
            cerr << "Login query failed: " << mysql_error(conn) << endl;
            return false;
        }

        MYSQL_RES* resLogin = mysql_store_result(conn);
        if (resLogin && mysql_num_rows(resLogin) > 0) {
            MYSQL_ROW row = mysql_fetch_row(resLogin);
            loggedIn.organizerID = row[0];
            loggedIn.organizerName = row[1];
            loggedIn.email = email;
            loggedIn.password = password;
            loggedIn.phone = row[2];
            mysql_free_result(resLogin);

            cout << "Login successful. Welcome, " << loggedIn.organizerName << "!\n";
            return true;
        }

        if (resLogin) mysql_free_result(resLogin);
        attempts++;
        cout << "Invalid password. Attempts left: " << (3 - attempts) << endl;
    }

    // --- Lock account after 3 failed attempts ---
    string qLock = "UPDATE organizer SET password='RESET_REQUIRED' WHERE email='" + email + "'";
    mysql_query(conn, qLock.c_str());
    cout << "Too many failed attempts. Your account is now on lockdown.\n";

    return false;
}



void deleteOrganizerAccount(MYSQL* conn, const string& email) {
    cout << "\n=== DELETE YOUR ACCOUNT ===\n";
    cout << "Are you sure? This action cannot be undone (1=yes, 0=no): ";
    int confirm; cin >> confirm; cin.ignore(99999, '\n');

    if (confirm != 1) {
        cout << "Account deletion cancelled.\n";
        return;
    }

    string q = "DELETE FROM organizer WHERE email='" + email + "'";
    if (mysql_query(conn, q.c_str())) {
        cerr << "Error deleting account: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Your account has been deleted successfully.\n";
}
