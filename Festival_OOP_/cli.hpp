#pragma once
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

// Единый формат запуска для четырёх самостоятельных программ.
class Input {
    std::istream& source;
public:
    explicit Input(std::istream& in) : source(in) {}

    std::string word() {
        std::string value;
        if (!(source >> value)) throw std::invalid_argument("Missing field");
        return value;
    }

    int number(int low, int high) {
        std::istringstream token(word());
        int value;
        if (!(token >> value) || !token.eof() || value < low || value > high)
            throw std::invalid_argument("Invalid integer or value outside range");
        return value;
    }

    void finish() {
        std::string extra;
        if (source >> extra) throw std::invalid_argument("Unexpected data at end");
    }
};

inline int runExample(int argc, char** argv, const char* example, void (*solve)(Input&)) {
    try {
        if (argc > 2) throw std::invalid_argument("Usage: program [input.txt]");
        std::istringstream demo(example);
        std::ifstream file;
        if (argc == 2) {
            file.open(argv[1]);
            if (!file) throw std::invalid_argument("Cannot open input file");
        }
        std::istream& stream = argc == 2 ? static_cast<std::istream&>(file) : demo;
        Input input(stream);
        solve(input);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
