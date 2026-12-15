#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace lab {
inline void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
inline std::string text(const std::string& prompt) {
    std::cout << prompt << '\n';
    std::string value;
    require(bool(std::getline(std::cin, value)), "Неожиданный конец ввода");
    auto first = value.find_first_not_of(" \t\r");
    require(first != std::string::npos, "Пустая строка");
    value = value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
    require(value.size() <= 512, "Строка длиннее 512 байт");
    return value;
}
inline int number(const std::string& prompt, int low, int high) {
    const auto value = text(prompt);
    std::istringstream input(value); long long result; std::string extra;
    require(bool(input >> result) && !(input >> extra) && result >= low && result <= high,
            "Ожидается целое число от " + std::to_string(low) + " до " + std::to_string(high));
    return int(result);
}
inline std::uint32_t nextRandom(std::uint32_t& state) {
    state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state;
}
using Clock = std::chrono::steady_clock;
inline double milliseconds(Clock::time_point begin) {
    return std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
}
inline double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const auto n = values.size(); return n % 2 ? values[n/2] : (values[n/2-1] + values[n/2])/2;
}
}
