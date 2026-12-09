//ExpenseActions.cpp



#include "expenseActions.h"
#include <iostream>
#include <string>
#include "permissions.h"
#include "input.h"
#include "parsing.h"
#include "textManip.h"
#include "display.h"
#include "historyLog.h"
#include "ExpenseStack.h"

//RULE:
//  Every question: re-asks on bad input, and the person can type 'cancel' to stop
//   returns false ONLY when the person cancelled (or the input ended)



// deleted expenses waiting to be undone. emptied at logout
static ExpenseStack deletedStack;
static const int MAX_DESCRIPTION = 30;      //limit on description

static const char* CATEGORIES[] = {
    "Grocery", "Bills", "Medical", "Education", "Maintenance",
    "Car", "Gift", "Luxury", "Zakat", "Miscellaneous"
};
static const int CATEGORY_COUNT = sizeof(CATEGORIES) / sizeof(CATEGORIES[0]);






// allowBlank= true, mean in EDITING: pressing Enter means "keep the old value"

static bool askDate(const std::string& prompt, Date& value, bool allowBlank) {  //allowblank false mean I MUST enter new val which is for adding expense.
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  This field cannot be empty.\n";
            continue;
        }
        if (parseDate(text, value)) return true;
        std::cout << "  INVALID date... Use day/month/year...\n";
    }
}

static bool askAmount(const std::string& prompt, int& value, bool allowBlank) {
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  This cannot be empty\n";
            continue;
        }
        if (parseAmount(text, value)) return true;
        std::cout << "  The amount must be a whole number from 1 to 100000000\n";
    }
}

static bool askDescription(const std::string& prompt, std::string& value, bool allowBlank) {
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  The description cannot be empty\n";
            continue;
        }
        if ((int)text.length() > MAX_DESCRIPTION) {
            std::cout << "  Please keep it to " << MAX_DESCRIPTION << " characters or fewer.\n";
            continue;
        }
        value = text;
        return true;
    }
}

// The category chooser: pick a number, or the last number to type your own.
static bool askCategory(const std::string& prompt, std::string& value, bool allowBlank) {
    std::cout << "Categories:\n";
    for (int i = 0; i < CATEGORY_COUNT; i++) {
        std::cout << "  " << (i + 1) << ". " << CATEGORIES[i] << "\n";
    }
    std::cout << "  " << (CATEGORY_COUNT + 1) << ". Add Category\n";

    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  This cannot be empty.\n";
            continue;
        }

        int choice = 0;
        if (parseAmount(text, choice) && choice <= CATEGORY_COUNT + 1) {
            if (choice <= CATEGORY_COUNT) {
                value = CATEGORIES[choice - 1];
                return true;
            }
            while (true) {                                       //"ADD Category": ask for the name
                std::string own;
                Reply r2 = askLine("Category name: ", own);
                if (r2 == Reply::CANCEL) return false;
                if (r2 == Reply::OK) {
                    value = toSentenceCase(own);                 //"GIFTS" ==> "Gifts"
                    return true;
                }
                std::cout << "  The category cannot be empty.\n";
            }
        }
        std::cout << "  Type a number from 1 to " << (CATEGORY_COUNT + 1) << ".\n";
    }
}

//RULE:
// Admin/Dev add for someone else, Blank = themselves. The user must exist.
static bool askOwner(const Person& actor, const PeopleTable& people, std::string& owner) {
    while (true) {
        std::string text;
        Reply r = askLine("Owner username (press Enter for adding for ownself): ", text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) { owner = actor.username; return true; }

        std::string name = tolowerNtrim(text);
        if (people.find(name) != nullptr) { owner = name; return true; }
        std::cout << "  No user named '" << name << "'.\n";
    }
}

static bool askId(const std::string& prompt, int& id) {
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::OK && parseAmount(text, id)) return true;
        std::cout << "  An id is a whole number!\n";
    }
}


















