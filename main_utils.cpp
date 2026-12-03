#include "main_utils.h"
#include <iostream>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <cstdlib>
using namespace std;

bool validateInteger(const string& value) {
    if (value.empty()) return false;
    for (char c : value) if (c < '0' || c > '9') return false;
    return true;
}


bool validateDateTime(const string& value) {
    if (value.length() != 19) return false; // YYYY-MM-DD HH:MM:SS

    try {
        int y = stoi(value.substr(0, 4));
        int m = stoi(value.substr(5, 2));
        int d = stoi(value.substr(8, 2));
        int h = stoi(value.substr(11, 2));
        int min = stoi(value.substr(14, 2));
        int s = stoi(value.substr(17, 2));

        // check separators
        if (value[4] != '-' || value[7] != '-' || value[10] != ' ' || value[13] != ':' || value[16] != ':') return false;

        // check ranges
        if (m < 1 || m > 12) return false;
        if (d < 1 || d > 31) return false;
        if (h < 0 || h > 23) return false;
        if (min < 0 || min > 59) return false;
        if (s < 0 || s > 59) return false;

    }
    catch (...) {
        return false;
    }

    return true;
}

string getValidatedInput(
    const string& prompt,
    const string& table,
    const string& column,
    bool allowZeroToBack,
    bool checkInteger,
    bool checkDateTime
) {
    string input;
    while (true) {
        cout << prompt;
        getline(cin, input);

        if (allowZeroToBack && input == "0") return "0";

        if (!table.empty() && !column.empty() && !validateDBInput(table, column, input)) {
            cout << "Error: '" << input << "' does not exist in " << table << "." << endl;
            continue;
        }

        if (checkInteger && !validateInteger(input)) {
            cout << "Error: Please enter a valid number." << endl;
            continue;
        }

        if (checkDateTime && !validateDateTime(input)) {
            cout << "Error: Please enter date and time in YYYY-MM-DD HH:MM:SS format." << endl;
            continue;
        }

        return input;
    }
}

