#include <iostream>
#include <iomanip>
#include <mysql.h>
#include "login.h"
#include "team.h"
#include "participant.h"
#include "match.h"
#include "result.h"
#include "statistic.h"
#include "main_utils.h"
using namespace std;

const char* HOST = "127.0.0.1";
const char* USER = "root";
const char* PASS = "";
const char* DB = "tournament_db";
MYSQL* conn;

void showMainMenuHeader() {
    cout << "\n\n";
    cout << string(80, '=') << endl;
    cout << "RETURNING TO MAIN MENU" << endl;
    cout << string(80, '=') << endl;
}


bool connectDB() {
    conn = mysql_init(nullptr);
    if (!mysql_real_connect(conn, HOST, USER, PASS, DB, 3306, nullptr, 0)) {
        cout << "Database connection failed.\n";
        return false;
    }
    cout << "Database connected successfully.\n";
    return true;
}

// --- MAIN MENU INTERFACE ---
int main() {
    if (!connectDB()) return 1;

    int choice;
    do {
        showMainMenuHeader();
        viewLeaderboard();  

        cout << "\n===== MAIN MENU =====\n";
        cout << "1. View Matches\n";
        cout << "2. Game Statistics\n";
        cout << "3. Teams Participating\n";
        cout << "4. Organizer Page\n";
        cout << "5. Clear Screen\n";         
        cout << "6. Export Tournament Summary\n"; 
        cout << "0. Exit\n> ";
        choice = getValidatedChoice(0, 6); 

        if (choice == 1) {
            int subChoice;
            do {
                cout << "\n=== MATCHES MENU ===\n";
                cout << "1. View Upcoming Matches\n";
                cout << "2. View Completed Matches\n";
                cout << "0. Back to Main Menu\n> ";
                subChoice = getValidatedChoice(0, 2); 

                switch (subChoice) {
                case 1:
                    viewNextMatches();
                    break;
                case 2:
                    viewCompletedMatches();
                    break;
                case 0:
                    break;
                default:
                    cout << "Invalid option. Try again.\n";
                }
            } while (subChoice != 0);
        }
        else if (choice == 2) {
            statisticsMenu();
        }
        else if (choice == 3) {
            viewTeamParticipants();   // <-- call function to view team participants
        }
        else if (choice == 4) {
            // existing Organizer Page code
            Organizer loggedInOrganizer;   // <-- struct instead of string
            bool loggedIn = false;
            while (!loggedIn) {
                int opt;
                cout << "\n=== TOURNAMENT SYSTEM LOGIN ===\n";
                cout << "1. Login (Organizer)\n";
                cout << "2. Sign Up (Organizer)\n";
                cout << "0. Exit\n> ";
                opt = getValidatedChoice(0, 2); // 0–6 are valid main menu options


                if (opt == 1) {
                    loggedIn = loginOrganizer(conn, loggedInOrganizer);

                    if (!loggedIn) {
                        int c;
                        cout << "\n1. Try Login Again\n2. Forgot Password\n0. Back\n> ";
                        c = getValidatedChoice(0, 6); // 0–6 are valid main menu options
                        cin.ignore(99999, '\n');

                        if (c == 2) resetOrganizerPassword(conn);
                        else if (c == 0) continue;
                    }
                }
                else if (opt == 2) signUpOrganizer(conn);
                else if (opt == 0) { mysql_close(conn); return 0; }
            }

            // After login, continue with your existing system menus
            if (loggedIn) {
                int orgChoice;
                do {
                    cout << "\n=== ORGANIZER MENU ===\n";
                    cout << "1. Team Management\n";
                    cout << "2. Participant Management\n";
                    cout << "3. Match Scheduling\n";
                    cout << "4. Result\n";
                    cout << "5. Delete My Account\n";
                    cout << "0. Logout\n> ";
                    orgChoice = getValidatedChoice(0, 5);

                    if (orgChoice == 1) teamMenu();
                    else if (orgChoice == 2) participantMenu();
                    else if (orgChoice == 3) matchMenu();
                    else if (orgChoice == 4) resultMenu();
                    else if (orgChoice == 5) {
                        deleteOrganizerAccount(conn, loggedInOrganizer.email);
                        loggedIn = false; // log out after deletion
                        break;
                    }
                } while (orgChoice != 0);
            }
        }
        else if (choice == 5) {
            clearScreenOption();   // clear screen manually
        }
        else if (choice == 6) {
            exportTournamentSummary(conn); // export TXT manually
        }

    } while (choice != 0);

    mysql_close(conn);
    cout << "Disconnected.\n";
    return 0;
}
