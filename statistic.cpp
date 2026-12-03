#include "statistic.h"
#include "main_utils.h"
#include <mysql.h>
#include <iostream>
#include <iomanip>
#include <string>
using namespace std;

extern MYSQL* conn;

// Add this above viewLeaderboard() or in the same cpp file
void sortLeaderboard(string teamIDs[], string teamNames[], TeamStats stats[], int size)
{
    // Simple selection sort
    for (int i = 0; i < size - 1; i++) {
        int maxIdx = i;

        for (int j = i + 1; j < size; j++) {
            int netJ = stats[j].scoreFor - stats[j].scoreAgainst;
            int netMax = stats[maxIdx].scoreFor - stats[maxIdx].scoreAgainst;

            if (stats[j].points > stats[maxIdx].points ||
                (stats[j].points == stats[maxIdx].points && netJ > netMax)) {
                maxIdx = j;
            }
        }

        if (maxIdx != i) {
            swap(teamIDs[i], teamIDs[maxIdx]);
            swap(teamNames[i], teamNames[maxIdx]);
            swap(stats[i], stats[maxIdx]);
        }
    }
}


void viewLeaderboard()
{
    const char* q = "SELECT teamID, teamName FROM team";

    if (mysql_query(conn, q)) {
        cerr << "Failed to fetch teams: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return;

    // --- Step 1: Store all teams in arrays ---
    const int MAX_TEAMS = 50; // adjust if you have more teams
    string teamIDs[MAX_TEAMS];
    string teamNames[MAX_TEAMS];
    TeamStats stats[MAX_TEAMS];
    int count = 0;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) && count < MAX_TEAMS) {
        teamIDs[count] = row[0] ? row[0] : "";
        teamNames[count] = row[1] ? row[1] : "-";
        stats[count] = calculateTeamStats(teamIDs[count]);
        count++;
    }

    mysql_free_result(res);

    // --- Step 2: Sort teams by points and net ---
    sortLeaderboard(teamIDs, teamNames, stats, count);

    // --- Step 3: Print leaderboard ---
    cout << "\n=== TOURNAMENT LEADERBOARD ===\n\n";
    cout << left
        << setw(5) << "Rank"
        << setw(25) << "Team"
        << setw(15) << "Match Played"
        << setw(6) << "Wins"
        << setw(6) << "Draws"
        << setw(6) << "Loses"
        << setw(10) << "Score"
        << setw(10) << "Netscore"
        << setw(8) << "Points"
        << endl;

    cout << string(91, '-') << endl;

    for (int i = 0; i < count; i++) {
        int MP = stats[i].W + stats[i].D + stats[i].L;

        cout << left
            << setw(5) << i + 1
            << setw(25) << teamNames[i]
            << setw(15) << MP
                << setw(6) << stats[i].W
                << setw(6) << stats[i].D
                << setw(6) << stats[i].L
                << setw(10) << (to_string(stats[i].scoreFor) + "-" + to_string(stats[i].scoreAgainst))
                << setw(10) << stats[i].net
                << setw(8) << stats[i].points
                << endl;
    }

}


