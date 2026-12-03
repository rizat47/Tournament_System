#pragma once
#include <mysql.h>
#include <string>
using namespace std;

struct Organizer {
    string organizerID;
    string organizerName;
    string email;
    string password;
    string phone;
};

// Function declarations
void resetOrganizerPassword(MYSQL* conn);
string inputPassword();
string generateOrganizerID(MYSQL* conn);
void signUpOrganizer(MYSQL* conn);
bool loginOrganizer(MYSQL* conn, Organizer& loggedIn);
void deleteOrganizerAccount(MYSQL* conn, const string& email);
