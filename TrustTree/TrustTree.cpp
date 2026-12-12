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








int main() {

    std::cout << "\n================ REAL PROGRAM ================\n";
    PeopleTable people;                                          // 11 buckets
    if (!loadUsers("data/users.csv", people)) return 1;          // bad users file = stop

    ExpenseArray expenses;
    if (loadExpenses("data/expenses.csv", expenses, people) < 0) return 1;

    CategoryList categories;
    const char* defaults[] = { "Grocery", "Bills", "Medical", "Education", "Maintenance",
                               "Car", "Gift", "Luxury", "Zakat", "Miscellaneous" };
    for (const char* d : defaults) categories.add(d);
    for (int i = 0; i < expenses.count(); i++) categories.add(expenses.getExpense(i).category);


    Person* root = nullptr;
    std::string err;
    if (!buildTree(people, root, err)) {
        std::cout << "TREE ERROR: " << err << "\n";
        return 1;
    }

    runServer(people, expenses, categories);       // web version
    // runStartScreen(people, expenses);   // old console version, kept for reference
    return 0;
}

