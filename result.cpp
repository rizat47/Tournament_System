#include "result.h"
#include "team.h"
#include "match.h"
#include "participant.h"
#include "main_utils.h"
#include <mysql.h>
#include <iostream>
#include <iomanip>
#include <string>
using namespace std;

extern MYSQL* conn;

// ========== VIEW RESULTS / LEADERBOARD ==========
void viewResults() {
    const char* q =
        "SELECT r.resultID, r.matchID, t.teamName, "
        "r.team1Score, r.team2Score, r.matchPoint, r.mvp "
        "FROM result r "
        "JOIN team t ON r.teamID = t.teamID "
        "ORDER BY r.resultID ASC";

    if (mysql_query(conn, q)) {
        cerr << "Failed to fetch results: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return;

    cout << "\n=== RESULTS TABLE ===\n";
    cout << left
        << setw(8) << "ResultID"
        << setw(10) << "MatchID"
        << setw(20) << "Team"
        << setw(12) << "Win"
        << setw(12) << "Lose"
        << setw(15) << "Match Point"
        << setw(20) << "MVP" << endl;
    cout << string(97, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        cout << left
            << setw(8) << (row[0] ? row[0] : "-")
            << setw(10) << (row[1] ? row[1] : "-")
            << setw(20) << (row[2] ? row[2] : "-")
            << setw(12) << (row[3] ? row[3] : "0")
            << setw(12) << (row[4] ? row[4] : "0")
            << setw(15) << (row[5] ? row[5] : "0")
            << setw(20) << (row[6] ? row[6] : "-")
            << endl;
    }

    mysql_free_result(res);
}

// ========== CREATE RESULT ==========
void createResult() {
    cout << "\n=== ADD RESULT ===\n";

    // 1. Show matches without results
    const char* qMatches =
        "SELECT m.matchID, t1.teamName, t2.teamName, m.matchTime, m.venue, m.roundNo "
        "FROM `match` m "
        "JOIN team t1 ON m.team1ID = t1.teamID "
        "JOIN team t2 ON m.team2ID = t2.teamID "
        "WHERE m.matchID NOT IN (SELECT DISTINCT matchID FROM result) "
        "ORDER BY m.matchTime ASC";

    if (mysql_query(conn, qMatches)) {
        cerr << "Failed to fetch matches: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* resMatches = mysql_store_result(conn);
    if (!resMatches || mysql_num_rows(resMatches) == 0) {
        cout << "No matches available to add results.\n";
        if (resMatches) mysql_free_result(resMatches);
        return;
    }

    cout << "\n=== MATCH SCHEDULE ===\n";
    cout << left
        << setw(8) << "MatchID"
        << setw(20) << "Team 1"
        << setw(20) << "Team 2"
        << setw(25) << "Match Time"
        << setw(30) << "Venue"
        << setw(6) << "Round" << endl;
    cout << string(109, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(resMatches))) {
        cout << left
            << setw(8) << row[0]
            << setw(20) << row[1]
            << setw(20) << row[2]
            << setw(25) << row[3]
            << setw(30) << row[4]
            << setw(6) << row[5] << endl;
    }
    mysql_free_result(resMatches);

    // 2. Select match
    string matchID = getValidatedInput("matchID", "match", "Enter Match ID: ");


    // 3. Get team IDs
    string team1ID, team2ID;
    string qTeams = "SELECT team1ID, team2ID FROM `match` WHERE matchID='" + matchID + "'";
    if (mysql_query(conn, qTeams.c_str())) {
        cerr << "Failed to fetch teams: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* resTeams = mysql_store_result(conn);
    if (resTeams && (row = mysql_fetch_row(resTeams))) {
        team1ID = row[0];
        team2ID = row[1];
    }
    else {
        cerr << "Match not found.\n";
        if (resTeams) mysql_free_result(resTeams);
        return;
    }
    mysql_free_result(resTeams);

    cout << "\nTeams in this match:\n";
    cout << "Team 1: " << team1ID << "\nTeam 2: " << team2ID << endl;

    // 4. Enter scores
    Result r; // use struct
    r.matchID = matchID;
    cout << "Team 1 Score: ";
    cin >> r.team1Score; cin.ignore(99999, '\n');
    cout << "Team 2 Score: ";
    cin >> r.team2Score; cin.ignore(99999, '\n');

    // 5. Determine winning teamID and matchPoint
    r.teamID = "NULL";
    r.matchPoint = 0;
    if (r.team1Score > r.team2Score) {
        r.teamID = team1ID;
        r.matchPoint = 3;
    }
    else if (r.team2Score > r.team1Score) {
        r.teamID = team2ID;
        r.matchPoint = 3;
    }
    else r.matchPoint = 1;

    // 6. Generate resultID
    string lastID = "R000";
    if (!mysql_query(conn, "SELECT resultID FROM result ORDER BY resultID DESC LIMIT 1")) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res && (row = mysql_fetch_row(res))) lastID = row[0];
        if (res) mysql_free_result(res);
    }
    int num = stoi(lastID.substr(1)) + 1;
    char buf[10]; sprintf_s(buf, "R%03d", num);
    r.resultID = buf;

    // 7. Select MVP
    string qParticipants =
        "SELECT participantID, fullName FROM participant WHERE teamID IN ('" + team1ID + "','" + team2ID + "')";
    if (mysql_query(conn, qParticipants.c_str())) {
        cerr << "Failed to fetch participants: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* resPart = mysql_store_result(conn);
    cout << "\nParticipants:\n";
    while ((row = mysql_fetch_row(resPart))) {
        cout << left << setw(10) << row[0] << setw(30) << row[1] << endl;
    }
    mysql_free_result(resPart);

    cout << "Enter MVP Participant ID: ";
    getline(cin, r.participantID);

    if (!r.participantID.empty()) {
        string qMVP = "SELECT fullName FROM participant WHERE participantID='" + r.participantID + "'";
        if (!mysql_query(conn, qMVP.c_str())) {
            MYSQL_RES* resMVP = mysql_store_result(conn);
            if (resMVP && (row = mysql_fetch_row(resMVP))) r.mvp = row[0];
            if (resMVP) mysql_free_result(resMVP);
        }
    }

    // 8. Insert result
    string qInsert =
        "INSERT INTO result (resultID, matchID, teamID, participantID, mvp, team1Score, team2Score, matchPoint) VALUES ('" +
        r.resultID + "','" + r.matchID + "','" + r.teamID + "','" + r.participantID + "','" +
        r.mvp + "'," + to_string(r.team1Score) + "," + to_string(r.team2Score) + "," +
        to_string(r.matchPoint) + ")";

    if (mysql_query(conn, qInsert.c_str())) {
        cerr << "Failed to add result: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Result added successfully! ResultID: " << r.resultID << endl;
}

// ========== UPDATE RESULT ==========
void updateResult() {
    cout << "\n=== UPDATE RESULT ===\n";
    viewResults();  // show existing results

    Result r; // struct
    r.resultID = getValidatedInput("resultID", "result", "Enter Result ID to update: ");


    cout << "New Team 1 Score: ";
    r.team1Score = getValidatedChoice(0, 999);  // numeric only, 0–999
    cout << "New Team 2 Score: ";
    r.team2Score = getValidatedChoice(0, 999);  // numeric only, 0–999

    // determine winning team
    r.teamID = "NULL";
    if (r.team1Score > r.team2Score) {
        string qTeam = "SELECT team1ID FROM `match` WHERE matchID=(SELECT matchID FROM result WHERE resultID='" + r.resultID + "')";
        if (!mysql_query(conn, qTeam.c_str())) {
            MYSQL_RES* res = mysql_store_result(conn);
            MYSQL_ROW row;
            if (res && (row = mysql_fetch_row(res))) r.teamID = "'" + string(row[0]) + "'";
            if (res) mysql_free_result(res);
        }
    }
    else if (r.team2Score > r.team1Score) {
        string qTeam = "SELECT team2ID FROM `match` WHERE matchID=(SELECT matchID FROM result WHERE resultID='" + r.resultID + "')";
        if (!mysql_query(conn, qTeam.c_str())) {
            MYSQL_RES* res = mysql_store_result(conn);
            MYSQL_ROW row;
            if (res && (row = mysql_fetch_row(res))) r.teamID = "'" + string(row[0]) + "'";
            if (res) mysql_free_result(res);
        }
    }

    cout << "New MVP Participant ID (leave blank to keep current): ";
    getline(cin, r.participantID);
    if (!r.participantID.empty()) {
        string qMVP = "SELECT fullName FROM participant WHERE participantID='" + r.participantID + "'";
        if (!mysql_query(conn, qMVP.c_str())) {
            MYSQL_RES* res = mysql_store_result(conn);
            MYSQL_ROW row;
            if (res && (row = mysql_fetch_row(res))) r.mvp = row[0];
            if (res) mysql_free_result(res);
        }
    }

    r.matchPoint = (r.team1Score == r.team2Score) ? 1 : 3;

    string qUpdate =
        "UPDATE result SET "
        "teamID=" + r.teamID + ", "
        "team1Score=" + to_string(r.team1Score) + ", "
        "team2Score=" + to_string(r.team2Score) + ", "
        "matchPoint=" + to_string(r.matchPoint);

    if (!r.participantID.empty())
        qUpdate += ", participantID='" + r.participantID + "', mvp='" + r.mvp + "'";

    qUpdate += " WHERE resultID='" + r.resultID + "'";

    if (mysql_query(conn, qUpdate.c_str())) {
        cerr << "Failed to update result: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Result updated successfully.\n";
}

// ========== DELETE RESULT ==========
void deleteResult() {
    cout << "\n=== DELETE RESULT ===\n";
    viewResults();

    string id;
    do {
        cout << "Enter Result ID to delete (or 0 to cancel): ";
        getline(cin, id);
        if (id == "0") return; // cancel delete

        string checkQuery = "SELECT resultID FROM result WHERE resultID='" + id + "'";
        if (mysql_query(conn, checkQuery.c_str())) {
            cerr << "Database error: " << mysql_error(conn) << endl;
            return;
        }

        MYSQL_RES* res = mysql_store_result(conn);
        if (!res) {
            cerr << "Database error.\n";
            return;
        }

        if (mysql_num_rows(res) == 0) {
            cout << "Result ID not found. Try again.\n";
            mysql_free_result(res);
        }
        else {
            mysql_free_result(res);
            break; // valid ID
        }
    } while (true);


    string q = "DELETE FROM result WHERE resultID='" + id + "'";
    if (mysql_query(conn, q.c_str())) {
        cerr << "Failed to delete result: " << mysql_error(conn) << endl;
        return;
    }

    cout << "Result deleted successfully.\n";
}

// ========== RESULT MENU ==========
void resultMenu() {
    int ch;
    do {
        cout << "\n=== RESULT MENU ===\n";
        cout << "1. View Results\n";
        cout << "2. Add Result\n";
        cout << "3. Update Result\n";
        cout << "4. Delete Result\n";
        cout << "0. Back\n> ";
        ch = getValidatedChoice(0, 4);

        switch (ch) {
        case 1: viewResults(); break;
        case 2: createResult(); break;
        case 3: updateResult(); break;
        case 4: deleteResult(); break;
        case 0: break;
        default: cout << "Invalid option.\n";
        }
    } while (ch != 0);
}
