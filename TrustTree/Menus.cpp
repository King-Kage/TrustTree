//Menus.cpp:



#include "menus.h"
#include <iostream>
#include <string>
#include "input.h"
#include "auth.h"
#include "historyLog.h"
#include "expenseActions.h"
#include "adminActions.h"

// Prints numbered menu & ask until the person types valid number
// rtturns that number (1..n).  RULE: LAST option is always "Logout"
// If the input ends (Ctrl+Z / Ctrl+D) it returns n: they chose Logout
static int chooseOption(const std::string& title, const std::string options[], int n) {
    while (true) {
        std::cout << "\n===== " << title << " =====\n";
        for (int i = 0; i < n; i++) {
            std::cout << "  " << (i + 1) << ". " << options[i] << "\n";
        }

        int choice = readMenuChoice(n);
        if (choice == -1) return n;        // input ended
        if (choice == 0) continue;         // bad input, message already shown, show menu again
        return choice;
    }
}

// Admin and Developer share menu lines 
void doExpenseChoice(int choice, Person& who, PeopleTable& people, ExpenseArray& expenses) {
    switch (choice) {
        case 1: viewMyExpenses(who, expenses);                break;
        case 2: viewAllExpenses(who, expenses);               break;
        case 3: viewUserExpenses(who, expenses, people);      break;
        case 4: addExpense(who, expenses, people);            break;
        case 5: editExpense(who, expenses);                   break;
        case 6: deleteExpense(who, expenses);                 break;
        case 7: undoLastDelete(who, expenses);                break;
        case 8: promoteUser(who, people);                     break;
        case 9: dismissAdmin(who, people);                    break;
        case 10: addUser(who, people);                         break;
        case 11: showHistory(who);                            break;
    }
}
 
void runSession(Person& who, PeopleTable& people, ExpenseArray& expenses) {
    std::cout << "\nWelcome, " << roleName(who.role)  << who.username << std::endl;

    // The menu is chosen by the role the person has RIGHT NOW,
    // so someone dismissed later sees the User menu on their next login.
    if (who.role == Role::USER) {
        const std::string options[] = {
            "View MY Expenses", "Add Expense", "Edit MY Expenses",
            "Delete MY Expenses", "Undo Last Delete", "Logout"
        };
        int n = sizeof(options) / sizeof(options[0]);    

        while (true) {
            int choice = chooseOption("USER MENU", options, n);
            if (choice == n) return; // do Logout

            beginAttempt(who, options[choice - 1]);
            switch (choice) {
                case 1: viewMyExpenses(who, expenses);            break;
                case 2: addExpense(who, expenses, people);        break;
                case 3: editExpense(who, expenses);               break;
                case 4: deleteExpense(who, expenses);             break;
                case 5: undoLastDelete(who, expenses);            break;
            }
            endAttempt();

        }
    }
    else if (who.role == Role::ADMIN) {
        const std::string options[] = {
            "View MY Expenses", "View all expenses", "View user's expenses",
            "Add an expense", "Edit an expense", "Delete an expense", "Undo Last Delete",
            "Appoint Admin", "Dismiss Admin", "Add NEW User",
            "View history", "Logout"
        };
        int n = sizeof(options) / sizeof(options[0]);

        while (true) {
            int choice = chooseOption("ADMIN MENU", options, n);
            if (choice == n) return;

            beginAttempt(who, options[choice - 1]);
            if (choice <= 11) doExpenseChoice(choice, who, people, expenses);
            else std::cout << "'" << options[choice - 1] << "' is not built yet.\n";   
            endAttempt();

        }
    }
    else {   // Role::DEV
        const std::string options[] = {
            "View MY Expenses", "View all expenses", "View user's expenses",
            "Add an expense", "Edit an expense", "Delete an expense","Undo Last Delete",
            "Appoint Admin", "Dismiss Admin", "Add NEW User",
            "View history", "Logout"
        };
        int n = sizeof(options) / sizeof(options[0]);

        while (true) {
            int choice = chooseOption("DEVELOPER MENU", options, n);
            if (choice == n) return;

            beginAttempt(who, options[choice - 1]);
            if (choice <= 11) doExpenseChoice(choice, who, people, expenses);
            else std::cout << "'" << options[choice - 1] << "' is not built yet\n";
            endAttempt();

        }
    }
}

void runStartScreen(PeopleTable& people, ExpenseArray& expenses) {
    while (true) {
        std::cout << "\n===== TRUSTTREE ========\n  1. Login\n  2. Exit\n";
        int choice = readMenuChoice(2);

        if (choice == -1 || choice == 2) {
            std::cout << "Goodbye.\n";
            return;
        }
        if (choice == 1) {
            Person* who = login(people);       // nullptr = failed 3 times
            if (who != nullptr) {
                runSession(*who, people, expenses);
                clearUndoStack();
            }
        }
    }
}