#include "expenseActions.h"
#include <iostream>
#include <string>
#include "permissions.h"
#include "input.h"
#include "parsing.h"
#include "textManip.h"
#include "display.h"

//RULE:
//  Every question: re-asks on bad input, and the person can type 'cancel' to stop.
//  A helper returns false ONLY when the person cancelled (or the input ended).

static const int MAX_DESCRIPTION = 30;      //limit on description

static const char* CATEGORIES[] = {
    "Grocery", "Bills", "Medical", "Education", "Maintenance",
    "Car", "Gift", "Luxury", "Zakat", "Miscellaneous"
};
static const int CATEGORY_COUNT = sizeof(CATEGORIES) / sizeof(CATEGORIES[0]);

enum class Reply { OK, BLANK, CANCEL };   //IN SOME FIELDS WE CAN KEEP THEM BLANK N IN SOME WE cannot so this helps to authenticate where we can n cannot

static Reply askLine(const std::string& prompt, std::string& out) {
    if (!readLine(prompt, out)) return Reply::CANCEL;              //input ended:erroe occured
    out = trim(out);
    if (out.empty()) return Reply::BLANK;
    if (tolowerNtrim(out) == "cancel") return Reply::CANCEL;
    return Reply::OK;
}






// allowBlank= true mean in EDITING: pressing Enter means "keep the old value".

static bool askDate(const std::string& prompt, Date& value, bool allowBlank) {  //allowblank false mean I MUST enter new val which is for adding expense.
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  This cannot be empty.\n";
            continue;
        }
        if (parseDate(text, value)) return true;
        std::cout << "  Not a valid date. Use day/month/year, for example 25/12/2026.\n";
    }
}

static bool askAmount(const std::string& prompt, int& value, bool allowBlank) {
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  This cannot be empty.\n";
            continue;
        }
        if (parseAmount(text, value)) return true;
        std::cout << "  The amount must be a whole number from 1 to 100000000.\n";
    }
}

