#pragma once
#include <string>
using namespace std;

// ===== PARTICIPANT STRUCT =====
struct Participant {
    string id;
    string name;
    string position;
    string email;
    string phone;
    string teamID;
    string teamName;  // for display
};

// ===== PARTICIPANT FUNCTIONS =====
int fetchParticipants(Participant participants[], int maxParticipants); // fills array, returns count
void createParticipant();
void viewParticipants();
void updateParticipant();
void deleteParticipant();
void viewTeamParticipants();
void participantMenu();
string generateParticipantID();