bool validateDBInput(const string& table, const string& column, const string& value) {
    string query = "SELECT COUNT(*) FROM `" + table + "` WHERE `" + column + "`='" + value + "'";

    if (mysql_query(conn, query.c_str())) {
        cerr << "Database query error: " << mysql_error(conn) << endl;
        return false; // fail safe
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return false;

    MYSQL_ROW row = mysql_fetch_row(res);
    bool exists = false;
    if (row && row[0]) exists = (atoi(row[0]) > 0);

    mysql_free_result(res);
    return exists;
}

void clearScreenOption() {
    system("cls");
    cout << "Screen cleared. Press ENTER to continue...";
    cin.ignore(99999, '\n');
}

void exportTournamentSummary(MYSQL* conn) {
    time_t now = time(nullptr);
    tm local{};
    localtime_s(&local, &now);

    char filename[120];
    strftime(filename, sizeof(filename),
        "tournament_summary_%Y-%m-%d_%H-%M-%S.txt", &local);

    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not create the report file. Check folder permissions." << endl;
        return;
    }

    file << "=== TOURNAMENT SUMMARY REPORT ===\n";
    file << "Generated on: " << put_time(&local, "%Y-%m-%d %H:%M:%S") << "\n\n";

    // ------------------ TOTAL COUNTS ------------------
    const char* countQ =
        "SELECT "
        "(SELECT COUNT(*) FROM team), "
        "(SELECT COUNT(*) FROM participant), "
        "(SELECT COUNT(*) FROM `match`), "
        "(SELECT COUNT(*) FROM result)";

    if (!mysql_query(conn, countQ)) {
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row) {
            file << "Total Teams        : " << row[0] << "\n";
            file << "Total Participants : " << row[1] << "\n";
            file << "Total Matches      : " << row[2] << "\n";
            file << "Results Recorded   : " << row[3] << "\n\n";
        }
        mysql_free_result(res);
    }

    // ------------------ CHAMPION TEAM ------------------
    const char* championQ =
        "SELECT teamName, points "
        "FROM team "
        "ORDER BY points DESC LIMIT 1";

    if (!mysql_query(conn, championQ)) {
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row) {
            file << "Champion Team\n";
            file << "-------------\n";
            file << "Team Name : " << row[0] << "\n";
            file << "Points    : " << row[1] << "\n\n";
        }
        mysql_free_result(res);
    }

    // ------------------ BEST PLAYER IN TOURNAMENT ------------------
    const char* mvpQ =
        "SELECT p.fullName, t.teamName, COUNT(r.resultID) AS mvpCount "
        "FROM result r "
        "JOIN participant p ON r.participantID = p.participantID "
        "JOIN team t ON p.teamID = t.teamID "
        "GROUP BY p.participantID "
        "ORDER BY mvpCount DESC LIMIT 1";

    if (!mysql_query(conn, mvpQ)) {
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row) {
            file << "Best Player in Tournament\n";
            file << "------------------------\n";
            file << "Name      : " << row[0] << "\n";
            file << "Team      : " << row[1] << "\n";
            file << "MVP Count : " << row[2] << "\n\n";
        }
        mysql_free_result(res);
    }

    // ------------------ MOST USED VENUE ------------------
    const char* venueQ =
        "SELECT venue, COUNT(*) AS totalMatches "
        "FROM `match` "
        "GROUP BY venue "
        "ORDER BY totalMatches DESC LIMIT 1";

    if (!mysql_query(conn, venueQ)) {
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row) {
            file << "Most Used Venue\n";
            file << "---------------\n";
            file << "Venue   : " << row[0] << "\n";
            file << "Matches : " << row[1] << "\n\n";
        }
        mysql_free_result(res);
    }

    // ------------------ TEAMS PARTICIPATING ------------------
    file << "Teams Participating & Average Score per Match\n";
    file << "-------------------------------------------\n";

    const char* teamsQ = "SELECT teamID, teamName FROM team ORDER BY teamName";
    if (!mysql_query(conn, teamsQ)) {
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            string teamID = row[0];
            string teamName = row[1];

            // Calculate average score per match
            string avgQ = "SELECT SUM(CASE WHEN team1ID='" + teamID +
                "' THEN team1Score ELSE team2Score END)/COUNT(*) "
                "FROM `match` m "
                "JOIN result r ON m.matchID=r.matchID "
                "WHERE team1ID='" + teamID + "' OR team2ID='" + teamID + "'";

            double avgScore = 0;
            if (!mysql_query(conn, avgQ.c_str())) {
                MYSQL_RES* resAvg = mysql_store_result(conn);
                MYSQL_ROW avgRow = mysql_fetch_row(resAvg);
                if (avgRow && avgRow[0]) avgScore = atof(avgRow[0]);
                if (resAvg) mysql_free_result(resAvg);
            }

            file << "- " << teamName << " | Avg Score per Match: " << fixed << setprecision(2) << avgScore << "\n";
        }
        file << "\n";
        mysql_free_result(res);
    }

    // ------------------ POINTS STATISTICS ------------------
    const char* pointsQ =
        "SELECT MAX(points), AVG(points) FROM team";

    if (!mysql_query(conn, pointsQ)) {
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row) {
            file << "Points Statistics\n";
            file << "-----------------\n";
            file << "Highest Points : " << row[0] << "\n";
            file << "Average Points : " << row[1] << "\n\n";
        }
        mysql_free_result(res);
    }

    file << "=== END OF REPORT ===\n";
    file.close();

    cout << "\nTournament summary exported successfully.\n";
}


int getValidatedChoice(int minOption, int maxOption) {
    int choice;
    while (true) {
        cin >> choice;
        if (cin.fail() || choice < minOption || choice > maxOption) {
            cin.clear(); // clear error flag
            cin.ignore(99999, '\n'); // discard invalid input
            cout << "Invalid input. Enter a number between " << minOption << " and " << maxOption << ": ";
        }
        else {
            cin.ignore(99999, '\n'); // discard any extra input
            return choice;
        }
    }
}