// New id = (largest id in use) + 1
// 
static int nextId(const ExpenseArray& expenses) {                                    
    int maxId = 0;
    for (int i = 0; i < expenses.count(); i++) {
        if (expenses.getExpense(i).id > maxId) maxId = expenses.getExpense(i).id;
    }
    return maxId + 1;
}

// Prints a table of the expenses whose owner == ownerFilter (passing empty string"" for admin/dev which shows everybodys),
// then a count and a total... Returns how many were printed
static int showExpenses(const ExpenseArray& expenses, const std::string& ownerFilter) {
    int count = 0;
    long long total = 0;                                   // long long: many big amounts can overflow int
    for (int i = 0; i < expenses.count(); i++) {
        const Expense& e = expenses.getExpense(i);
        if (!ownerFilter.empty() && e.owner != ownerFilter) continue;
        if (count == 0) printExpenseHeader();              // header only if there is something to show
        printExpenseRow(e);
        count++;
        total += e.amount;
    }
    if (count > 0) std::cout << "  " << count << " expenses, total " << total << "\n";
    return count;
}

//Which expenses does this person get to pick from? Admin/Dev: all ("").  User: their own.
static std::string visibleTo(const Person& actor) {
    return isAdminOrDev(actor) ? "" : actor.username;
}




















//implemented options:===========================================================


void viewMyExpenses(const Person& actor, const ExpenseArray& expenses) {
    if (showExpenses(expenses, actor.username) == 0) {
        std::cout << "\nYou have no expenses yet.\n";
    }
}

void viewAllExpenses(const Person& actor, const ExpenseArray& expenses) {
    if (!isAdminOrDev(actor)) {                            // defensive: the rule is enforced here too, not only by the menu
        std::cout << "Permission denied: only Admins and the Developer can view everyones expenses\n";
        markDenied("only Admins and the Developer can view everyones expenses");
        return;
    }
    if (showExpenses(expenses, "") == 0) std::cout << "\nThere are no expenses yet.\n";
}

void viewUserExpenses(const Person& actor, const ExpenseArray& expenses, const PeopleTable& people) {  //admin/dev onlyyy
    if (!isAdminOrDev(actor)) {
        std::cout << "Permission denied: only Admins and the Developer can view another persons expense\n";
        markDenied("only Admins and the Developer can view another persons expenses");
        return;
    }
    std::string text;
    if (askLine("Whose expenses? (username): ", text) != Reply::OK) {
        std::cout << "Cancelled....\n";
        return;
    }
    std::string name = tolowerNtrim(text);
    if (people.find(name) == nullptr) {
        std::cout << "No user named '" << name << "'.\n";
        return;
    }
    if (showExpenses(expenses, name) == 0) std::cout << "\n" << name << " has no expenses.\n";
}

void addExpense(const Person& actor, ExpenseArray& expenses, const PeopleTable& people) { 
    std::cout << "\nAdd an expense  (type 'cancel' anytime to stop)\n";

    Expense e;
    e.owner = actor.username;                              //a User always adds for themselves

    // Questions are asked in this order; && stop at the 1st cancel
    bool ok = (!isAdminOrDev(actor) || askOwner(actor, people, e.owner)) 
        && askDate("Date (day/month/year): ", e.date, false)    //only editing can have same prev dataa, in adding we cant leave empty so alloeblank=false
        && askCategory("Category number: ", e.category, false)
        && askDescription("Description: ", e.description, false)
        && askAmount("Amount: ", e.amount, false);
    if (!ok) {
        std::cout << "Cancelled. Nothing was added.\n";
        return;
    }

    if (!canAccess(actor, e)) {                          
        std::cout << "Permission denied: you can only add expenses for yourself\n";
        return;
    }

    e.id = nextId(expenses);
    expenses.addExpenseAtEnd(e);  //WHERE it ACTUALLY saves the things
    std::cout << "Added expense:" << e.id << " for " << e.owner << ": "
        << e.description << ", " << e.amount << "\n";
}

