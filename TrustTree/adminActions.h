#pragma once
#include <string>
#include "models.h"
#include "PeopleTable.h"

void promoteUser(Person& actor, PeopleTable& people);
void dismissAdmin(Person& actor, PeopleTable& people);
void addUser(Person& actor, PeopleTable& people);

// The checking part of "add a user", with no typing, so it can be tested alone=

bool createUser(PeopleTable& people, const Person& actor,
    const std::string& username, const std::string& password, std::string& error);