//loaders.cpp:


#include "loaders.h"
#include <iostream>
#include <fstream>
#include "textManip.h"
#include "parsing.h"


// Reads the whole users file into the hash table
//bad row for peopl is FATAL if a person is missing or duplicated, it can cause a big issue in trees etc
// Better to stop loudly
bool loadUsers(const std::string& path, PeopleTable& table) {
    std::ifstream in(path);
    if (!in) {
        std::cout << "ERROR: could not open " << path << "\n";
        return false;
    }

    std::string line;
    int lineNo = 0;
    int loaded = 0;

    while (std::getline(in, line)) {
        lineNo++;
        if (lineNo == 1) continue;                  //header row: this in my file ive made it for jus info not actual data
        if (trim(line).empty()) continue;           //blank line (e.g. at end of file)

        Person p;
        std::string error;
        if (!parseUserLine(line, p, error)) {   //assiging the attributes of the person 
            std::cout << "ERROR in " << path << " line " << lineNo << ": " << error << "\n";
            return false;
        }
        if (!table.insert(p)) {                     // insert() returns false on a duplicate
            std::cout << "ERROR in " << path << " line " << lineNo  << ": duplicate username '" << p.username << "'\n";
            return false;
        }
        loaded++;
    }

    std::cout << "Loaded " << loaded << " users from " << path << "\n";
    return true;
}


///EXPENSES===========================================================================

// Loads expenses.csv into 'arr'. A bad row is SKIPPED with a warning that has the
//line number (the program keeps going). Returns how many rows were loaded,
// or -1 if the file could not be opened.
int loadExpenses(const std::string& path, ExpenseArray& arr, const PeopleTable& people) {
    std::ifstream in(path);
    if (!in) {
        std::cout << "ERROR: could not open " << path << "\n";
        return -1;
    }

    std::string line;
    int lineNo = 0, loaded = 0, skipped = 0;

    while (std::getline(in, line)) {
        lineNo++;
        if (lineNo == 1) continue;                  //header row; useless
        if (trim(line).empty()) continue;           //blank line

        Expense e;
        std::string error;

        if (!parseExpenseLine(line, e, error)) {
            std::cout << "WARNING line " << lineNo << " skipped: " << error << "\n";
            skipped++;
            continue;
        }
        if (people.find(e.owner) == nullptr) {      // owner must be user: since the people is node we traverse through
            std::cout << "WARNING line " << lineNo << " skipped: unknown owner '" << e.owner << "'\n";
            skipped++;
            continue;
        }
        if (arr.findIndexById(e.id) != -1) {        //webasically looked in expense array(data) n checked for duplicate id
            std::cout << "WARNING line " << lineNo << " skipped: duplicate id " << e.id << "\n";
            skipped++;
            continue;
        }

        arr.addExpenseAtEnd(e); //after all above checks we add it to the growing array
        loaded++;
    }

    std::cout << "Loaded " << loaded << " expenses from " << path
        << " (" << skipped << " skipped)\n";
    return loaded;
}
//END EXPENSES========================================================================================================