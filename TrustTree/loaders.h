#pragma once
#include <string>
#include "ExpenseArray.h"
#include "PeopleTable.h"


bool loadUsers(const std::string& path, PeopleTable& table);
int loadExpenses(const std::string& path, ExpenseArray& arr, const PeopleTable& people);