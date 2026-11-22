#include <iostream>

#include "models.h"
#include "ExpenseArray.h"
#include "PeopleTable.h"
#include "loaders.h"
#include "display.h"
#include "tests.h"
#include "tree.h"








int main() {
    // Flip to false when you don't want the tests to run at startup.
    // (In Stop 10 this becomes a menu option.)


    std::cout << "\n================ REAL PROGRAM ================\n";
    PeopleTable people;                                          // 11 buckets
    if (!loadUsers("data/users.csv", people)) return 1;          // bad users file = stop

    ExpenseArray expenses;
    if (loadExpenses("data/expenses.csv", expenses, people) < 0) return 1;

    printPeople(people);
    printExpenses(expenses);

    Person* root = nullptr;
    std::string err;
    if (!buildTree(people, root, err)) {
        std::cout << "TREE ERROR: " << err << "\n";
        return 1;
    }
    printTree(root);
    return 0;
}

