#pragma once
#include "PeopleTable.h"
#include "ExpenseArray.h"
#include "CategoryList.h"
#include "Graph.h"

void runServer(PeopleTable& people, ExpenseArray& expenses, CategoryList& categories,
    LocationGraph& graph, Person* root);
