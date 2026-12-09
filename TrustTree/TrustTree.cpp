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








int main() {

    std::cout << "\n================ REAL PROGRAM ================\n";
    PeopleTable people;                                          // 11 buckets
    if (!loadUsers("data/users.csv", people)) return 1;          // bad users file = stop

    ExpenseArray expenses;
    if (loadExpenses("data/expenses.csv", expenses, people) < 0) return 1;


    Person* root = nullptr;
    std::string err;
    if (!buildTree(people, root, err)) {
        std::cout << "TREE ERROR: " << err << "\n";
        return 1;
    }

    runServer(people, expenses);        // web version
    // runStartScreen(people, expenses);   // old console version, kept for reference
    return 0;
}

