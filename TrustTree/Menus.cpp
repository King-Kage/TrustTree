#include "menus.h"
#include <iostream>
#include <string>
#include "input.h"
#include "auth.h"

// One loop that serves ALL 3 menus. Only the list of options diff
// RULE: the LAST option is always "Logout".
static void runMenu(const std::string& title, const std::string options[], int n) {  //n is maxchoice
    while (true) {
        std::cout << "\n======= " << title << " =====\n";
        for (int i = 0; i < n; i++) {
            std::cout << "  " << (i + 1) << ". " << options[i] << "\n";
        }

        int choice = readMenuChoice(n);
        if (choice == -1) return;          // input ended
        if (choice == 0) continue;         // bad input, message already shown, show menu again
        if (choice == n) return;           //Logout

        std::cout << "'" << options[choice - 1] << "' is not built yet\n";   // replaced stop by stop
    }
}

void runSession(Person& who) {
    std::cout << "\nWelcome, " << who.username << " (" << roleName(who.role) << ")\n";

    // The menu is chosen by the role the person has RIGHT NOW,
    // so some1 dismissed later will see the User menu on their next login
    if (who.role == Role::USER) {
        const std::string options[] = {
            "View my expenses", "Add an expense", "Edit one of my expenses",
            "Delete one of my expenses", "Logout"
        };
        runMenu("USER MENU", options, sizeof(options) / sizeof(options[0]));
    }
    else if (who.role == Role::ADMIN) {
        const std::string options[] = {
            "View my expenses", "View all expenses", "View one user's expenses",
            "Add an expense", "Edit an expense", "Delete an expense",
            "Promote a user to Admin", "Dismiss an Admin", "Add a new user",
            "View history", "Logout"
        };
        runMenu("ADMIN MENU", options, sizeof(options) / sizeof(options[0]));
    }
    else {   // Role::DEV
        const std::string options[] = {
            "View my expenses", "View all expenses", "View one user's expenses",
            "Add an expense", "Edit an expense", "Delete an expense",
            "Promote a user to Admin", "Dismiss an Admin", "Add a new user",
            "View history", "Run tests", "Logout"
        };
        runMenu("DEVELOPER MENU", options, sizeof(options) / sizeof(options[0]));
    }
}

void runStartScreen(PeopleTable& people) {   //main menu
    while (true) {
        std::cout << "\n===== TRUSTTREE =====\n  1. Login\n  2. Exit\n";
        int choice = readMenuChoice(2);

        if (choice == -1 || choice == 2) {
            std::cout << "Goodbye.\n";
            return;
        }
        if (choice == 1) {
            Person* who = login(people);       // nullptr = failed 3 times
            if (who != nullptr) runSession(*who);
        }
        // choice == 0 (bad input): loop and show the start screen again
    }
}