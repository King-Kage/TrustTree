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

std::string show(const std::string& line, char sep, int maxParts = 10) {
    std::string out[10];
    int n = split(line, sep, out, maxParts);
  
    if (n < 0) return "TOO MANY";
    std::string r = std::to_string(n) + ":";

    for (int i = 0; i < n; i++) { 
        if (i > 0) r += "|"; 

        r += out[i];
    }
    return r;
}

int main() {
    //File openenig check:=================================================
    std::ifstream in("data/users.csv");
    if (!in) {
        std::cout << "Could not open data/users.csv\n";
        return 1;
    }
    //:==========================================================
    

   
    return 0;
}
