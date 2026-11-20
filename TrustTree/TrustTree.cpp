#include <iostream>
#include <fstream>
#include <string>
#include <stdexcept>
#include "models.h"
#include "ExpenseArray.h"


std::string trim(std::string s){
    size_t StrtPos = s.find_first_not_of(" \t\r\n");
    size_t EndPos = s.find_last_not_of(" \t\r\n");

    if (StrtPos != std::string::npos && EndPos != std::string::npos) return s.substr(StrtPos, EndPos - StrtPos + 1);
    else return "";
   // trim whitespace from the left of a string n return index of the FIRST non-whitespace character
   // trim whitespace from the right of a string n return index of the LAST non-whitespace character
   // use sub string to return the trimmed string: "substr(strt index, end index - start index + 1);"
}

std::string tolowerNtrim (std::string x) {
    std::string s = trim(x);
    for (size_t i = 0;i < s.length();i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') {
            s[i] = s[i] + 32;
        }
    }
    return s;
}

int split(const std::string& line, char sep, std::string out[], int max) {
    size_t x=0;
    int cnt =0 ;
    size_t i = line.find(sep, 0);   

    if (i == std::string::npos) {
        out[cnt] = trim(line);
        return 1;
    }

    for (;i != std::string::npos;i= line.find(sep, x)) {
        if (cnt > max-1)return -1;            
            out[cnt] = trim(line.substr(x, i - x));           
            x = i + 1;
            cnt++;        
    }

    if (cnt > max-1)return -1;
        out[cnt] = trim(line.substr(x));
        cnt++;

        return cnt;
}

std::string toSentenceCase(const std::string& x) {
    std::string s = tolowerNtrim(x);
    if (s[0] >= 'a' && s[0] <= 'z') s[0] = s[0] - 32;
    return s;
}

//=============================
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
        if (out[i].empty() || out[i].length()>4) return false;
        for (size_t j = 0;j < out[i].length();j++) {
            if ((out[i][j] < '0'|| out[i][j] > '9')) return false;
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
    std::string f[6];                          // f[0] to f[5] = the six fields
    int n = split(line, ',', f, 6);

    if (n == -1) { error = "too many fields (expected 6)"; return false; }
    if (n != 6) { error = "expected 6 fields, found " + std::to_string(n); return false; }

    int id = 0;
    if (!parseAmount(f[0], id)) {
        error = "Wrong id '" + f[0];
        return false;
    }

    Date date;
    if (!parseDate(f[1], date)) {
        error = "wrong date '" + f[1] + "' (use day/month/year)";
        return false;
    }

    int amount = 0;
    if (!parseAmount(f[4], amount)) {
        error = "wrong amount '" + f[4];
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


int main() {
	//File openenig check:=================================================
	std::ifstream in("data/users.csv");
	if (!in) {
		std::cout << "Could not open data/users.csv\n";
		return 1;
	}
	//:==========================================================


    std::cout << showExpense("1,01/02/2026,Medical,Homeopathic clinic medicines,4200,dad") << std::endl;
    std::cout << showExpense("4,01/02/2026,medical,Abbu medicines,15340,dad") << std::endl;
    std::cout << showExpense("19,07/02/2026,GROCERY,Pharmacy grocery,22070,maria") << std::endl;
    std::cout << showExpense(" 7 , 01/02/2026 , gift , Gift box , 500 , DAD ") << std::endl;
    std::cout << showExpense("1,01/02/2026,Medical,Clinic,4200,dad\r") << std::endl;






    return 0;
}




