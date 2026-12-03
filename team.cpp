#include "team.h"
#include "main_utils.h"
#include <iostream>
#include <iomanip>
using namespace std;

extern MYSQL* conn;

// --- GENERATE UNIQUE TEAM ID ---
string generateTeamID() {
    MYSQL_RES* res;
    MYSQL_ROW row;
    string lastID = "T000";

    if (mysql_query(conn, "SELECT teamID FROM team ORDER BY teamID DESC LIMIT 1")) return "T001";
    res = mysql_store_result(conn);
    if (res && (row = mysql_fetch_row(res))) lastID = row[0];
    if (res) mysql_free_result(res);

    int num = stoi(lastID.substr(1)) + 1;
    char buf[10];
    sprintf_s(buf, sizeof(buf), "T%03d", num);
    return string(buf);
}

// --- FETCH TEAMS INTO ARRAY ---
int fetchTeams(Team teams[], int maxTeams) {
    if (mysql_query(conn, "SELECT teamID, teamName FROM team ORDER BY teamID ASC")) {
        cerr << "Error fetching teams: " << mysql_error(conn) << endl;
        return 0;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return 0;

    int count = 0;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) && count < maxTeams) {
        teams[count].id = row[0] ? row[0] : "";
        teams[count].name = row[1] ? row[1] : "";
        count++;
    }

    mysql_free_result(res);
    return count;
}

// --- VIEW TEAMS ---
void viewTeams() {
    const int MAX_TEAMS = 100;
    Team teams[MAX_TEAMS];
    int n = fetchTeams(teams, MAX_TEAMS);

    cout << "\n=== TEAM LIST ===\n";
    cout << left << setw(10) << "ID" << setw(30) << "Team Name" << endl;
    cout << string(40, '-') << endl;

    for (int i = 0; i < n; i++) {
        cout << left << setw(10) << teams[i].id << setw(30) << teams[i].name << endl;
    }
}

// --- CREATE TEAM ---
void createTeam() {
    string name;
    cout << "\n=== CREATE TEAM ===\n";
    cout << "Team Name: "; getline(cin, name);

    string newID = generateTeamID();
    string q = "INSERT INTO team (teamID, teamName) VALUES ('" + newID + "','" + name + "')";
    if (mysql_query(conn, q.c_str())) {
        cerr << "Error creating team: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Team created with ID " << newID << ".\n";
}

// --- UPDATE TEAM ---
void updateTeam() {
    cout << "\n=== UPDATE TEAM ===\n";
    viewTeams();

    string id, name;
    cout << "\nTeam ID to update: "; getline(cin, id);
    cout << "New Team Name: "; getline(cin, name);

    string q = "UPDATE team SET teamName='" + name + "' WHERE teamID='" + id + "'";
    if (mysql_query(conn, q.c_str())) {
        cerr << "Error updating team: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Team updated successfully.\n";
}

// --- DELETE TEAM ---
void deleteTeam() {
    cout << "\n=== DELETE TEAM ===\n";
    viewTeams();

    string id;
    cout << "\nTeam ID to delete(0 to go back): "; getline(cin, id);
    if (id == "0") return;

    string q = "DELETE FROM team WHERE teamID='" + id + "'";
    if (mysql_query(conn, q.c_str())) {
        cerr << "Error deleting team: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Team deleted successfully.\n";
    viewTeams();
}

// --- TEAM MENU ---
void teamMenu() {
    int ch;
    do {
        cout << "\n=== TEAM MENU ===\n";
        cout << "1. View Teams\n";
        cout << "2. Create Team\n";
        cout << "3. Update Team\n";
        cout << "4. Delete Team\n";
        cout << "0. Back\n> ";
        ch = getValidatedChoice(0, 4);

        if (ch == 1) viewTeams();
        else if (ch == 2) createTeam();
        else if (ch == 3) updateTeam();
        else if (ch == 4) deleteTeam();
    } while (ch != 0);
}
