#pragma once
#include <mysql.h>
#include <string>
using namespace std;

// ===== TEAM STRUCT =====
struct Team {
    string id;
    string name;
};

// ===== TEAM FUNCTIONS =====
int fetchTeams(Team teams[], int maxTeams); // fills array, returns number of teams
void viewTeams();
void createTeam();
void updateTeam();
void deleteTeam();
void teamMenu();
string generateTeamID();
