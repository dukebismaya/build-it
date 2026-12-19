// Read a string of decimal digits and draw a three-row seven-segment display.
// Each digit occupies three columns, with one space between adjacent digits.
#include <array>
#include <iostream>
#include <string>

int main() {
    std::string digits;
    if (!(std::cin >> digits) || digits.find_first_not_of("0123456789") != std::string::npos)
        return 1;
    const std::array<std::array<const char*, 3>, 10> glyphs{{
        {" _ ", "| |", "|_|"}, {"   ", "  |", "  |"}, {" _ ", " _|", "|_ "},
        {" _ ", " _|", " _|"}, {"   ", "|_|", "  |"}, {" _ ", "|_ ", " _|"},
        {" _ ", "|_ ", "|_|"}, {" _ ", "  |", "  |"}, {" _ ", "|_|", "|_|"},
        {" _ ", "|_|", " _|"}
    }};
    for (int row = 0; row < 3; ++row) {
        for (std::size_t i = 0; i < digits.size(); ++i) {
            if (i > 0) std::cout << ' ';
            std::cout << glyphs[digits[i] - '0'][row];
        }
        std::cout << '\n';
    }
}
