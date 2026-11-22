#pragma once
#include "models.h"
#include "PeopleTable.h"

// Asks for username + password, 3 tries
// Returns the logged in Person, or nullptr after 3 fail 
Person* login(PeopleTable& people);