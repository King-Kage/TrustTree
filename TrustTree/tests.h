#pragma once
#include<string>
#include "models.h"


static void check(const std::string& name, bool ok);

static void section(const std::string& title);

static void expectText(const std::string& label, const std::string& got, const std::string& want);

static void expectDate(const std::string& input, bool shouldBeValid);

static void expectAmount(const std::string& input, bool shouldBeValid, int wantValue = 0);

static void expectBadExpenseLine(const std::string& label, const std::string& line, const std::string& errorPart);



static void expectBadUserLine(const std::string& label, const std::string& line, const std::string& errorPart);

static Expense makeExpense(int id);

void testExpenses();

void printTestSummary();
std::string showExpense(const std::string& line);

std::string errorOf(const std::string& line);

bool runTests(bool showPasses);