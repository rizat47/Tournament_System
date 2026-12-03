#include "participant.h"
#include "team.h"
#include "main_utils.h"
#include <mysql.h>
#include <iostream>
#include <iomanip>
#include <string>
using namespace std;

extern MYSQL* conn;

// --- GENERATE UNIQUE PARTICIPANT ID ---
string generateParticipantID() {
    MYSQL_RES* res;
    MYSQL_ROW row;
    string lastID = "P000";

    if (mysql_query(conn, "SELECT participantID FROM participant ORDER BY participantID DESC LIMIT 1"))
        return "P001";

    res = mysql_store_result(conn);
    if (res && (row = mysql_fetch_row(res))) lastID = row[0];
    if (res) mysql_free_result(res);

    int num = stoi(lastID.substr(1)) + 1;
    char buf[10];
    sprintf_s(buf, sizeof(buf), "P%03d", num);
    return string(buf);
}

// --- FETCH PARTICIPANTS INTO ARRAY ---
int fetchParticipants(Participant participants[], int maxParticipants) {
    const char* q =
        "SELECT p.participantID, p.fullName, p.gamePosition, p.email, p.phone, p.teamID, t.teamName "
        "FROM participant p JOIN team t ON p.teamID = t.teamID ORDER BY p.participantID ASC";

    if (mysql_query(conn, q)) {
        cerr << "Error fetching participants: " << mysql_error(conn) << endl;
        return 0;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return 0;

    int count = 0;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) && count < maxParticipants) {
        participants[count].id = row[0] ? row[0] : "";
        participants[count].name = row[1] ? row[1] : "";
        participants[count].position = row[2] ? row[2] : "";
        participants[count].email = row[3] ? row[3] : "";
        participants[count].phone = row[4] ? row[4] : "";
        participants[count].teamID = row[5] ? row[5] : "";
        participants[count].teamName = row[6] ? row[6] : "";
        count++;
    }

    mysql_free_result(res);
    return count;
}

// --- VIEW PARTICIPANTS ---
void viewParticipants() {
    const int MAX_PARTICIPANTS = 1000;
    Participant participants[MAX_PARTICIPANTS];
    int n = fetchParticipants(participants, MAX_PARTICIPANTS);

    cout << "\n=== PARTICIPANT LIST ===\n";
    cout << left
        << setw(10) << "ID"
        << setw(25) << "Full Name"
        << setw(30) << "Position"
        << setw(30) << "Email"
        << setw(15) << "Phone"
        << setw(20) << "Team" << endl;
    cout << string(120, '-') << endl;

    for (int i = 0; i < n; i++) {
        cout << left
            << setw(10) << participants[i].id
            << setw(25) << participants[i].name
            << setw(30) << participants[i].position
            << setw(30) << participants[i].email
            << setw(15) << participants[i].phone
            << setw(20) << participants[i].teamName
            << endl;
    }
}

