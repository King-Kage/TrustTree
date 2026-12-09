//Permissions.cpp:


#include "permissions.h"

bool isAdminOrDev(const Person& p) {
    return p.role == Role::ADMIN || p.role == Role::DEV;
}

bool canAccess(const Person& actor, const Expense& e) {
    if (isAdminOrDev(actor)) return true;
    return e.owner == actor.username;   //if the username n the owner mentioned in file match only then can user access
}