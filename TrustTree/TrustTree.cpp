#include <iostream>
#include <fstream>
#include <string>
#include "models.h"

void check(const std::string& name, const std::string& got, const std::string& expected) {
    std::cout << (got == expected ? "PASS  " : "FAIL  ") << name
        << "   got [" << got << "]  expected [" << expected << "]\n";
}

std::string trim(std::string s){
    size_t StrtPos = s.find_first_not_of(" \t\r\n");
    size_t EndPos = s.find_last_not_of(" \t\r\n");

    if (StrtPos != std::string::npos && EndPos != std::string::npos) return s.substr(StrtPos, EndPos - StrtPos + 1);
    else return "";
   // trim whitespace from the left of a string n return index of the FIRST non-whitespace character
   // trim whitespace from the right of a string n return index of the LAST non-whitespace character
   // use sub string to return the trimmed string: "substr(strt index, end index - start index + 1);"
}

std::string tolower (std::string x) {
    std::string s = trim(x);
    for (size_t i = 0;i < s.length();i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') {
            s[i] = s[i] + 32;
        }
    }
    return s;
}


int main() {
    //File openenig check:=================================================
    std::ifstream in("data/users.csv");
    if (!in) {
        std::cout << "Could not open data/users.csv\n";
        return 1;
    }
    //:==========================================================

    check("T1", trim("   dad   "), "dad");
    check("T2", trim("dad"), "dad");
    check("T3", trim(""), "");
    check("T4", trim(" "), "");
    check("T5", trim("\tdad\r"), "dad");
    check("T6", trim(" a b "), "a b");
    std::cout << std::endl;
    check("L1", tolower("DAD"), "dad");
    check("L2", tolower("Dad"), "dad");
    check("L3", tolower("dad123"), "dad123");
    check("L4", tolower(""), "");
    check("extra L5", tolower("  DadDyY "), "daddyy");


    return 0;
}


//bool split(std::string line, Expense &obj) {
//    size_t x=0;
//    size_t cnt = 1;
//
//    for (size_t i =line.find(',',0);cnt < 6;i= line.find(',', x)) { // < 5bcoz we have 5 ',' in our expense files single line
//       
//        
//        if (i != std::string::npos) {
//            switch (cnt) {
//            case(1):
//                    obj.id = std::stoi(line.substr(x, i - x));
//                    x = i+1;
//                    cnt++;
//                    continue;
//                
//            case(2):
//                obj.date = line.substr(x, i - x);
//                x = i + 1;
//                cnt++;
//                continue;
//
//            case(3):
//                obj.category= line.substr(x, i - x);
//                x = i + 1;
//                cnt++;
//                continue;
//
//            case(4):
//                obj.description = line.substr(x, i - x);
//                x = i + 1;
//                cnt++;
//                continue;
//
//            case(5):
//                obj.amount = std::stoi(line.substr(x, i - x));
//                cnt++;
//                x = i + 1;
//                continue;
//            }   
//        }
//        
//        else  return false;
//
//        obj.date = line.substr(x, i - x);
//        x = i + 1;
//        cnt++;
//        return true;
//    }
//}
