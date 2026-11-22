#pragma once
#include <string>

enum class Role { USER, ADMIN, DEV };
inline std::string roleName(Role r) {
	switch (r) {
		case Role::DEV:   return "DEV";
		case Role::ADMIN: return "ADMIN";
		default:          return "USER";
	}
}

class Date {
	int day = 0;
	int	month = 0;
	int year = 0;


public:
	Date(int d, int m, int y) :day(d), month(m), year(y) {
		
	}
	Date() = default;

	void SetDate(int d, int m, int y) {
		day = d;month = m;year = y;
	}
	std::string GetDate() const {
		return std::to_string(day) + "/" + std::to_string(month) + "/" + std::to_string(year);
	}
	//try
	//	if (day < 1 || day>31 || month < 1 || month>12 || year < 1950 || year>9999) 
	//		throw Error;

};

struct Expense {
    int id = 0;
    Date date;          // like "03/02/2026"
    std::string category;
    std::string description;
    int amount = 0;            // PKR
    std::string owner;         // a username
};

struct Person {
    std::string username;
    std::string password;      // dummy demo password
    Role role = Role::USER;
    std::string appointedBy;   // text from the file, "-" for the Developer
    Person* parent = nullptr;  // tree link, stays nullptr for normal users
	Person* children[20] = {};      // admins this person appointed
    int childCount = 0;
};