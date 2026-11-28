#pragma once
#include "models.h"
#include "ExpenseArray.h"
#include "PeopleTable.h"



void viewMyExpenses(const Person& actor, const ExpenseArray& expenses);


void viewAllExpenses(const Person& actor, const ExpenseArray& expenses);                              // Admin/Dev only
void viewUserExpenses(const Person& actor, const ExpenseArray& expenses, const PeopleTable& people);  // Admin/Dev only


void addExpense(const Person& actor, ExpenseArray& expenses, const PeopleTable& people);

void editExpense(const Person& actor, ExpenseArray& expenses);
void deleteExpense(const Person& actor, ExpenseArray& expenses);



void undoLastDelete(const Person& actor, ExpenseArray& expenses);
void clearUndoStack();
