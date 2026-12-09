
//tree.cpp

#include <iostream>
#include "tree.h"
#include "permissions.h"

bool buildTree(PeopleTable& people, Person*& root, std::string& error) {

    // RULE 1: only 1 Developer ----------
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

    for (int i = 0; i < depth; i++) {
        std::cout << "  ";
    }

    //pint this person
    std::cout << node->username << " (" << roleName(node->role) << ")\n";

  
    for (int i = 0; i < node->childCount; i++) {
        printTree(node->children[i], depth + 1);
    }
}

bool isInBranch(const Person* boss, const Person* target) {
    if (boss == nullptr || target == nullptr) return false;

    const Person* cur = target->parent;      // start ONE step above the target
    while (cur != nullptr) {
        if (cur == boss) return true;   //its checking down to up if this boss is actually 'boss' n if he can dismiss target
        cur = cur->parent;
    }
    return false;
}


bool canDismiss(const Person& actor, const Person& target, std::string& reason) {
    if (target.role == Role::DEV) {
        reason = "nobody can dismiss the Developer";
        return false;
    }
    if (&target == &actor) {   //obv if theri address same mean same person
        reason = "you cannot dismiss yourself";
        return false;
    }
    if (target.role != Role::ADMIN) {  //only admins can be removed from admin normal user already normal...
        reason = "'" + target.username + "' is not an Admin";
        return false;
    }
    if (!isAdminOrDev(actor)) {
        reason = "only Admins and the Developer can dismiss";
        return false;
    }
    if (!isInBranch(&actor, &target)) {
        reason = "'" + target.username + "' you can only dismiss Admins appointed by you or someone under you ";
        return false;
    }
    return true;
}



bool dismiss(Person& actor, Person& target, std::string& error) {
    if (!canDismiss(actor, target, error)) return false;

    // Will 'actor' have room for the appointees that are about to move under them?
    Person* oldParent = target.parent;
    int slotsFreed = (oldParent == &actor) ? 1 : 0;  //if the one whos dismissing is direct parent of the target then obv 1 place in admins child will be freed
                                                     //and if is someone else(might be someone above the admin who appointed) dismissing then obv their own slot wont be freed..
                                                    //EG:    // dev(dismisser)
                                                                   //-ADMIN1 APPOINTED BY dev
                                                                       //-ADMIN2 appointed by ADMIN1(being dismissed by dev so dev will get the childrens of admiin2_

    if (actor.childCount - slotsFreed + target.childCount > 20) {  //here we check if it isnt already full  by adding both dissmisser n the dismissed slots.
        error = "'" + actor.username + "': more than 20 appointees NOT allowed"; //wont dissmiss
        return false;
    }

    // 1. take target out of the old parent's children (shift everything after it one step left)
    if (oldParent != nullptr) {
        int pos = -1;
        for (int i = 0; i < oldParent->childCount; i++) {
            if (oldParent->children[i] == &target) { pos = i; break; }  //traverse until we reach the target n assign its positions
        }
        if (pos != -1) {   //mean we found the target
            for (int i = pos; i < oldParent->childCount - 1; i++) {
                oldParent->children[i] = oldParent->children[i + 1]; //shift everything after it one step left
            }
            oldParent->childCount--;
            oldParent->children[oldParent->childCount] = nullptr;
        }
    }

    // 2. move targets appointees under the person who dismissed target
    for (int i = 0; i < target.childCount; i++) {
        Person* child = target.children[i];
        child->parent = &actor;
        child->appointedBy = actor.username;
        actor.children[actor.childCount] = child;
        actor.childCount++;
        target.children[i] = nullptr;
    }
    target.childCount = 0;

    // 3. target becomes an ordinary User, outside the tree
    target.role = Role::USER;
    target.parent = nullptr;
    return true;
}












bool appoint(Person& actor, Person& user, std::string& error) {   //insertion of a leaf node into a general tree
    if (!isAdminOrDev(actor)) {
        error = "only Admins and the Developer can promote";
        return false;
    }
    if (user.role == Role::DEV) {
        error = "the Developer cannot be promoted";
        return false;
    }
    if (user.role == Role::ADMIN) {
        error = "'" + user.username + "' is already an Admin";
        return false;
    }
    if (actor.childCount >= 20) {
        error = "'" + actor.username + "' already has 20 appointees (limit reached)";
        return false;
    }

    user.role = Role::ADMIN;
    user.parent = &actor;                                  // child -> up to boss
    user.appointedBy = actor.username;
    actor.children[actor.childCount] = &user;              // boss -> down to child
    actor.childCount++;
    return true;
}