static bool askDescription(const std::string& prompt, std::string& value, bool allowBlank) {
    while (true) {
        std::string text;
        Reply r = askLine(prompt, text);
        if (r == Reply::CANCEL) return false;
        if (r == Reply::BLANK) {
            if (allowBlank) return true;
            std::cout << "  The description cannot be empty.\n";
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
    std::cout << "  " << (CATEGORY_COUNT + 1) << ". Other (type your own)\n";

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
            while (true) {                                       // "Other": ask for the name
                std::string own;
                Reply r2 = askLine("Category name: ", own);
                if (r2 == Reply::CANCEL) return false;
                if (r2 == Reply::OK) {
                    value = toSentenceCase(own);                 // "GIFTS" -> "Gifts"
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
        Reply r = askLine("Owner username (Enter = yourself): ", text);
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
        std::cout << "  An id is a whole number, like 12.\n";
    }
}

static bool askYesNo(const std::string& prompt) {
    std::string text;
    if (askLine(prompt, text) != Reply::OK) return false;         // blank / cancel = no
    text = tolowerNtrim(text);
    return text == "y" || text == "yes";
}


// ============================================================================
//  OTHER SMALL HELPERS
// ============================================================================

// New id = (largest id in use) + 1.  NOT "count + 1": after a delete, count + 1
// could repeat an id that is still in use.
static int nextId(const ExpenseArray& expenses) {
    int maxId = 0;
    for (int i = 0; i < expenses.count(); i++) {
        if (expenses.getExpense(i).id > maxId) maxId = expenses.getExpense(i).id;
    }
    return maxId + 1;
}

// Prints a table of the expenses whose owner == ownerFilter ("" = everybody's),
// then a count and a total. Returns how many were printed.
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
    if (count > 0) std::cout << "  " << count << " expense(s), total " << total << " PKR\n";
    return count;
}

// Which expenses does this person get to pick from? Admin/Dev: all ("").  User: their own.
static std::string visibleTo(const Person& actor) {
    return isAdminOrDev(actor) ? "" : actor.username;
}


// ============================================================================
//  THE SIX ACTIONS
// ============================================================================

void viewMyExpenses(const Person& actor, const ExpenseArray& expenses) {
    if (showExpenses(expenses, actor.username) == 0) {
        std::cout << "\nYou have no expenses yet.\n";
    }
}

void viewAllExpenses(const Person& actor, const ExpenseArray& expenses) {
    if (!isAdminOrDev(actor)) {                            // defensive: the rule is enforced here too, not only by the menu
        std::cout << "Permission denied: only Admins and the Developer can view everyone's expenses.\n";
        return;
    }
    if (showExpenses(expenses, "") == 0) std::cout << "\nThere are no expenses yet.\n";
}

void viewUserExpenses(const Person& actor, const ExpenseArray& expenses, const PeopleTable& people) {
    if (!isAdminOrDev(actor)) {
        std::cout << "Permission denied: only Admins and the Developer can view another person's expenses.\n";
        return;
    }
    std::string text;
    if (askLine("Whose expenses? (username): ", text) != Reply::OK) {
        std::cout << "Cancelled.\n";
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
    std::cout << "\nAdd an expense  (type 'cancel' at any question to stop)\n";

    Expense e;
    e.owner = actor.username;                              // a User always adds for themselves

    // Questions are asked in this order; && stops at the first cancel.
    bool ok = (!isAdminOrDev(actor) || askOwner(actor, people, e.owner))
        && askDate("Date (day/month/year): ", e.date, false)
        && askCategory("Category number: ", e.category, false)
        && askDescription("Description: ", e.description, false)
        && askAmount("Amount in PKR: ", e.amount, false);
    if (!ok) {
        std::cout << "Cancelled. Nothing was added.\n";
        return;
    }

    if (!canAccess(actor, e)) {                            // the rule always has the last word
        std::cout << "Permission denied: you can only add expenses for yourself.\n";
        return;
    }

    e.id = nextId(expenses);
    expenses.addExpenseAtEnd(e);
    std::cout << "Added expense #" << e.id << " for " << e.owner << ": "
        << e.description << ", " << e.amount << " PKR.\n";
}

void editExpense(const Person& actor, ExpenseArray& expenses) {
    std::string filter = visibleTo(actor);
    if (showExpenses(expenses, filter) == 0) {
        std::cout << (filter.empty() ? "\nThere are no expenses to edit.\n" : "\nYou have no expenses to edit.\n");
        return;
    }

    int id = 0;
    if (!askId("\nId of the expense to edit: ", id)) { std::cout << "Cancelled.\n"; return; }

    int index = expenses.findIndexById(id);
    if (index == -1) {
        std::cout << "No expense with id " << id << ".\n";
        return;
    }

    Expense& current = expenses.getExpense(index);
    if (!canAccess(actor, current)) {
        std::cout << "Permission denied: you can only edit your own expenses.\n";
        return;
    }

    // Work on a COPY. If the person cancels halfway, the real expense is untouched.
    Expense updated = current;
    std::cout << "Press Enter to keep the current value ('cancel' stops).\n";
    bool ok = askDate("Date [" + current.date.GetDate() + "]: ", updated.date, true)
        && askCategory("Category number [" + current.category + "]: ", updated.category, true)
        && askDescription("Description [" + current.description + "]: ", updated.description, true)
        && askAmount("Amount [" + std::to_string(current.amount) + "]: ", updated.amount, true);
    if (!ok) {
        std::cout << "Cancelled. Expense #" << id << " was not changed.\n";
        return;
    }

    current = updated;                                     // only now does the real expense change
    std::cout << "Expense #" << id << " updated:";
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
    if (!askId("\nId of the expense to delete: ", id)) { std::cout << "Cancelled.\n"; return; }

    int index = expenses.findIndexById(id);
    if (index == -1) {
        std::cout << "No expense with id " << id << ".\n";
        return;
    }

    const Expense& target = expenses.getExpense(index);
    if (!canAccess(actor, target)) {
        std::cout << "Permission denied: you can only delete your own expenses.\n";
        return;
    }

    if (!askYesNo("Delete #" + std::to_string(id) + " (" + target.description + ", "
        + std::to_string(target.amount) + " PKR)? (y/n): ")) {
        std::cout << "Cancelled. Nothing was deleted.\n";
        return;
    }

    // Stop 11 (undo stack): push a copy of 'target' onto the stack HERE, before removing it.
    expenses.removeAt(index);
    std::cout << "Deleted expense #" << id << ".\n";
}