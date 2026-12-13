#pragma once
#include <iostream>
#include <stdexcept>
#include <string>
inline int checks = 0;
inline void check(bool condition, const std::string &message)
{
    ++checks;
    if (!condition)
        throw std::runtime_error(message);
}
