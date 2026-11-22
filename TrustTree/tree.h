
#pragma once
#include <string>
#include "models.h"
#include "PeopleTable.h"



// Connects every Admin to person who appointed them, and checks the 4 rules:
//   1. exactly one Developer
//   2. every Admins appointer exists and is an Admin or the Developer
//   3. no loops : 2 cant appoint each other
//   4. every Admin leads up to the Developer
// On success: returns true and 'root' points at the Developer.
// On failure: returns false and 'error' says what is wrong.

bool buildTree(PeopleTable& people, Person*& root, std::string& error);

// Prints the tree with indentation, starting from 'root'.
void printTree(const Person* root, int depth = 0);
