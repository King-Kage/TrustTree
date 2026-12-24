#pragma once
#include <string>
#include <vector>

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
};

// One line item inside a Mall Shopping Trip (e.g., "Milk" = 450 PKR)
struct ExpenseItem {
    std::string name;
    int price = 0;
};

struct Expense {
    int id = 0;
    Date date;          // like "03/02/2026"
    std::string category;
    std::string description;
    int amount = 0;            // PKR (auto-summed if 'items' is non-empty)
    std::string owner;         // a username
    std::string location;      // graph node name (e.g., "Home", "Mall", "Pharmacy")
    double lat = 0.0;          // optional GPS latitude snapped from phone
    double lng = 0.0;          // optional GPS longitude snapped from phone
    std::vector<ExpenseItem> items; // empty for simple 1-line expense; populated for Mall Trips
};

struct Person {
    std::string username;
    std::string password;      // dummy demo password
    Role role = Role::USER;
    std::string appointedBy;   // text from the file, "-" for the Developer
    Person* parent = nullptr;  // tree link, stays nullptr for normal users
	Person* children[20] = {};      // admins this person appointed  W A R N I N G : i believe shouldve used aybe linkedlist, look into it for Final goal after dsa proj
    int childCount = 0;
};


