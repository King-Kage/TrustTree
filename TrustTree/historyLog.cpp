//historyLog.cpp:


#include "historyLog.h"
#include <iostream>
#include <iomanip>
#include "History.h"
#include "permissions.h"
#include "input.h"

static History history;            // ONE history of the whole program
static LogEntry pending;           // attempt that is open right now
static bool attemptOpen = false;
static const int LATEST = 20;      // history screen shows this many first

void beginAttempt(const Person& who, const std::string& action) {
    pending = LogEntry();                  // starting from mpty entry
    pending.who = who.username;
    pending.role = who.role;
    pending.action = action;
    pending.allowed = true;                
    attemptOpen = true;      //meaning attempt is ongoing: didnt choose logout
}

void markDenied(const std::string& reason) {
    if (!attemptOpen) return;        
    pending.allowed = false;
    pending.detail = reason;
}

void endAttempt() {
    if (!attemptOpen) return;
    pending.number = history.size() + 1;
    history.addAtFront(pending);          
    attemptOpen = false;
}

// Prints the first 'limit' entries (newest first) under a header.
static void printAttempts(int limit) {
    std::cout << std::left
        << std::setw(5) << "#" << std::setw(10) << "WHO" << std::setw(8) << "ROLE"
        << std::setw(28) << "ACTION" << "RESULT\n"
        << std::string(80, '-') << "\n";

    int shown = 0;
    for (const History::Node* cur = history.getHead(); cur != nullptr && shown < limit; cur = cur->next) {
        const LogEntry& e = cur->entry;
        shown++;
        std::cout << std::left
            << std::setw(5) << e.number << std::setw(10) << e.who << std::setw(8) << roleName(e.role)
            << std::setw(28) << e.action << (e.allowed ? "ALLOWED" : "DENIED");
        if (!e.allowed) std::cout << "  (" << e.detail << ")";
        std::cout << "\n";
    }
}

void showHistory(const Person& actor) {
    if (!isAdminOrDev(actor)) {
        std::cout << "Permission denied: only Admins and Developer can view history\n";
        markDenied("only Admins and Developer can view the history");
        return;
    }

    if (history.empty()) {
        std::cout << "\nhistory is empty....\n";
        return;
    }

    int total = history.size();
    int toShow = (total < LATEST) ? total : LATEST;
    std::cout << "\nHistory: latest " << toShow << " of " << total << " attempts, newest first:\n";
    printAttempts(toShow);

    if (total > LATEST && askYesNo("Show all " + std::to_string(total) + " entries? (y/n): ")) {
        std::cout << "\nAll " << total << " attempt(s), newest first\n";
        printAttempts(total);
    }
}