#pragma once
#include "models.h"

// THE rule of the whole project, 


bool isAdminOrDev(const Person& p);


bool canAccess(const Person& actor, const Expense& e);
