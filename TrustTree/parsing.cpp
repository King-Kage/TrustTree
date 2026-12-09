
//parsing.cpp:

#include "parsing.h"
#include "textManip.h"

//:------------------------------- DATE ---------------------------------------------------
//making date
bool isleap(int year) {
    if (year % 4 == 0 && year % 100 != 0) {
        return true;
    }
    else if (year % 400 == 0) return true;
    return false;
}

int daysinMonth(int month, int year) {

    if (year > 1980 && year < 3000) {
        switch (month) {
        case(1): return 31;//jan
        case(2)://feb
            if (!isleap(year)) return 28;
            else return 29;

        case(3):  return 31;//mar
        case(4):  return 30;//apr
        case(5):  return 31;//may
        case(6):  return 30;//jun
        case(7):  return 31;//jul

        case(8):  return 31;
        case(9):  return 30;
        case(10):  return 31;
        case(11):  return 30;
        case(12):  return 31;
        }
    }
    return -1;
}


bool isdigits(const std::string out[], int n) {


    for (size_t i = 0;i < n;i++) {
        if (out[i].empty() || out[i].length() > 4) return false;
        for (size_t j = 0;j < out[i].length();j++) {
            if ((out[i][j] < '0' || out[i][j] > '9')) return false;
        }
    }
    return true;
}

bool parseDate(std::string rawData, Date& d) {

    int day = 0, month = 0, year = 0;

    std::string out[3];
    if (split(rawData, '/', out, 3) != 3) return false;


    if (!isdigits(out, 3)) return false;


    else {
        day = std::stoi(out[0]);
        month = std::stoi(out[1]);
        year = std::stoi(out[2]);
        if (daysinMonth(month, year) == -1 || day<1 || day>daysinMonth(month, year)) return false;
    }
    d.SetDate(day, month, year);
    return true;
    //:------------------------------- END DATE ---------------------------------------------------
}



bool parseAmount(const std::string& s, int& out) {
    //trim leading and trailing whitespace
    std::string clean = trim(s);

    // reject empty input or inputs with > 9 digit(prevent stoi overflow)
    if (clean.empty() || clean.length() > 9) {
        return false;
    }

    // ensure every char is digit ('0' t0 '9')
    for (char c : clean) {
        if (c < '0' || c > '9') {
            return false;
        }
    }

    int val = std::stoi(clean);


    if (val < 1 || val > 100000000) {
        return false;
    }
    out = val;
    return true;
}


bool parseExpenseLine(const std::string& line, Expense& out, std::string& error) {
    std::string f[6];                          //f[0] to f[5] =  six fields
    int n = split(line, ',', f, 6);

    if (n == -1) { error = "too many fields (expected 6)"; return false; }
    if (n != 6) { error = "expected 6 fields, found " + std::to_string(n); return false; }

    int id = 0;
    if (!parseAmount(f[0], id)) {
        error = "Wrong id '" + f[0] + "'";
        return false;
    }

    Date date;
    if (!parseDate(f[1], date)) {
        error = "wrong date '" + f[1] + "' (use day/month/year)";
        return false;
    }

    int amount = 0;
    if (!parseAmount(f[4], amount)) {
        error = "wrong amount '" + f[4] + "'";
        return false;
    }

    std::string category = toSentenceCase(f[2]);
    if (category.empty()) { error = "category is empty"; return false; }

    std::string description = f[3];
    if (description.empty()) { error = "description is empty"; return false; }

    std::string owner = tolowerNtrim(f[5]);
    if (owner.empty()) { error = "owner is empty"; return false; }

    out.id = id;
    out.date = date;
    out.category = category;
    out.description = description;
    out.amount = amount;
    out.owner = owner;
    return true;

}

//parsing for role========================================================================================

bool parseRole(const std::string& text, Role& out) {
    std::string r = tolowerNtrim(text);
    if (r == "dev") { out = Role::DEV;   return true; }
    if (r == "admin") { out = Role::ADMIN; return true; }
    if (r == "user") { out = Role::USER;  return true; }
    return false;
}

// One line of users.csv  ->  a Person.   On failure: false + a message in 'error'.
bool parseUserLine(const std::string& line, Person& out, std::string& error) {
    std::string f[4];                          // username, password, role, appointedBy
    int n = split(line, ',', f, 4);

    if (n == -1) { error = "too many fields (expected 4)"; return false; }
    if (n != 4) { error = "expected 4 fields, found " + std::to_string(n); return false; }

    std::string username = tolowerNtrim(f[0]);      // usernames are case-insensitive
    if (username.empty()) { error = "username is empty"; return false; }

    std::string password = f[1];                    // already trimmed by split(); case matters
    if (password.empty()) { error = "password is empty for '" + username + "'"; return false; }

    Role role;
    if (!parseRole(f[2], role)) {
        error = "unknown role '" + f[2] + "' (use DEV, ADMIN or USER)";
        return false;
    }

    std::string appointedBy = tolowerNtrim(f[3]);   // "-" stays "-"
    if (appointedBy.empty()) { error = "appointedBy is empty for '" + username + "'"; return false; }

    out.username = username;
    out.password = password;
    out.role = role;
    out.appointedBy = appointedBy;
    out.parent = nullptr;
    out.childCount = 0;
    return true;
}
//---------------------------------------------------------------------------------------------------