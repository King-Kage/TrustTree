#pragma once
#include <string>

std::string trim(std::string s);                       


std::string tolowerNtrim(std::string x);                

int split(const std::string& line, char sep, std::string out[], int max);   

std::string toSentenceCase(const std::string& x);        