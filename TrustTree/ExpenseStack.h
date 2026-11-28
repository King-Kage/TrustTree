#pragma once
#include "models.h"

//stack of deleted expenses: LIFO
//   top -> [15] -> [14] -> [9] -> nullptr
class ExpenseStack {
    struct Node {
        Expense item;
        Node* next;
        Node(const Expense& e, Node* n) : item(e), next(n) {}
    };

    Node* top;        //most recent pushed node 
    int count;

public:
    ExpenseStack() : top(nullptr), count(0) {}

    ~ExpenseStack() { clear(); }

    ExpenseStack(const ExpenseStack&) = delete;
    ExpenseStack& operator=(const ExpenseStack&) = delete;

    //new node points at the old top, then becomes the top.
    void push(const Expense& e) {
        top = new Node(e, top);
        count++;
    }

    // hands top item back through 'out' and removes it.
    // Returns false if the stack empty
    bool pop(Expense& out) {
        if (top == nullptr) return false;
        Node* old = top;
        out = old->item;              //copy the item out BEFORE deleting the node
        top = old->next;
        delete old;
        count--;
        return true;
    }

   
    const Expense* peek() const { return top == nullptr ? nullptr : &top->item; }

    bool empty() const { return top == nullptr; }
    int size() const { return count; }

    // used at logout:no undo
    void clear() {
        while (top != nullptr) {
            Node* next = top->next;
            delete top;
            top = next;
        }
        count = 0;
    }
};