//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
//                                      W A R N I N G !!!
//I MUST improve this in the bigger project as its searching by id For EDIT n DELETE, which is not what a user would remember so not practical
void editExpense(const Person& actor, ExpenseArray& expenses) {
    std::string filter = visibleTo(actor);
    if (showExpenses(expenses, filter) == 0) { //expensecount if 0 means there are no expenses 
        if (filter.empty())        std::cout << "\nThere are no expenses to edit\n";
        else std::cout << "\nYou have no expenses to edit\n";

        return;
    }

    int id = 0;
    if (!askId("\nId of the expense to edit: ", id)) { std::cout << "Cancelled...\n"; return; }

    int index = expenses.findIndexById(id);
    if (index == -1) {
        std::cout << "No expense with id " << id << ".\n";
        return;
    }

    Expense& current = expenses.getExpense(index);
    if (!canAccess(actor, current)) {
        std::cout << "Permission denied: you can only edit your own expenses\n";
        markDenied("tried to edit expense ID:" + std::to_string(id) + ", which is not theirs");
        return;
    }

    //Work on a COPY. If the person cancels halfway, the real expense is untouched
    Expense updated = current;
    std::cout << "Press Enter to keep the current value (tyoe 'cancel' to stop)\n";
    bool ok = askDate("Date [" + current.date.GetDate() + "]: ", updated.date, true)
        && askCategory("Category number [" + current.category + "]: ", updated.category, true)
        && askDescription("Description [" + current.description + "]: ", updated.description, true)
        && askAmount("Amount [" + std::to_string(current.amount) + "]: ", updated.amount, true);
    if (!ok) {
        std::cout << "Cancelled. Expense #" << id << " was not changed.\n";
        return;
    }

    current = updated;                                     // hwere the real expense change
    std::cout << "Expense id: " << id << " updated:";
    printExpenseHeader();
    printExpenseRow(current);
}





void deleteExpense(const Person& actor, ExpenseArray& expenses) {
    std::string filter = visibleTo(actor);
    if (showExpenses(expenses, filter) == 0) {
        std::cout << (filter.empty() ? "\nThere are no expenses to delete.\n" : "\nYou have no expenses to delete.\n");
        return;
    }

    int id = 0;
    if (!askId("\nId of the expense to delete: ", id)) { std::cout << "Cancelled....\n"; return; }

    int index = expenses.findIndexById(id);
    if (index == -1) {
        std::cout << "No expense with id " << id << ".\n";
        return;
    }

    const Expense& target = expenses.getExpense(index);
    if (!canAccess(actor, target)) {
        std::cout << "Permission denied: you can only delete your own expenses\n";
        markDenied("tried to edit expense ID:" + std::to_string(id) + ", which is not theirs");
        return;
    }

    if (!askYesNo("Delete ID" + std::to_string(id) + " (" + target.description + ", "
        + std::to_string(target.amount) + "? (y/n): ")) {
          std::cout << "Cancelled. Nothing was deleted.\n";
        return;
    }

    deletedStack.push(target);
    expenses.removeAt(index);
    std::cout << "Deleted expense #" << id << ".\n";
}


//                  E N D    W A R N I N G

//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
//! 
//! 




void undoLastDelete(const Person& actor, ExpenseArray& expenses) {
    const Expense* top = deletedStack.peek();
    if (top == nullptr) {
        std::cout << "\nNothing to undo....\n";
        return;
    }
    if (!canAccess(actor, *top)) {                         // the rule always has the last word
        std::cout << "Permission denied: you can only restore your own expenses\n";
        markDenied("tried to restore an expense that is not theirs");
        return;
    }

    Expense restored;
    deletedStack.pop(restored);                          
    int originalId = restored.id;
    if (expenses.findIndexById(restored.id) != -1) {       // if id was handed to a newer expense after the delete
        restored.id = nextId(expenses);     //assign new id
    }
    expenses.addExpenseAtEnd(restored);

    std::cout << "Restored expense ID:" << originalId;
    if (restored.id != originalId) std::cout << " (as #" << restored.id << ", because #" << originalId << " is now used by another expense)";
    std::cout << ":";
    printExpenseHeader();
    printExpenseRow(restored);
}

void clearUndoStack() {
    deletedStack.clear();
}