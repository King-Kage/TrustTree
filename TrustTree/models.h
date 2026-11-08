#pragma once
#include <string>

enum class Role { USER, ADMIN, DEV };

struct Expense {
    int id = 0;
    std::string date;          // like "03/02/2026"
    std::string category;
    std::string description;
    int amount = 0;            // PKR
    std::string owner;         // a username
};

struct Person {
    std::string username;
    std::string password;      // dummy demo password
    Role role = Role::USER;
    std::string appointedBy;   // text from the file, "-" for the Developer
    Person* parent = nullptr;  // tree link, stays nullptr for normal users
    Person* children[20];      // admins this person appointed
    int childCount = 0;
};