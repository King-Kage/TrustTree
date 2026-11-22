#include <iostream>
#include "tree.h"


bool buildTree(PeopleTable& people, Person*& root, std::string& error) {

    // ---------- RULE 1: exactly one Developer ----------
    int devCount = 0;
    Person* dev = nullptr;
    people.forEach([&](Person& p) {  //[&]: "Inside this lambda, let me use local variables from the surrounding function by reference if I change them, change the real ones outside."
        if (p.role == Role::DEV) {
            devCount++;
            dev = &p;
        }
        });

    if (devCount != 1) {
        error = "exactly one Developer required, found " + std::to_string(devCount);
        return false;
    }

    //PASS 2: connect each Admin to their appointer ----------
    bool failed = false;                       //forEach cannot stop early, so we remember a failure
    people.forEach([&](Person& p) {
        if (failed) return;                    //already broken, skip the rest
        if (p.role != Role::ADMIN) return;     //only Admins get attached (Dev is the root, Users are not in the tree)

        Person* boss = people.find(p.appointedBy);

        if (boss == nullptr) {                                            // RULE 2: appointer must exist
            error = "admin '" + p.username + "' was appointed by '" + p.appointedBy + "', who does not exist";
            failed = true; return;
        }
        if (boss == &p) {                                                 // appointed himself
            error = "admin '" + p.username + "' cannot appoint himself";
            failed = true; return;
        }
        if (boss->role == Role::USER) {                                   //RULE 2b: appointer must be Admin or Dev
            error = "admin '" + p.username + "' was appointed by '" + boss->username
                + "', who is not an Admin or the Developer";
            failed = true; return;
        }
        if (boss->childCount >= 20) {                                     // children[20] is full
            error = "'" + boss->username + "' already has 20 appointees (limit reached)";
            failed = true; return;
        }

        p.parent = boss;                                  // child -> up to boss
        boss->children[boss->childCount] = &p;            // boss -> down to child
        boss->childCount++;
     });



    if (failed) return false;

    // ---------- RULE 3 n 4: every Admin must climb up to the Developer ----------
    people.forEach([&](Person& p) {
        if (failed) return;
        if (p.role != Role::ADMIN) return;

        Person* cur = &p;
        int steps = 0;
        while (cur != nullptr && cur != dev && steps <= people.size()) {
            cur = cur->parent;                            // one step up
            steps++;
        }
        if (cur != dev) {                                 // never arrived: a loop (or a dead end)
            error = "'" + p.username + "' does not lead up to the Developer (appointment loop)";
            failed = true;
        }
        });
    if (failed) return false;

    root = dev;
    return true;
}

void printTree(const Person* node, int depth) {
    if (node == nullptr) return;

    //1.indent based on level
    for (int i = 0; i < depth; i++) {
        std::cout << "  ";
    }

    //2 pint this person
    std::cout << node->username << " (" << roleName(node->role) << ")\n";

    //3. do the same for every child one level deeper
    for (int i = 0; i < node->childCount; i++) {
        printTree(node->children[i], depth + 1);
    }
}