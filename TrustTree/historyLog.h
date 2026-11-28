#pragma once
#include <string>
#include "models.h"

void beginAttempt(const Person& who, const std::string& action);   // opens an entry, assumed ALLOWED
void markDenied(const std::string& reason);                        // system refused: flip it to DENIED
void endAttempt();                                                 // closes the entry and adds it to the history
void showHistory(const Person& actor);                             // the History screen (Admin / Developer only)