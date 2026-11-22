
#include "tests.h"
#include <iostream>
#include <string>
#include <stdexcept>
#include "models.h"
#include "ExpenseArray.h"
#include "PeopleTable.h"
#include "textManip.h"
#include "parsing.h"
#include "loaders.h"



static bool showPassLines = true;
static int  passCount = 0;
static int  failCount = 0;

//main check
static void check(const std::string& name, bool ok) {
    if (ok) passCount++; else failCount++;
    if (!ok || showPassLines) std::cout << (ok ? "  PASS  " : "  FAIL  ") << name << "\n";
}

static void section(const std::string& title) {
    std::cout << "\n--- " << title << " ---\n";
}

//"expect this text to come out"
static void expectText(const std::string& label, const std::string& got, const std::string& want) {
    std::string name = label + "  ->  \"" + want + "\"";
    if (got != want) name += "     (got \"" + got + "\")";
    check(name, got == want);
}

// "expect this date to be accepted/rejected"
static void expectDate(const std::string& input, bool shouldBeValid) {
    Date d;
    bool got = parseDate(input, d);
    check("parseDate(\"" + input + "\") " + (shouldBeValid ? "accepted" : "rejected"), got == shouldBeValid);
}

//"expect this amount to be accepted/ rejected"
static void expectAmount(const std::string& input, bool shouldBeValid, int wantValue) {
    int v = 0;
    bool got = parseAmount(input, v);
    bool ok = (got == shouldBeValid) && (!shouldBeValid || v == wantValue);
    check("parseAmount(\"" + input + "\") " + (shouldBeValid ? "accepted as " + std::to_string(wantValue) : std::string("rejected")), ok);
}

// "I expect this expense line to be rejected AND the message to mention a word"
static void expectBadExpenseLine(const std::string& label, const std::string& line, const std::string& errorPart) {
    Expense e; std::string err;
    bool rejected = !parseExpenseLine(line, e, err);
    bool msgOk = err.find(errorPart) != std::string::npos;
    check("bad expense line (" + label + ") rejected, message mentions \"" + errorPart + "\"", rejected && msgOk);
}

static void expectBadUserLine(const std::string& label, const std::string& line, const std::string& errorPart) {
    Person p; std::string err;
    bool rejected = !parseUserLine(line, p, err);
    bool msgOk = err.find(errorPart) != std::string::npos;
    check("bad user line (" + label + ") rejected, message mentions \"" + errorPart + "\"", rejected && msgOk);
}

static Expense makeExpense(int id) {
    Expense e;
    e.id = id; e.date.SetDate(1, 1, 2026);
    e.category = "Test"; e.description = "item"; e.amount = 100; e.owner = "dad";
    return e;
}

   


// =========================================================
//  STOP: expenses file



std::string errorOf(const std::string& line) {  //made my own like error catcher
    Expense e; std::string err;
    parseExpenseLine(line, e, err);
    return err;
}

std::string showExpense(const std::string& line) {
    Expense e; std::string err;
    if (!parseExpenseLine(line, e, err)) return "FAIL";
    return "OK:" + std::to_string(e.id) + "|" + e.date.GetDate() + "|" + e.category + "|"
        + e.description + "|" + std::to_string(e.amount) + "|" + e.owner;
}

void testExpenses() {
    section("Expenses files");
    PeopleTable people;
    loadUsers("data/users.csv", people);

    {
        ExpenseArray a;
        int n = loadExpenses("data/expenses.csv", a, people);
        check("data/expenses.csv: all 30 rows load", n == 30 && a.count() == 30);
        int i4 = a.findIndexById(4), i19 = a.findIndexById(19);
        check("id 4 was corrected to category \"Medical\"", i4 != -1 && a.getExpense(i4).category == "Medical");
        check("id 19 was corrected to category \"Grocery\"", i19 != -1 && a.getExpense(i19).category == "Grocery");
    }
    {
        std::cout << "  (WARNING lines below are expected: the loader skipping bad rows on purpose)\n";
        ExpenseArray a;
        int n = loadExpenses("testdata/broken_expenses.csv", a, people);
        check("broken file: only the 2 good rows load", n == 2 && a.count() == 2);
        check("broken file: the survivors are ids 1 and 8",
            a.count() == 2 && a.getExpense(0).id == 1 && a.getExpense(1).id == 8);
        check("broken file: GROCERY / MARIA were normalised",
            a.count() == 2 && a.getExpense(1).category == "Grocery" && a.getExpense(1).owner == "maria");
    }
    {
        ExpenseArray a;
        check("missing expenses file returns -1", loadExpenses("testdata/does_not_exist.csv", a, people) == -1);
    }
}


//
//  RUN
// ============================================================================
void printTestSummary() {
    std::cout << "\n==== TEST SUMMARY: " << passCount << " passed, " << failCount << " failed ====\n";
}

bool runTests(bool showPasses) {
    showPassLines = showPasses;
    passCount = 0;
    failCount = 0;

   
  

    testExpenses();

    printTestSummary();
    return failCount == 0;
}