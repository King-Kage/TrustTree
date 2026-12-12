#include "service.h"
#include "permissions.h"
#include "parsing.h"
#include "textManip.h"

static const int MAX_DESCRIPTION = 30;
static const int MAX_CATEGORY = 20;

// ---------- small private helpers ----------
static int nextId(const ExpenseArray& expenses) {
    int maxId = 0;
    for (int i = 0; i < expenses.count(); i++)
        if (expenses.getExpense(i).id > maxId) maxId = expenses.getExpense(i).id;
    return maxId + 1;
}

static bool checkDescription(const std::string& text, std::string& out, std::string& error) {
    std::string d = trim(text);
    if (d.empty()) { error = "the description cannot be empty"; return false; }
    if ((int)d.length() > MAX_DESCRIPTION) {
        error = "the description must be " + std::to_string(MAX_DESCRIPTION) + " characters or fewer";
        return false;
    }
    out = d;
    return true;
}

static bool checkCategory(const CategoryList& categories, const std::string& text,
    std::string& out, std::string& error) {
    std::string c = trim(text);
    if (c.empty()) { error = "please choose a category"; return false; }
    if (!categories.has(c)) {
        error = "'" + c + "' is not an existing category, ask an Admin to add it";
        return false;
    }
    out = toSentenceCase(c);
    return true;
}

// ---------- LOGIN ----------
Person* authenticate(PeopleTable& people, const std::string& username, const std::string& password) {
    Person* who = people.find(tolowerNtrim(username));
    if (who != nullptr && who->password == trim(password)) return who;
    return nullptr;
}

// ---------- ADD ----------
bool addExpenseService(const Person& actor, ExpenseArray& expenses, const PeopleTable& people,
    const CategoryList& categories,
    const std::string& ownerText, const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    Expense& created, std::string& error) {

    std::string owner = tolowerNtrim(ownerText);
    if (owner.empty()) owner = actor.username;
    if (people.find(owner) == nullptr) { error = "no user named '" + owner + "'"; return false; }

    Expense e;
    e.owner = owner;
    if (!canAccess(actor, e)) { error = "you can only add expenses for yourself"; return false; }
    if (!parseDate(dateText, e.date)) { error = "invalid date, use day/month/year"; return false; }
    if (!checkCategory(categories, categoryText, e.category, error)) return false;
    if (!checkDescription(descriptionText, e.description, error)) return false;
    if (!parseAmount(amountText, e.amount)) {
        error = "the amount must be a whole number from 1 to 100000000";
        return false;
    }

    e.id = nextId(expenses);
    expenses.addExpenseAtEnd(e);
    created = e;
    return true;
}

// ---------- EDIT (blank text = keep the old value) ----------
bool editExpenseService(const Person& actor,  ExpenseArray& expenses, const CategoryList& categories, int id,
    const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    Expense& updated, std::string& error) {

    int index = expenses.findIndexById(id);
    if (index == -1) { error = "no expense with id " + std::to_string(id); return false; }

    Expense& current = expenses.getExpense(index);
    if (!canAccess(actor, current)) { error = "you can only edit your own expenses"; return false; }

    Expense copy = current;                       // work on a copy, like your console version
    if (!trim(dateText).empty() && !parseDate(dateText, copy.date)) {
        error = "invalid date, use day/month/year"; return false;
    }
    if (!trim(categoryText).empty() && !checkCategory(categories, categoryText, copy.category, error)) return false;
    if (!trim(descriptionText).empty() && !checkDescription(descriptionText, copy.description, error)) return false;
    if (!trim(amountText).empty() && !parseAmount(amountText, copy.amount)) {
        error = "the amount must be a whole number from 1 to 100000000"; return false;
    }

    current = copy;                               // only now does the real expense change
    updated = current;
    return true;
}

// ---------- DELETE ----------
bool deleteExpenseService(const Person& actor, ExpenseArray& expenses, ExpenseStack& undo,
    int id, std::string& error) {

    int index = expenses.findIndexById(id);
    if (index == -1) { error = "no expense with id " + std::to_string(id); return false; }

    const Expense& target = expenses.getExpense(index);
    if (!canAccess(actor, target)) { error = "you can only delete your own expenses"; return false; }

    undo.push(target);                            // push a copy BEFORE removing
    expenses.removeAt(index);
    return true;
}

// ---------- UNDO ----------
bool undoService(const Person& actor, ExpenseArray& expenses, ExpenseStack& undo,
    Expense& restored, std::string& error) {

    const Expense* top = undo.peek();
    if (top == nullptr) { error = "nothing to undo"; return false; }
    if (!canAccess(actor, *top)) { error = "you can only restore your own expenses"; return false; }

    undo.pop(restored);
    if (expenses.findIndexById(restored.id) != -1) restored.id = nextId(expenses);
    expenses.addExpenseAtEnd(restored);
    return true;
}   




// ---------- ADD A CATEGORY (Admin / Dev only) ----------
bool addCategoryService(const Person& actor, CategoryList& categories,
    const std::string& name, std::string& error) {

    if (!isAdminOrDev(actor)) { error = "only Admins and the Developer can add categories"; return false; }

    std::string clean = trim(name);
    if (clean.empty()) { error = "the category name cannot be empty"; return false; }
    if ((int)clean.length() > MAX_CATEGORY) {
        error = "the category name must be " + std::to_string(MAX_CATEGORY) + " characters or fewer";
        return false;
    }
    for (size_t i = 0; i < clean.length(); i++) {
        char c = clean[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-';
        if (!ok) { error = "a category may contain only letters, digits, spaces and dashes"; return false; }
    }
    if (categories.has(clean)) { error = "that category already exists"; return false; }

    categories.add(clean);
    return true;
}