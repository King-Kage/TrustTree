#pragma once
#include "models.h"
#include "PeopleTable.h"

// Shows the menu that matches the person's role, until they log out
void runSession(Person& who);

// The 1st screen: Login / Exit. Returns when the person chooses Exit
void runStartScreen(PeopleTable& people);