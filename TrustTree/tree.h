#pragma once
#include <string>
#include "models.h"
#include "PeopleTable.h"



// Connects every Admin to person who appointed them, and checks the 4 rules:
//   1. only 1 developer
//   2. every Admins appointer exists and is an Admin or Developer
//   3. no loops : 2 cant appoint each other
//   4. every Admin leads up to the Developer
// success: returns true and 'root' points at the Developer.
// failure: returns false and 'error' says what is wrong.

bool buildTree(PeopleTable& people, Person*& root, std::string& error);

// Prints the tree with indentation, starting from 'root'.
void printTree(const Person* root, int depth = 0);







//is 'target' somewhere BELOW 'boss'? (a person is NOT in their own branch)
bool isInBranch(const Person* boss, const Person* target);

//may 'actor' dismiss 'target'? 
bool canDismiss(const Person& actor, const Person& target, std::string& reason);

// Promote User: becomes an Admin, a new leaf under 'actor'.
bool appoint(Person& actor, Person& user, std::string& error);


//Dismiss an Admin: target becomes a User, target's appointees move under 'actor'.
bool dismiss(Person& actor, Person& target, std::string& error);