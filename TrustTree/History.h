#pragma once
#include <string>
#include "models.h"

//One line of the history.
struct LogEntry {
    int number = 0;               //1, 2, 3... in the order things happened
    std::string who;              // username of the person who tried
    Role role = Role::USER;       // their role AT THAT MOMENT
    std::string action;           // what they tried, e.g. "Edit an expense"
    bool allowed = true;          // true = the system accepted the attempt, false = it refused
    std::string detail;           //    why it was refused (empty when allowed)
};

//history: a singly linked list, NEWEST entry at the front
//       head -> [#5 newest] -> [#4] -> [#3] -> [#2] -> [#1 oldest] -> nullptr
class History {
public: 
    struct Node {
        LogEntry entry;
        Node* next;
        Node(const LogEntry& e, Node* n) : entry(e), next(n) {}
    };

private:
    Node* head;      // newest entry (nullptr when empty)
    int count;

public:
   
    History() : head(nullptr), count(0) {}

    ~History() {
        while (head != nullptr) {
            Node* next = head->next;          
            delete head;
            head = next;
        }
    }

    History(const History&) = delete;
    History& operator=(const History&) = delete;


    // O(1): new node points at old head, then becomes the head
    void addAtFront(const LogEntry& e) {
        head = new Node(e, head);
        count++;
    }

    int size() const { return count; }
    bool empty() const { return head == nullptr; }

    const Node* getHead() const { return head; }
};