#pragma once
#include <mysql.h>
#include <string>
using namespace std;

// ===== MATCH STRUCT =====
struct Match {
    string id;
    string team1ID;
    string team2ID;
    string matchTime;
    string venue;
    int roundNo;
    string organizerID;
};

// CRUD for matches
void viewMatches();
void createMatch();
void updateMatch();
void deleteMatch();
void matchMenu();
void viewNextMatches();
void viewCompletedMatches();

