#include "service.h"
#include "permissions.h"
#include "parsing.h"
#include "textManip.h"
#include <sstream>

static const int MAX_DESCRIPTION = 30;
static const int MAX_CATEGORY = 20;
static const int MAX_LOCATION = 24;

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

static bool parseDoubleSafe(const std::string& text, double& out) {
    std::string s = trim(text);
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size()) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

// Parses serialized Mall Trip items formatted as: "Milk:450|Bread:180|Eggs:600"
// Returns true if valid (empty text = normal 1-line expense with 0 items).
static bool parseItemsText(const std::string& raw, std::vector<ExpenseItem>& out, int& sumOut, std::string& error) {
    out.clear();
    sumOut = 0;
    std::string clean = trim(raw);
    if (clean.empty()) return true;

    std::stringstream ss(clean);
    std::string chunk;
    while (std::getline(ss, chunk, '|')) {
        chunk = trim(chunk);
        if (chunk.empty()) continue;

        size_t colon = chunk.rfind(':');
        if (colon == std::string::npos) {
            error = "invalid shopping item '" + chunk + "' (expected name:price)";
            return false;
        }

        std::string itemName = trim(chunk.substr(0, colon));
        std::string priceStr = trim(chunk.substr(colon + 1));
        if (itemName.empty()) {
            error = "every shopping item needs a name";
            return false;
        }
        int price = 0;
        if (!parseAmount(priceStr, price)) {
            error = "invalid price for '" + itemName + "'";
            return false;
        }

        out.push_back({ itemName, price });
        sumOut += price;
    }

    if (out.size() > 60) {
        error = "a single shopping trip can hold up to 60 items";
        return false;
    }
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
    const CategoryList& categories, LocationGraph& graph,
    const std::string& ownerText, const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    const std::string& locationText, const std::string& itemsText,
    const std::string& latText, const std::string& lngText,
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

    // If this is a multi-item Mall Shopping Trip, auto-calculate total server-side!
    int itemsTotal = 0;
    if (!parseItemsText(itemsText, e.items, itemsTotal, error)) return false;
    if (!e.items.empty()) {
        e.amount = itemsTotal;
    } else if (!parseAmount(amountText, e.amount)) {
        error = "the amount must be a whole number from 1 to 100000000";
        return false;
    }

    std::string loc = trim(locationText);
    if (loc.empty()) loc = "Home";
    if ((int)loc.length() > MAX_LOCATION) {
        error = "location name must be " + std::to_string(MAX_LOCATION) + " characters or fewer";
        return false;
    }
    e.location = loc;
    // Register this location in the graph if it's brand new
    graph.addOrGetNode(loc);

    double lat = 0.0, lng = 0.0;
    if (parseDoubleSafe(latText, lat) && parseDoubleSafe(lngText, lng)) {
        e.lat = lat;
        e.lng = lng;
    }

    e.id = nextId(expenses);
    expenses.addExpenseAtEnd(e);
    created = e;
    return true;
}

// ---------- EDIT (blank text = keep the old value) ----------
bool editExpenseService(const Person& actor, ExpenseArray& expenses, const CategoryList& categories,
    LocationGraph& graph, int id,
    const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    const std::string& locationText, const std::string& itemsText,
    Expense& updated, std::string& error) {

    int index = expenses.findIndexById(id);
    if (index == -1) { error = "no expense with id " + std::to_string(id); return false; }

    Expense& current = expenses.getExpense(index);
    if (!canAccess(actor, current)) { error = "you can only edit your own expenses"; return false; }

    Expense copy = current; // work on a copy, only save when every check passes
    if (!trim(dateText).empty() && !parseDate(dateText, copy.date)) {
        error = "invalid date, use day/month/year"; return false;
    }
    if (!trim(categoryText).empty() && !checkCategory(categories, categoryText, copy.category, error)) return false;
    if (!trim(descriptionText).empty() && !checkDescription(descriptionText, copy.description, error)) return false;

    if (!trim(itemsText).empty()) {
        int itemsTotal = 0;
        if (!parseItemsText(itemsText, copy.items, itemsTotal, error)) return false;
        copy.amount = itemsTotal;
    } else if (!trim(amountText).empty() && !parseAmount(amountText, copy.amount)) {
        error = "the amount must be a whole number from 1 to 100000000"; return false;
    }

    if (!trim(locationText).empty()) {
        std::string loc = trim(locationText);
        if ((int)loc.length() > MAX_LOCATION) {
            error = "location name must be " + std::to_string(MAX_LOCATION) + " characters or fewer";
            return false;
        }
        copy.location = loc;
        graph.addOrGetNode(loc);
    }

    current = copy;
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

    undo.push(target);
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

// ---------- RENAME A CATEGORY (Admin / Dev only) ----------
bool renameCategoryService(const Person& actor, CategoryList& categories, ExpenseArray& expenses,
    const std::string& fromName, const std::string& toName, std::string& error) {

    if (!isAdminOrDev(actor)) { error = "only Admins and the Developer can rename categories"; return false; }

    std::string fromClean = toSentenceCase(trim(fromName));
    std::string toClean = trim(toName);
    if (fromClean.empty()) { error = "pick a category to rename"; return false; }
    if (toClean.empty()) { error = "new category name cannot be empty"; return false; }
    if ((int)toClean.length() > MAX_CATEGORY) {
        error = "the category name must be " + std::to_string(MAX_CATEGORY) + " characters or fewer";
        return false;
    }
    if (!categories.has(fromClean)) { error = "category '" + fromClean + "' does not exist"; return false; }
    if (categories.has(toClean)) { error = "category '" + toSentenceCase(toClean) + "' already exists"; return false; }

    categories.rename(fromClean, toClean);
    std::string finalName = toSentenceCase(toClean);
    for (int i = 0; i < expenses.count(); i++) {
        Expense& e = expenses.getExpense(i);
        if (toSentenceCase(e.category) == fromClean) e.category = finalName;
    }
    return true;
}

// ---------- ADD A USER (Admin / Dev only) ----------
bool addUserService(const Person& actor, PeopleTable& people,
    const std::string& usernameText, const std::string& passwordText, std::string& error) {

    if (!isAdminOrDev(actor)) { error = "only Admins and the Developer can add users"; return false; }

    std::string username = tolowerNtrim(usernameText);
    std::string password = trim(passwordText);
    if (username.empty() || username.length() > 20) {
        error = "username must be 1 to 20 characters";
        return false;
    }
    for (char c : username) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) { error = "username may only contain letters, digits and underscores"; return false; }
    }
    if (password.length() < 4) {
        error = "password must be at least 4 characters";
        return false;
    }
    if (people.find(username) != nullptr) {
        error = "user '" + username + "' already exists";
        return false;
    }

    Person p;
    p.username = username;
    p.password = password;
    p.role = Role::USER;
    p.appointedBy = actor.username;
    people.insert(p);
    return true;
}

// ---------- CHANGE PASSWORD (own account) ----------
bool changePasswordService(Person& actor,
    const std::string& oldPass, const std::string& newPass, std::string& error) {

    if (actor.password != trim(oldPass)) {
        error = "current password is incorrect";
        return false;
    }
    std::string cleanNew = trim(newPass);
    if (cleanNew.length() < 4) {
        error = "new password must be at least 4 characters";
        return false;
    }
    actor.password = cleanNew;
    return true;
}
