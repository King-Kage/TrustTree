
//adminActions.cpp:



#include "adminActions.h"
#include <iostream>
#include "permissions.h"
#include "tree.h"
#include "Input.h"
#include "parsing.h"
#include "textManip.h"
#include "historyLog.h"

// Asks for a number from 1 to max. Returns false if the person typed 'cancel'
static bool askPick(const std::string& prompt, int max, int& pick) {
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::OK && parseAmount(text, pick) && pick <= max) return true;
        std::cout << "  Type a number from 1 to " << max << ".\n";
    }
}


//================ P R O M O T E ===================

//handilng edge cases for promote
void promoteUser(Person& actor, PeopleTable& people) {
    if (!isAdminOrDev(actor)) {
        std::cout << "Permission denied: only Admins and the Developer can promote people...\n";
        markDenied("only Admins and the Developer can promote people");
        return;
    }

    // Pass 1: print every plain User, numbered, and count themn
    std::cout << "\nUsers who can be promoted (type 'cancel' to go back): \n";
    int count = 0;
    people.forEach([&](Person& p) {
        if (p.role == Role::USER) {
            count++;
            std::cout << "  " << count << ". " << p.username << "\n";
        }
        });
    if (count == 0) {
        std::cout << "  there are no Users to promote\n";
        return;
    }

    int pick = 0;
    if (!askPick("Number to promote: ", count, pick)) { std::cout << "Cancelled.\n"; return; }

    //Pass 2: walk the same way again and stop on the number the person picked
    Person* chosen = nullptr;
    int seen = 0;
    people.forEach([&](Person& p) {
        if (p.role == Role::USER) {
            seen++;
            if (seen == pick) chosen = &p; //chosen is selected
        }
        });

    if (!askYesNo("Promote '" + chosen->username + "' to Admin, appointed by you? (y/n): ")) {  //appoinment confirmation
        std::cout << "Cancelled. Nobody was promoted.\n";
        return;
    }

    std::string error;
    if (!appoint(actor, *chosen, error)) {  //issue came 
        std::cout << "Could not promote: " << error << ".\n";
        markDenied(error);
        return;
    }
    std::cout << chosen->username << " is now an Admin, appointed by " << actor.username << ".\n";
}

//======================= E N D - P R O M O T E ===================






//================ D I S M I S S ===========================

//handilng edge cases for dissmiss
void dismissAdmin(Person& actor, PeopleTable& people) {
    if (!isAdminOrDev(actor)) {
        std::cout << "Permission denied: only Admins and the Developer can dismiss people\n";
        markDenied("only Admins and the Developer can dismiss people");
        return;
    }

    // The list contains ONLY Admins in the actors treebranch, so a wrong person cant be picked
    std::cout << "\nAdmins you can dismiss ('cancel' to go back):\n";
    int count = 0;
    people.forEach([&](Person& p) {
        if (p.role == Role::ADMIN && isInBranch(&actor, &p)) {
            count++;
            std::cout << "  " << count << ". " << p.username
                << "   (appointed by " << p.parent->username
                << ", appointed " << p.childCount << " Admin(s))\n";
        }
        });
    if (count == 0) {
        std::cout << "  No user has been promoted ADMIN by you yet: appointment tree is empty\n";
        return;
    }

    int pick = 0;
    if (!askPick("Number to dismiss: ", count, pick)) { std::cout << "Cancelled.\n"; return; }

    Person* chosen = nullptr;
    int seen = 0;
    people.forEach([&](Person& p) {
        if (p.role == Role::ADMIN && isInBranch(&actor, &p)) {
            seen++;
            if (seen == pick) chosen = &p;
        }
        });

    std::string question = "Dismiss '" + chosen->username + "'?";
    if (chosen->childCount > 0) {
        question += " Their " + std::to_string(chosen->childCount) + " appointees will move under you.";
    }
    if (!askYesNo(question + " (y/n): ")) {
        std::cout << "Cancelled. Nobody was dismissed.\n";
        return;
    }

    std::string name = chosen->username;
    int moved = chosen->childCount;                        
    std::string error;
    if (!dismiss(actor, *chosen, error)) {
        std::cout << "Could not dismiss: " << error << ".\n";
        markDenied(error);
        return;
    }
    std::cout << name << " is now a User.";
    if (moved > 0) std::cout << " " << moved << " appointees now under: " << actor.username << ".";
    std::cout << "\n";
}
//================ E N D - D I S M I S S ===================






//============================ C R E A T E  &  A D D ============================
//============================         U S E R      =============================
static const int MAX_NAME_LENGTH = 20;

bool createUser(PeopleTable& people, const Person& actor, const std::string& username, const std::string& password, std::string& error) {
    std::string name = tolowerNtrim(username);
    std::string pass = trim(password);

    if (name.empty()) { error = "the username cannot be empty"; return false; }
    if ((int)name.length() > MAX_NAME_LENGTH) {
        error = "the username must be less than" + std::to_string(MAX_NAME_LENGTH+1) + " characters";
        return false;
    }

    for (size_t i = 0; i < name.length(); i++) {           // letters, digits and _ only
        char c = name[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) {
            error = "the username may contain only letters, digits and underscores";
            return false;
        }
    }
    if (pass.empty()) { error = "the password cannot be empty"; return false; }
    if ((int)pass.length() > MAX_NAME_LENGTH) {
        error = "the username must be less than" + std::to_string(MAX_NAME_LENGTH + 1) + " characters";
        return false;
    }
    if (people.find(name) != nullptr) {
        error = "the username '" + name + "' is already taken";
        return false;
    }

    Person p;
    p.username = name;
    p.password = pass;
    p.role = Role::USER;
    p.appointedBy = actor.username;                        // who added them
    people.insert(p);
    return true;
}

void addUser(Person& actor, PeopleTable& people) {
    if (!isAdminOrDev(actor)) {
        std::cout << "Permission denied: only Admins and the Developer can add users...\n";
        markDenied("only Admins and the Developer can add users...");

        return;
    }

    std::cout << "\nAdd a new user  (type 'cancel' to stop)\n";
    std::string username, password;
    if (askLine("New username: ", username) == Reply::CANCEL) { std::cout << "Cancelled.\n"; return; }
    if (askLine("Password: ", password) == Reply::CANCEL) { std::cout << "Cancelled\n"; return; }

    std::string error;
    if (!createUser(people, actor, username, password, error)) {
        std::cout << "Could not add the user: " << error << "\n";
        markDenied(error);
        return;
    }
    std::cout << "Added user '" << tolowerNtrim(username) << "' (User)...\n";
}