void playerStatistics() {
    const char* q =
        "SELECT p.fullName, t.teamName, COUNT(r.resultID) AS mvpCount "
        "FROM result r "
        "JOIN participant p ON r.participantID = p.participantID "

        "JOIN team t ON p.teamID = t.teamID "
        "GROUP BY p.fullName, t.teamName "
        "ORDER BY mvpCount DESC";

    if (mysql_query(conn, q)) {
        cerr << "Failed to fetch player statistics: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return;

    cout << "\n=== MVP STATISTICS ===\n";
    cout << left
        << setw(30) << "Player"
        << setw(25) << "Team"
        << setw(20) << "No. of MVPs" << endl;
    cout << string(65, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        cout << left
            << setw(30) << row[0]
            << setw(25) << row[1]
            << setw(20) << row[2]
            << endl;
    }

    mysql_free_result(res);
}

void statisticsMenu() {
    int ch;
    do {
        cout << "\n=== GAME STATISTICS ===\n";
        cout << "1. View Leaderboard\n";
        cout << "2. Player (MVP) Statistics\n";
        cout << "3. Team Statistics\n";  // <-- new option
        cout << "0. Back\n> ";
        ch = getValidatedChoice(0, 3);

        switch (ch) {
        case 1: viewLeaderboard(); break;
        case 2: playerStatistics(); break;
        case 3: viewEnhancedTeamStats(); break;  // <-- call new function
        case 0: break;
        default: cout << "Invalid option.\n";
        }
    } while (ch != 0);
}


TeamStats calculateTeamStats(const string& teamID) {
    TeamStats stats;

    string query =
        "SELECT r.team1Score, r.team2Score, m.team1ID, m.team2ID "
        "FROM result r "
        "JOIN `match` m ON r.matchID = m.matchID "
        "WHERE m.team1ID='" + teamID + "' OR m.team2ID='" + teamID + "'";

    if (mysql_query(conn, query.c_str())) {
        cerr << "Failed to fetch matches for team " << teamID << ": "
            << mysql_error(conn) << endl;
        return stats;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return stats;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        int t1Score = row[0] ? atoi(row[0]) : 0;
        int t2Score = row[1] ? atoi(row[1]) : 0;
        string t1ID = row[2] ? row[2] : "";
        string t2ID = row[3] ? row[3] : "";

        int gf = 0, ga = 0;
        if (teamID == t1ID) {
            gf = t1Score;
            ga = t2Score;
        }
        else {
            gf = t2Score;
            ga = t1Score;
        }

        stats.scoreFor += gf;
        stats.scoreAgainst += ga;
        stats.net += (gf - ga);

        if (gf > ga) {
            stats.W++;
            stats.points += 3;
        }
        else if (gf == ga) {
            stats.D++;
            stats.points += 1;
        }
        else {
            stats.L++;
        }
    }

    mysql_free_result(res);
    return stats;
}

void viewEnhancedTeamStats() {
    const char* qTeams = "SELECT teamID, teamName FROM team ORDER BY teamID ASC";

    if (mysql_query(conn, qTeams)) {
        cerr << "Error fetching teams: " << mysql_error(conn) << endl;
        return;
    }

    MYSQL_RES* resTeams = mysql_store_result(conn);
    if (!resTeams) return;

    cout << "\n=== TEAM STATISTICS ===\n";
    cout << left << setw(20) << "Team Name"
        << setw(15) << "Matches"
        << setw(15) << "Total Score"
        << setw(15) << "Avg Score"
        << setw(15) << "Win Rate (%)"
        << setw(30) << "Best Match" << endl;
    cout << string(95, '-') << endl;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(resTeams))) {
        string teamID = row[0] ? row[0] : "";
        string teamName = row[1] ? row[1] : "-";

        string qResults =
            "SELECT r.matchID, m.team1ID, m.team2ID, "
            "t1.teamName, t2.teamName, "
            "r.team1Score, r.team2Score, r.teamID AS winnerID "
            "FROM result r "
            "JOIN `match` m ON r.matchID = m.matchID "
            "JOIN team t1 ON m.team1ID = t1.teamID "
            "JOIN team t2 ON m.team2ID = t2.teamID "
            "WHERE m.team1ID='" + teamID + "' OR m.team2ID='" + teamID + "'";

        if (mysql_query(conn, qResults.c_str())) {
            cerr << "Error fetching results: " << mysql_error(conn) << endl;
            continue;
        }

        MYSQL_RES* resResults = mysql_store_result(conn);
        int wins = 0, draws = 0, totalMatches = 0;
        int totalScore = 0;
        string bestMatch = "-";
        int maxScore = -1;

        MYSQL_ROW r;
        while ((r = mysql_fetch_row(resResults))) {
            totalMatches++;

            string team1ID = r[1] ? r[1] : "";
            string team2ID = r[2] ? r[2] : "";
            string team1Name = r[3] ? r[3] : "";
            string team2Name = r[4] ? r[4] : "";
            int t1Score = r[5] ? stoi(r[5]) : 0;
            int t2Score = r[6] ? stoi(r[6]) : 0;
            string winner = r[7] ? r[7] : "NULL";

            int teamScore = (team1ID == teamID) ? t1Score : t2Score;
            totalScore += teamScore;

            if (t1Score == t2Score) draws++;
            else if (winner == teamID) wins++;

            if (teamScore > maxScore) {
                maxScore = teamScore;
                bestMatch = team1Name + " vs " + team2Name +
                    " (" + (r[0] ? r[0] : "-") + ")";
            }
        }

        if (resResults) mysql_free_result(resResults);

        double winRate = 0;
        if (totalMatches > 0) {
            winRate = ((wins + 0.5 * draws) / totalMatches) * 100.0;
        }
        double avgScore = 0;
        if (totalMatches > 0) {
            avgScore = (double)totalScore / totalMatches;
        }


        cout << left
            << setw(20) << teamName
            << setw(15) << totalMatches
            << setw(15) << totalScore
            << setw(15) << fixed << setprecision(2) << avgScore
            << setw(15) << fixed << setprecision(2) << winRate
            << setw(30) << bestMatch << endl;
    }

    mysql_free_result(resTeams);
}




