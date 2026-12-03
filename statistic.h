#pragma once
#include <string>
using namespace std;

struct TeamStats {
    int W = 0;           
    int D = 0;            
    int L = 0;            
    int scoreFor = 0;     
    int scoreAgainst = 0; 
    int net = 0;          
    int points = 0;     
};


void sortLeaderboard(string teamIDs[], string teamNames[], TeamStats stats[], int size);
void statisticsMenu();
void viewLeaderboard();
void playerStatistics();
TeamStats calculateTeamStats(const string& teamID);
void viewEnhancedTeamStats();

