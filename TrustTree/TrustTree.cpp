#include <iostream>
#include "menus.h"
#include "models.h"
#include "ExpenseArray.h"
#include "PeopleTable.h"
#include "loaders.h"
#include "display.h"
#include "service.h"
#include "tree.h"
#include "server.h"
#include "CategoryList.h"
#include "Graph.h"
#include "textManip.h"

// Gives existing CSV rows (which had no location column) sensible map locations
// so the Location Graph is immediately rich and interactive on first launch.
static std::string guessLocation(const Expense& e) {
    std::string cat = toSentenceCase(e.category);
    std::string desc = tolowerNtrim(e.description);
    if (cat == "Medical") return (desc.find("clinic") != std::string::npos || desc.find("emergency") != std::string::npos) ? "Clinic" : "Pharmacy";
    if (cat == "Grocery") return (desc.find("pharmacy") != std::string::npos) ? "Pharmacy" : (e.amount >= 8000 ? "Mall" : "Market");
    if (cat == "Education") return "School";
    if (cat == "Car") return "Fuel";
    if (cat == "Luxury") return "Bakery";
    if (cat == "Gift") return "Mall";
    return "Home";
}

int main() {

    std::cout << "\n================ TRUSTTREE SERVER ================\n";
    PeopleTable people;                                          // 11 buckets
    if (!loadUsers("data/users.csv", people)) return 1;          // bad users file = stop

    ExpenseArray expenses;
    if (loadExpenses("data/expenses.csv", expenses, people) < 0) return 1;

    CategoryList categories;
    const char* defaults[] = { "Grocery", "Bills", "Medical", "Education", "Maintenance",
                               "Car", "Gift", "Luxury", "Zakat", "Miscellaneous" };
    for (const char* d : defaults) categories.add(d);
    for (int i = 0; i < expenses.count(); i++) {
        Expense& e = expenses.getExpense(i);
        categories.add(e.category);
        if (e.location.empty()) e.location = guessLocation(e);
    }

    LocationGraph graph;
    graph.seedDefaults();

    Person* root = nullptr;
    std::string err;
    if (!buildTree(people, root, err)) {
        std::cout << "TREE ERROR: " << err << "\n";
        return 1;
    }

    runServer(people, expenses, categories, graph, root);       // web version
    // runStartScreen(people, expenses);   // old console version, kept for reference
    return 0;
}
