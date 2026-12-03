#pragma once
#include <string>
#include <mysql.h>

extern MYSQL* conn;

// Clear console screen manually
void clearScreenOption();

// Export tournament summary manually
void exportTournamentSummary(MYSQL* conn);

int getValidatedChoice(int minOption, int maxOption);
bool validateDBInput(const std::string& table, const std::string& column, const std::string& value);
bool validateInteger(const std::string& value);
bool validateDateTime(const std::string& value); // manual parse
std::string getValidatedInput(
    const std::string& prompt,
    const std::string& table = "",
    const std::string& column = "",
    bool allowZeroToBack = true,
    bool checkInteger = false,
    bool checkDateTime = false
);