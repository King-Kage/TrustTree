//auth.cpp:

#include "auth.h"
#include <iostream>
#include <string>
#include "input.h"
#include "textManip.h"

Person* login(PeopleTable& people) {
    const int MAX_ATTEMPTS = 3;

    for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
        std::string typedName, typedPass;
        if (!readLine("Username: ", typedName)) return nullptr;
        if (!readLine("Password: ", typedPass)) return nullptr;

                 // usernames: trim + lowercase 
                 // passwords: trim only, caps matter
        Person* who = people.find(tolowerNtrim(typedName));
        if (who != nullptr && who->password == trim(typedPass)) return who;

        std::cout << "Invalid username or password.";
        if (attempt < MAX_ATTEMPTS) std::cout << " (" << (MAX_ATTEMPTS - attempt) << " attempt left)";
        std::cout << "\n";
    }

    std::cout << "Too many failed attempts. Returning to the start screen.\n";
    return nullptr;
}