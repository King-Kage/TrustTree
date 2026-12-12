#pragma once
#include <string>
#include "models.h"
#include "ExpenseArray.h"
#include "ExpenseStack.h"
#include "PeopleTable.h"
#include "CategoryList.h"

Person* authenticate(PeopleTable& people, const std::string& username, const std::string& password);

bool addExpenseService(const Person& actor, ExpenseArray& expenses, const PeopleTable& people,
    const CategoryList& categories,
    const std::string& ownerText, const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    Expense& created, std::string& error);

bool editExpenseService(const Person& actor, ExpenseArray& expenses, const CategoryList& categories, int id,
    const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    Expense& updated, std::string& error);

bool addCategoryService(const Person& actor, CategoryList& categories,
    const std::string& name, std::string& error);

bool deleteExpenseService(const Person& actor, ExpenseArray& expenses, ExpenseStack& undo,
    int id, std::string& error);

bool undoService(const Person& actor, ExpenseArray& expenses, ExpenseStack& undo,
    Expense& restored, std::string& error);