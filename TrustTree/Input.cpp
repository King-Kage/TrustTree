#include "input.h"
#include <iostream>
#include "parsing.h"

bool readLine(const std::string& prompt, std::string& out) {   //gives out a prompt then reads a line IF getline issue then return false
    std::cout << prompt;
    if (!std::getline(std::cin, out)) return false;   //input ended: tell error instead of infinte loop
    return true;
}

int readMenuChoice(int maxChoice) {
    std::string line;
    if (!readLine("Choose an option: ", line)) return -1;  //if theres error return will be -1 

    int choice = 0;
    //parseAmount already rejects blanks, letters, negatives, 0 and big numbers
    if (!parseAmount(line, choice) || choice > maxChoice) {
        std::cout << "Please type a number from 1 to " << maxChoice << ".\n";
        return 0;
    }
    return choice;
}