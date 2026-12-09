//display.cpp:

#include "display.h"
#include <iostream>
#include <iomanip>
#include <string>

void printPeople(const PeopleTable& people) {
    std::cout << "\n" << std::left
        << std::setw(10) << "USERNAME" << std::setw(11) << "PASSWORD"
        << std::setw(8) << "ROLE" << "APPOINTED BY\n"
        << std::string(42, '-') << "\n";
    people.forEach([](const Person& p) {
        std::cout << std::left << std::setw(10) << p.username << std::setw(11) << p.password
            << std::setw(8) << roleName(p.role) << p.appointedBy << "\n";
        });
}

void printExpenseHeader() {
    std::cout << "\n" << std::left
        << std::setw(4) << "ID" << std::setw(12) << "DATE"
        << std::setw(15) << "CATEGORY" << std::setw(32) << "DESCRIPTION"
        << std::right << std::setw(9) << "AMOUNT" << "  " << std::left << "OWNER\n"
        << std::string(80, '-') << "\n";
}

void printExpenseRow(const Expense& e) {
    std::cout << std::left << std::setw(4) << e.id << std::setw(12) << e.date.GetDate()
        << std::setw(15) << e.category << std::setw(32) << e.description
        << std::right << std::setw(9) << e.amount << "  " << std::left << e.owner << "\n";
}

void printExpenses(const ExpenseArray& arr) {
    printExpenseHeader();
    for (int i = 0; i < arr.count(); i++) printExpenseRow(arr.getExpense(i));
}