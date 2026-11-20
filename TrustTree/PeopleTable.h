#pragma once
#include <iostream>
#include <string>
#include "models.h"

// ============================================================================
//  PeopleTable : a hash table that maps  username  ->  Person
//
//  HOW IT WORKS (separate chaining)
//    * We own an array of "buckets". Each bucket is the head of a small
//      linked chain of nodes.
//    * hash(username) turns the name into a number, and  number % tableSize
//      tells us which bucket the name belongs to.
//    * Two different names can land in the same bucket (a COLLISION).
//      That is fine: they simply sit one after another in that bucket's chain.
//
//        index   chain
//        [ 0 ]-> maria
//        [ 1 ]-> musab -> dad            <- collision: 2 names, 1 bucket
//        [ 2 ]-> (empty)
//        ...
//        [ 8 ]-> moiz -> muaz -> dev     <- collision: 3 names, 1 bucket
//
//  WHY A NODE (and not copying Persons around)?
//    The appointment tree (Stop 5) stores Person* pointers. So a Person must
//    NEVER move in memory once inserted. Every Person lives inside its own
//    heap node, and that node is never copied or moved, so pointers stay valid.
//
//  EXTRA: insertion order
//    Nodes are also threaded onto a second list in the order they were
//    inserted (file order). forEach() walks that list, so Stop 5 can build the
//    tree with children in the same order as the file.
//
//  Big-O  (n = people, m = tableSize, load factor n/m stays small)
//    insert  O(1) average     find  O(1) average     remove  O(n) worst*
//    (*the walk over the insertion-order list; the bucket part is O(1) average)
//    Worst case for insert/find is O(n) if every name hashes to one bucket.
// ============================================================================

class PeopleTable {
    struct Node {
        Person person;
        Node* nextInBucket = nullptr;   // next node in the same bucket
		Node* nextInserted = nullptr;   // fileorder listing 
        explicit Node(const Person& p) : person(p) {}
    };

    Node** buckets;       // array of chain heads
    int tableSize;        // number of buckets
    int count;            // number of people stored
    Node* firstInserted;  
    Node* lastInserted;   


//HASHING------------------------------
    // djb2 hash: h = 5381, then for every character: h = h * 33 + c.
    unsigned int hashOf(const std::string& key) const {                 //this is the method or lkke formulaa we used for hashing here
        unsigned int h = 5381;
        for (size_t i = 0; i < key.length(); i++) {
            h= h*33 + (unsigned char)key[i];
        }
        return h;
    }

	int indexFor(const std::string& key) const {                  //this is like the key to bucket index function, it takes the hash and returns the index of the bucket
        return (int)(hashOf(key) % (unsigned int)tableSize);         //tablesize is set at 11 btw
    }
//HASHING DONE: -------------------------------------------i couldve done both in single func but better practice to separate them for clarity and debugging



    Node* findNode(const std::string& username) const {
        for (Node* cur = buckets[indexFor(username)]; cur != nullptr; cur = cur->nextInBucket) {
            if (cur->person.username == username) return cur;
        }
        return nullptr;
    }

public:
    explicit PeopleTable(int size = 11)
        : buckets(nullptr), tableSize(size > 0 ? size : 11), count(0),
        firstInserted(nullptr), lastInserted(nullptr) {
        buckets = new Node * [tableSize];
        for (int i = 0; i < tableSize; i++) buckets[i] = nullptr;
    }

    ~PeopleTable() {
        Node* cur = firstInserted;               // every node is on this list
        while (cur != nullptr) {
            Node* next = cur->nextInserted;
            delete cur;
            cur = next;
        }
        delete[] buckets;
    }

    // Copying is switched off on purpose: the tree holds Person* pointers into
    // this table, so a copy would give pointers that belong to the wrong table.
    PeopleTable(const PeopleTable&) = delete;
    PeopleTable& operator=(const PeopleTable&) = delete;

    // Adds a person. Returns false (and adds nothing) if the username exists.
    bool insert(const Person& p) {
        if (findNode(p.username) != nullptr) return false;   // duplicate

        Node* node = new Node(p);
        int idx = indexFor(p.username);
        node->nextInBucket = buckets[idx];       // put at the FRONT of the chain: O(1)
        buckets[idx] = node;

        if (lastInserted == nullptr) firstInserted = node;   // first ever node
        else lastInserted->nextInserted = node;
        lastInserted = node;

        count++;
        return true;
    }

    // Returns a pointer to the person, or nullptr if there is no such username.
    Person* find(const std::string& username) {
        Node* n = findNode(username);
        return n ? &n->person : nullptr;
    }
    const Person* find(const std::string& username) const {
        Node* n = findNode(username);
        return n ? &n->person : nullptr;
    }

    // Removes a person. Returns false if the username is not there.
    bool remove(const std::string& username) {
        int idx = indexFor(username);

        // 1. unlink from the bucket chain
        Node* prev = nullptr;
        Node* cur = buckets[idx];
        while (cur != nullptr && cur->person.username != username) {
            prev = cur;
            cur = cur->nextInBucket;
        }
        if (cur == nullptr) return false;
        if (prev == nullptr) buckets[idx] = cur->nextInBucket;
        else prev->nextInBucket = cur->nextInBucket;

        // 2. unlink from the insertion-order list
        Node* p2 = nullptr;
        Node* c2 = firstInserted;
        while (c2 != cur) { p2 = c2; c2 = c2->nextInserted; }
        if (p2 == nullptr) firstInserted = cur->nextInserted;
        else p2->nextInserted = cur->nextInserted;
        if (lastInserted == cur) lastInserted = p2;

        delete cur;
        count--;
        return true;
    }

    int size() const { return count; }

    // Which bucket does this name belong to? (used to demonstrate collisions)
    int bucketOf(const std::string& username) const { return indexFor(username); }

    // Visit every person in FILE ORDER:   table.forEach([](Person& p){ ... });
    template <typename Func>
    void forEach(Func f) {
        for (Node* cur = firstInserted; cur != nullptr; cur = cur->nextInserted) f(cur->person);
    }
    template <typename Func>
    void forEach(Func f) const {
        for (Node* cur = firstInserted; cur != nullptr; cur = cur->nextInserted) f(cur->person);
    }

    // Draws the buckets, handy for the viva: "here is a collision".
    void printBuckets() const {
        for (int i = 0; i < tableSize; i++) {
            std::cout << "  [" << i << "]";
            if (i < 10) std::cout << ' ';
            std::cout << "-> ";
            if (buckets[i] == nullptr) std::cout << "(empty)";
            for (Node* cur = buckets[i]; cur != nullptr; cur = cur->nextInBucket) {
                std::cout << cur->person.username;
                if (cur->nextInBucket != nullptr) std::cout << " -> ";
            }
            std::cout << "\n";
        }
    }
};