// --- CREATE PARTICIPANT ---
void createParticipant() {
    cout << "\n=== ADD PARTICIPANT ===\n";
    viewTeams();

    string teamID = getValidatedInput("Select Team ID (or 0 to Back): ", "team", "teamID");
    if (teamID == "0") return;

    string name, position, email, phone;
    cout << "Full Name: "; getline(cin, name);
    cout << "Game Position: "; getline(cin, position);
    cout << "Email: "; getline(cin, email);
    cout << "Phone: "; getline(cin, phone);

    string participantID = generateParticipantID();

    string q = "INSERT INTO participant (participantID, fullName, gamePosition, email, phone, teamID) VALUES ('" +
        participantID + "','" + name + "','" + position + "','" + email + "','" + phone + "','" + teamID + "')";

    if (mysql_query(conn, q.c_str())) {
        cerr << "Error adding participant: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Participant added with ID " << participantID << ".\n";
}

// --- UPDATE PARTICIPANT ---
void updateParticipant() {
    cout << "\n=== UPDATE PARTICIPANT ===\n";
    viewParticipants();

    string id = getValidatedInput("\nParticipant ID to update (or 0 to Back): ", "participant", "participantID");
    if (id == "0") return;

    string newName, newPos, newEmail, newPhone;
    cout << "New Full Name: "; getline(cin, newName);
    cout << "New Game Position: "; getline(cin, newPos);
    cout << "New Email: "; getline(cin, newEmail);
    cout << "New Phone: "; getline(cin, newPhone);

    cout << "Change Team? (1=yes 0=no): ";
    int change = getValidatedChoice(0, 1);
    string q;
    if (change == 1) {
        viewTeams();
        string newTeamID;
        cout << "New Team ID: "; getline(cin, newTeamID);
        q = "UPDATE participant SET fullName='" + newName + "', gamePosition='" + newPos +
            "', email='" + newEmail + "', phone='" + newPhone + "', teamID='" + newTeamID +
            "' WHERE participantID='" + id + "'";
    }
    else {
        q = "UPDATE participant SET fullName='" + newName + "', gamePosition='" + newPos +
            "', email='" + newEmail + "', phone='" + newPhone +
            "' WHERE participantID='" + id + "'";
    }

    if (mysql_query(conn, q.c_str())) {
        cerr << "Error updating participant: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Participant updated successfully.\n";
}

// --- DELETE PARTICIPANT ---
void deleteParticipant() {
    cout << "\n=== DELETE PARTICIPANT ===\n";
    viewParticipants();

    string id = getValidatedInput("Participant ID to delete (or 0 to Back): ", "participant", "participantID");
    if (id == "0") return;

    string q = "DELETE FROM participant WHERE participantID='" + id + "'";
    if (mysql_query(conn, q.c_str())) {
        cerr << "Error deleting participant: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Participant deleted successfully.\n";
}

// --- PARTICIPANT MENU ---
void participantMenu() {
    int ch;
    do {
        cout << "\n=== PARTICIPANT MENU ===\n";
        cout << "1. View Participants\n";
        cout << "2. Add Participant\n";
        cout << "3. Update Participant\n";
        cout << "4. Delete Participant\n";
        cout << "0. Back\n> ";
        ch = getValidatedChoice(0, 4);

        if (ch == 1) viewParticipants();
        else if (ch == 2) createParticipant();
        else if (ch == 3) updateParticipant();
        else if (ch == 4) deleteParticipant();
    } while (ch != 0);
}

void viewTeamParticipants() {
    string ch;
    do {
        // Show all teams
        if (mysql_query(conn, "SELECT teamID, teamName FROM team ORDER BY teamID ASC")) {
            cerr << "Error fetching teams: " << mysql_error(conn) << endl;
            return;
        }

        MYSQL_RES* resTeams = mysql_store_result(conn);
        if (!resTeams) return;

        cout << "\n=== TEAMS PARTICIPATING ===\n";
        cout << left << setw(10) << "TeamID" << setw(30) << "Team Name" << endl;
        cout << string(40, '-') << endl;

        MYSQL_ROW row;
        // Print teams
        while ((row = mysql_fetch_row(resTeams))) {
            cout << left
                << setw(10) << (row[0] ? row[0] : "-")
                << setw(30) << (row[1] ? row[1] : "-") << endl;
        }
        mysql_free_result(resTeams);

        cout << "\nEnter TeamID to see participants (or 0 to Back): ";
        getline(cin, ch);

        if (ch == "0") break;

        // Check if entered TeamID exists in DB
        string checkQuery = "SELECT COUNT(*) FROM team WHERE teamID='" + ch + "'";
        if (mysql_query(conn, checkQuery.c_str())) {
            cerr << "Error validating TeamID: " << mysql_error(conn) << endl;
            continue;
        }

        MYSQL_RES* resCheck = mysql_store_result(conn);
        if (!resCheck) continue;

        row = mysql_fetch_row(resCheck);
        int exists = row ? atoi(row[0]) : 0;
        mysql_free_result(resCheck);

        if (!exists) {
            cout << "Invalid TeamID entered. Please try again.\n";
            continue;  // Loop back to team selection
        }

        string teamID = ch;  // valid TeamID

        // Show participants
        string qPart =
            "SELECT p.fullName, p.gamePosition, "
            "COUNT(DISTINCT r.matchID) AS mvpCount "
            "FROM participant p "
            "LEFT JOIN result r ON p.participantID = r.mvp "
            "WHERE p.teamID='" + teamID + "' "
            "GROUP BY p.participantID, p.fullName, p.gamePosition "
            "ORDER BY p.fullName ASC";

        if (mysql_query(conn, qPart.c_str())) {
            cerr << "Error fetching participants: " << mysql_error(conn) << endl;
            continue;
        }

        MYSQL_RES* resPart = mysql_store_result(conn);
        if (!resPart) continue;

        cout << "\n=== PARTICIPANTS IN TEAM " << teamID << " ===\n";
        cout << left << setw(25) << "Participant Name"
            << setw(30) << "Position"
            << setw(10) << "MVP Count" << endl;
        cout << string(60, '-') << endl;

        while ((row = mysql_fetch_row(resPart))) {
            cout << left
                << setw(25) << (row[0] ? row[0] : "-")
                << setw(30) << (row[1] ? row[1] : "-")
                << setw(10) << (row[2] ? row[2] : "0") << endl;
        }

        mysql_free_result(resPart);

        cout << "\nPress Enter to continue...";
        cin.ignore(99999, '\n');

    } while (true);
}




