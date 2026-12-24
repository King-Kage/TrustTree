#pragma once
#include <string>
#include "models.h"
#include "ExpenseArray.h"
#include "ExpenseStack.h"
#include "PeopleTable.h"
#include "CategoryList.h"
#include "Graph.h"

Person* authenticate(PeopleTable& people, const std::string& username, const std::string& password);

bool addExpenseService(const Person& actor, ExpenseArray& expenses, const PeopleTable& people,
    const CategoryList& categories, LocationGraph& graph,
    const std::string& ownerText, const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    const std::string& locationText, const std::string& itemsText,
    const std::string& latText, const std::string& lngText,
    Expense& created, std::string& error);

bool editExpenseService(const Person& actor, ExpenseArray& expenses, const CategoryList& categories,
    LocationGraph& graph, int id,
    const std::string& dateText, const std::string& categoryText,
    const std::string& descriptionText, const std::string& amountText,
    const std::string& locationText, const std::string& itemsText,
    Expense& updated, std::string& error);

bool addCategoryService(const Person& actor, CategoryList& categories,
    const std::string& name, std::string& error);

bool renameCategoryService(const Person& actor, CategoryList& categories, ExpenseArray& expenses,
    const std::string& fromName, const std::string& toName, std::string& error);

bool addUserService(const Person& actor, PeopleTable& people,
    const std::string& usernameText, const std::string& passwordText, std::string& error);

bool changePasswordService(Person& actor,
    const std::string& oldPass, const std::string& newPass, std::string& error);

bool deleteExpenseService(const Person& actor, ExpenseArray& expenses, ExpenseStack& undo,
    int id, std::string& error);

bool undoService(const Person& actor, ExpenseArray& expenses, ExpenseStack& undo,
    Expense& restored, std::string& error);
