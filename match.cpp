#include "match.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <mysql.h>
#include "team.h"
#include "main_utils.h"
using namespace std;

extern MYSQL* conn;

// --- VIEW MATCHES ---
void viewMatches() {
    const char* q =
        "SELECT m.matchID, t1.teamName, t2.teamName, m.matchTime, m.venue, m.roundNo "
        "FROM `match` m "
        "JOIN team t1 ON m.team1ID = t1.teamID "
        "JOIN team t2 ON m.team2ID = t2.teamID "
        "ORDER BY m.matchTime ASC";

    if (mysql_query(conn, q)) {
        cerr << "Failed to fetch matches: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return;

    cout << "\n=== MATCH SCHEDULE ===\n";
    cout << left
        << setw(10) << "MatchID"
        << setw(20) << "Team 1"
        << setw(20) << "Team 2"
        << setw(25) << "Match Time"
        << setw(30) << "Venue"
        << setw(5) << "Round" << endl;
    cout << string(110, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        cout << left
            << setw(10) << row[0]
            << setw(20) << row[1]
            << setw(20) << row[2]
            << setw(25) << row[3]
            << setw(30) << row[4]
            << setw(5) << row[5]
            << endl;
    }

    mysql_free_result(res);
}

// --- CREATE MATCH ---
void createMatch() {
    cout << "\n=== CREATE MATCH ===\n";
    viewTeams();

    string team1ID = getValidatedInput("Enter Team 1 ID (or 0 to Back): ", "team", "teamID");
    if (team1ID == "0") return;

    string team2ID = getValidatedInput("Enter Team 2 ID (or 0 to Back): ", "team", "teamID");
    if (team2ID == "0") return;

    if (team1ID == team2ID) {
        cout << "Error: Team 1 and Team 2 cannot be the same.\n";
        return;
    }

    string matchTime = getValidatedInput("Match Time (YYYY-MM-DD HH:MM:SS, or 0 to Back): ", "", "", true, false, true);
    if (matchTime == "0") return;

    string venue;
    cout << "Venue: ";
    getline(cin, venue);

    string roundStr = getValidatedInput("Round No: ", "", "", true, true, false);
    if (roundStr == "0") return;
    int roundNo = stoi(roundStr);

    // Generate matchID like M001
    MYSQL_RES* res;
    MYSQL_ROW row;
    string lastID = "M000";

    if (!mysql_query(conn, "SELECT matchID FROM `match` ORDER BY matchID DESC LIMIT 1")) {
        res = mysql_store_result(conn);
        if (res && (row = mysql_fetch_row(res))) lastID = row[0];
        if (res) mysql_free_result(res);
    }
    int num = stoi(lastID.substr(1)) + 1;
    char buf[10]; sprintf_s(buf, "M%03d", num);
    string matchID = buf;

    string organizerID = "O001"; // placeholder

    string q = "INSERT INTO `match` (matchID, team1ID, team2ID, matchTime, venue, roundNo, organizerID) VALUES ('" +
        matchID + "','" + team1ID + "','" + team2ID + "','" + matchTime + "','" + venue + "'," + to_string(roundNo) + ",'" + organizerID + "')";

    if (mysql_query(conn, q.c_str())) {
        cerr << "Failed to create match: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Match created successfully with ID " << matchID << ".\n";
}


// --- UPDATE MATCH ---
void updateMatch() {
    cout << "\n=== UPDATE MATCH ===\n";
    viewMatches();

    // Validate Match ID
    string id = getValidatedInput("\nMatch ID to update (or 0 to Back): ", "match", "matchID");
    if (id == "0") return;

    Match m; // use struct for new details
    viewTeams();

    // Validate Team IDs
    m.team1ID = getValidatedInput("New Team 1 ID: ", "team", "teamID");
    if (m.team1ID == "0") return;

    m.team2ID = getValidatedInput("New Team 2 ID: ", "team", "teamID");
    if (m.team2ID == "0") return;

    // Validate Match Time
    m.matchTime = getValidatedInput("New Match Time (YYYY-MM-DD HH:MM:SS): ", "match", "matchTime");
    if (m.matchTime == "0") return;

    // Venue is free text, no validation needed
    cout << "New Venue: "; getline(cin, m.venue);

    // Validate Round No
    string roundStr = getValidatedInput("New Round No: ", "match", "roundNo");
    if (roundStr == "0") return;
    m.roundNo = stoi(roundStr);

    string q = "UPDATE `match` SET "
        "team1ID='" + m.team1ID + "', "
        "team2ID='" + m.team2ID + "', "
        "matchTime='" + m.matchTime + "', "
        "venue='" + m.venue + "', "
        "roundNo=" + to_string(m.roundNo) +
        " WHERE matchID='" + id + "'";

    if (mysql_query(conn, q.c_str())) {
        cerr << "Error updating match: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Match updated successfully.\n";
}


// --- DELETE MATCH ---
void deleteMatch() {
    cout << "\n=== DELETE MATCH ===\n";
    viewMatches();

    string id = getValidatedInput("Enter Match ID to delete (or 0 to Back): ", "match", "matchID");
    if (id == "0") return;

    char confirm;
    cout << "Are you sure you want to delete match " << id << "? (y/n): ";
    cin >> confirm; cin.ignore(99999, '\n');
    if (confirm != 'y' && confirm != 'Y') return;

    string qDelete = "DELETE FROM `match` WHERE matchID='" + id + "'";
    if (mysql_query(conn, qDelete.c_str())) {
        cerr << "Failed to delete match: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Match deleted successfully.\n";
}

// --- MATCH MENU ---
void matchMenu() {
    int ch;
    do {
        cout << "\n=== MATCH MENU ===\n";
        cout << "1. View Matches\n";
        cout << "2. Create Match\n";
        cout << "3. Update Match\n";
        cout << "4. Delete Match\n";
        cout << "0. Back\n> ";
        ch = getValidatedChoice(0, 4);

        if (ch == 1) viewMatches();
        else if (ch == 2) createMatch();
        else if (ch == 3) updateMatch();
        else if (ch == 4) deleteMatch();
    } while (ch != 0);
}

void viewNextMatches() {
    const char* query =
        "SELECT m.matchID, m.matchTime, m.venue, m.roundNo, "
        "t1.teamName AS Team1, t2.teamName AS Team2 "
        "FROM `match` m "
        "JOIN team t1 ON m.team1ID = t1.teamID "
        "JOIN team t2 ON m.team2ID = t2.teamID "
        "WHERE m.matchID NOT IN (SELECT matchID FROM result) "
        "ORDER BY m.matchTime ASC";

    if (mysql_query(conn, query)) {
        cerr << "Failed to fetch next matches: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        cerr << "Could not get next matches result set: " << mysql_error(conn) << endl;
        return;
    }

    if (mysql_num_rows(res) == 0) {
        cout << "\nNo matches are set.\n";
        mysql_free_result(res);
        return;
    }

    cout << "\n=== NEXT MATCHES ===\n";
    cout << left
        << setw(10) << "Match ID"
        << setw(20) << "Date & Time"
        << setw(25) << "Venue"
        << setw(10) << "Round"
        << setw(25) << "Team" << endl;
    cout << string(90, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        cout << left
            << setw(10) << (row[0] ? row[0] : "-")
            << setw(20) << (row[1] ? row[1] : "-")
            << setw(25) << (row[2] ? row[2] : "-")
            << setw(10) << (row[3] ? row[3] : "0")
            << setw(25) << (row[4] ? row[4] : "-")
            << endl;
    }

    mysql_free_result(res);
}

void viewCompletedMatches() {
    const char* query =
        "SELECT m.matchID, t1.teamName, t2.teamName, r.team1Score, r.team2Score, r.mvp, m.matchTime "
        "FROM result r "
        "JOIN `match` m ON r.matchID = m.matchID "
        "JOIN team t1 ON m.team1ID = t1.teamID "
        "JOIN team t2 ON m.team2ID = t2.teamID "
        "ORDER BY m.matchTime ASC";

    if (mysql_query(conn, query)) {
        cerr << "Failed to fetch completed matches: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        cerr << "Could not get completed matches result set: " << mysql_error(conn) << endl;
        return;
    }

    if (mysql_num_rows(res) == 0) {
        cout << "\nNo completed matches yet.\n";
        mysql_free_result(res);
        return;
    }

    cout << "\n=== COMPLETED MATCHES ===\n";
    cout << left
        << setw(47) << "Match (Team1 vs Team2)"
        << setw(10) << "Score"
        << setw(35) << "Date & Time"
        << setw(25) << "MVP" << endl;
    cout << string(100, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        string matchName = (row[1] ? row[1] : "-") + string(" vs ") + (row[2] ? row[2] : "-");
        string score = (row[3] ? row[3] : "0") + string("-") + (row[4] ? row[4] : "0");
        string mvp = row[5] ? row[5] : "-";
        string datetime = row[6] ? row[6] : "-";

        cout << left
            << setw(47) << matchName
            << setw(10) << score
            << setw(35) << datetime
            << setw(25) << mvp
            << endl;
    }

    mysql_free_result(res);
}

