#include <iostream>
#include <fstream>
#include <string>

int main() {
    std::ifstream in("data/users.csv");
    if (!in) {
        std::cout << "Could not open data/users.csv\n";
        return 1;
    }
    std::string line;
    int count = 0;
    while (std::getline(in, line)) {
        std::cout << line << "\n";
        count++;
    }
    std::cout << count << " lines read\n";
    return 0;
}