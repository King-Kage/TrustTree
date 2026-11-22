#pragma once
#include <stdexcept>
#include "models.h"

// A growing row of Expense boxes.
//   capacity= how many boxes we own right now
//   size= how many of them are filled (always size <= capacity)
//
//   [ e0 | e1 | e2 | .. | .. | .. | .. | .. ]
//     filled (size = 3)    empty    (capacity = 8)

class ExpenseArray {
    Expense* data;   // points to the first box of our row
    int size;
    int capacity;

    // Called when the row is full: build a bigger row, move everything over
    void grow() {
        int newCap = capacity * 2;
        Expense* bigger = new Expense[newCap];       //1. a new, bigger row
        for (int i = 0; i < size; i++) {
            bigger[i] = data[i];                     //2. copy every filled box
        }
        delete[] data;                               //3. throw the old row away
        data = bigger;                               //4. point at the new row
        capacity = newCap;
    }

public:
    // Constructor: start with space for 4
    ExpenseArray() : data(new Expense[4]), size(0), capacity(4) {}

    ~ExpenseArray() { delete[] data; }


    ExpenseArray(const ExpenseArray& other) : data(new Expense[other.capacity]), size(other.size), capacity(other.capacity) {
        for (size_t i = 0; i < size; i++) {
            data[i] = other.data[i];
        }
    }

    ExpenseArray& operator=(const ExpenseArray& other) {
        if (this == &other) return *this;            //"a = a;" must not break anything
        Expense* fresh = new Expense[other.capacity];  //build the copy first...
        for (size_t i = 0; i < other.size; i++) {
            fresh[i] = other.data[i];
        }
        delete[] data;                               //...then free our old row
        data = fresh;
        size = other.size;
        capacity = other.capacity;
        return *this;
    }
    // -----------------------------------------------------------------------

	//adding an expense at end, it also grows the row if needed
    void addExpenseAtEnd(const Expense& e) {
        if (size == capacity) grow();
        data[size] = e;
        size++;
    }

    //get the item at index i. Throws if there is no such item
    Expense& getExpense(int i) {
        if (i < 0 || i >= size) throw std::out_of_range("ExpenseArray: bad index");
        return data[i];
    }
    const Expense& getExpense(int i) const {                 // ame but  here for read-only use
        if (i < 0 || i >= size) throw std::out_of_range("ExpenseArray: bad index");
        return data[i];
    }

    int count() const { return size; }

    // Position of the expense with this id, -1 if absent O(n)
    int findIndexById(int id) const {   //data is the array where i keep expenses n keep them by id 
        for (int i = 0; i < size; i++) {
            if (data[i].id == id) return i;
        }
        return -1;
    }

    //Remove the item at 'index' by shifting everything after it one step left.
    //Returns false if there is no such index. O(n).
    //     before: [a | b | c | d]   removeAt(1)   after: [a | c | d]
    bool removeAt(int index) {
        if (index < 0 || index >= size) return false;
        for (int i = index; i < size - 1; i++) {
            data[i] = data[i + 1];
        }
        size--;
        return true;
    }
};