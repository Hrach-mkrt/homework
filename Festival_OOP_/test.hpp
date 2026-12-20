#pragma once
#include <iostream>
#include <stdexcept>

// Каждая проверка выполняется и в Release, где assert может быть отключён.
class Tests {
    int passed = 0;
    int total = 0;
public:
    void check(bool result, const char* name) {
        ++total;
        if (result) ++passed;
        std::cout << (result ? "[OK]   " : "[FAIL] ") << name << '\n';
    }

    template<class Action>
    void invalid(Action action, const char* name) {
        try {
            action();
            check(false, name);
        } catch (const std::invalid_argument&) {
            check(true, name);
        }
    }

    int finish() const {
        std::cout << "Passed " << passed << "/" << total << '\n';
        return passed == total ? 0 : 1;
    }
};
