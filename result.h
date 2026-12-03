#pragma once
#include <mysql.h>
#include <string>
using namespace std;

// ===== RESULT STRUCT =====
struct Result {
    string resultID;
    string matchID;
    string teamID;        // winning team (NULL if draw)
    string participantID; // MVP participant
    string mvp;           // MVP name
    int team1Score;
    int team2Score;
    int matchPoint;
};

// CRUD for results
void viewResults();
void createResult();
void updateResult();
void deleteResult();
void resultMenu();
