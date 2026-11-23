#pragma once
#include "models.h"
#include "PeopleTable.h"
#include "ExpenseArray.h"

// Shows menu that matches the person's role, until they log out.
void runSession(Person& who, PeopleTable& people, ExpenseArray& expenses);

//1st main screen: Login / Exit. Returns when the person chooses Exit
void runStartScreen(PeopleTable& people, ExpenseArray& expenses);