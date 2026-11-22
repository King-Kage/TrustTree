#pragma once
#include <string>
#include "models.h"



bool isleap(int year);
int  daysinMonth(int month, int year);                   // -1 if month/year is out of range

bool isdigits(const std::string out[], int n);

bool parseDate(std::string rawData, Date& d);            //"dd/mm/yyyy"
bool parseAmount(const std::string& s, int& out);        //also used for ids
bool parseExpenseLine(const std::string& line, Expense& out, std::string& error);

bool parseRole(const std::string& text, Role& out);      //"ADMIN" -> Role::ADMIN
bool parseUserLine(const std::string& line, Person& out, std::string& error);