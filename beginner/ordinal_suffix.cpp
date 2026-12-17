// Read a nonnegative decimal integer and print its English numeric ordinal.
// Example: 112 -> 112th. Reading digits as text supports arbitrarily long input.
#include <iostream>
#include <string>

int main() {
    std::string digits;
    if (!(std::cin >> digits) || digits.find_first_not_of("0123456789") != std::string::npos)
        return 1;

    const char* suffix = "th";
    bool teens = digits.size() >= 2 && digits[digits.size() - 2] == '1';
    if (!teens) {
        if (digits.back() == '1') suffix = "st";
        if (digits.back() == '2') suffix = "nd";
        if (digits.back() == '3') suffix = "rd";
    }
    std::cout << digits << suffix << '\n';
}
