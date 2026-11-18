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
    split(rawData, '/', out, 3);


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


int main() {
	//File openenig check:=================================================
	std::ifstream in("data/users.csv");
	if (!in) {
		std::cout << "Could not open data/users.csv\n";
		return 1;
	}
    Date d;
    
    std::cout << parseDate("00/12/2026", d) << std::endl;
    std::cout << parseDate("31/04/2026", d)<< std::endl;
    std::cout << parseDate("29/02/2100", d) << std::endl;

	//:==========================================================
    return 0;
}




