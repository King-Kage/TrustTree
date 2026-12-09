//PeopleTable.h:


#pragma once
#include <iostream>
#include <string>
#include "models.h"

//  hash: Big-O  (n = people, m = tableSize, n/m = how many people on avg each bucket holds)
//    insert  O(1) avg;   find  O(1) avg, worse o(n);   remove  O(n) worse n avg
// ============================================================================

class PeopleTable {
    struct Node {
        Person person;
        Node* nextInBucket = nullptr;   // next node in the same bucket
		Node* nextInserted = nullptr;   // fileorder listing 
        Node(const Person& p) : person(p) {}
    };

    Node** buckets;       //array of chain heads
    int tableSize;        // number of buckets
    int count;            //  number of people stored
    Node* firstInserted;  
    Node* lastInserted;   


//HASHING------------------------------
    //hash: h = 5381, then for every character: h = h * 33 + c.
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
//HASHING DONE: ----------------------------------------i couldve done both in single func but better practice to separate them for clarity



    Node* findNode(const std::string& username) const {   //nodes must be priv as i must make sure the links are kept private n cant be accessed outside    
        for (Node* cur = buckets[indexFor(username)]; cur != nullptr; cur = cur->nextInBucket) {
            if (cur->person.username == username) return cur;
        }
        return nullptr;
    }

public:
    PeopleTable(int size = 11): buckets(nullptr), tableSize(size > 0 ? size : 11), count(0),firstInserted(nullptr), lastInserted(nullptr) {
            buckets = new Node * [tableSize];
            for (int i = 0; i < tableSize; i++) buckets[i] = nullptr;
      }

    ~PeopleTable() {   //dlting every node and the 1d-array
        Node* cur = firstInserted;               // every node is on this list
        while (cur != nullptr) {
            Node* next = cur->nextInserted;
            delete cur;
            cur = next;
        }
        delete[] buckets;
    }

  //must not have 2 obj but diff add or the same as i would be implementing tree ahead n need appointing logic and etc
    PeopleTable(const PeopleTable&) = delete;  //basically banned the copy constructor
    PeopleTable& operator=(const PeopleTable&) = delete; //banned assigning 

    //add a person BUT return false (and adds nothing) if username exist
    bool insert(const Person& p) {
        if (findNode(p.username) != nullptr) return false;  

        Node* node = new Node(p);
        int idx = indexFor(p.username);
        node->nextInBucket = buckets[idx];       //put at FRONT of the chain: O(1) not at end bcoz at end it would be O(n)
        buckets[idx] = node;

        if (lastInserted == nullptr) firstInserted = node;   //first ever node
        else lastInserted->nextInserted = node;   //not first ever obv
        lastInserted = node;

        count++;
        return true;
    }

    //Returns a pointer to the person, or nullptr if there is no such username
    Person* find(const std::string& username) {
        Node* n = findNode(username);
        return n ? &n->person : nullptr;
    }
    const Person* find(const std::string& username) const {
        Node* n = findNode(username);
        return n ? &n->person : nullptr; //&n->person: n is node so we get the person from struct and return its address
    }

    //Removes a person. Returns false if the username is not there
    bool remove(const std::string& username) {
        int idx = indexFor(username);

        //1. here unlinking from the bucket itself 
        Node* prev = nullptr;
        Node* cur = buckets[idx];
        while (cur != nullptr && cur->person.username != username) {//traversing to find inside the like 1D array
            prev = cur;
            cur = cur->nextInBucket;
        }
        if (cur == nullptr) return false;
        if (prev == nullptr) buckets[idx] = cur->nextInBucket;   //checks if the v.first node in bucket was the person
        else prev->nextInBucket = cur->nextInBucket;

//since we took another pointer for our insertion order we need to removee that link from it as well

        //2. unlinking from the inserted ordered list
        Node* p2 = nullptr;
        Node* c2 = firstInserted;
        while (c2 != cur) {             //traverse from 'firstinsert' through 'nextinsert'pointer until 'curr' pointer reached
            p2 = c2; c2 = c2->nextInserted; }
      
        if (p2 == nullptr) firstInserted = cur->nextInserted;
        else p2->nextInserted = cur->nextInserted;
        if (lastInserted == cur) lastInserted = p2;

        delete cur;
        count--;
        return true;
    }

    int size() const { return count; }


    // visit every person in FILE ORDER:  whole format eg btw: 
    // people.forEach([](const Person& p) {         //this whole func    is 'Func f'
    //        std::cout << p.username << "\n";
    // });
    // =======
    // ihave to do this bcoz i made my data sets like nodes private as they should n now i dont want to change everything 
    //so this is a better n efficient n infact perfect solution
    template <typename Func>
    void forEach(Func f) {    //for modifying 
        for (Node* cur = firstInserted; cur != nullptr; cur = cur->nextInserted) f(cur->person);
    }
    template <typename Func>
    void forEach(Func f) const {
        for (Node* cur = firstInserted; cur != nullptr; cur = cur->nextInserted) f(cur->person);
    }

    
    void printBuckets() const {  //useless but yea lets see for testing
        for (int i = 0; i < tableSize; i++) {
            
            
            if (i < 10) std::cout << ' ';

            if (buckets[i] == nullptr) std::cout << "(empty)";
            for (Node* cur = buckets[i]; cur != nullptr; cur = cur->nextInBucket) {
                std::cout << cur->person.username;
                if (cur->nextInBucket != nullptr) std::cout << " -> ";
            }
            std::cout << "\n";
        }
    }
};