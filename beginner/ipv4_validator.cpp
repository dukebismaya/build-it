// Read a dotted IPv4 address and print its four octets normalized, or INVALID.
// Leading zeroes are accepted, but each octet must be 0..255.
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

int main() {
    std::string text;
    if (!(std::cin >> text)) return 1;
    std::stringstream input(text);
    std::string part;
    std::vector<int> octets;
    while (std::getline(input, part, '.')) {
        if (part.empty() || part.size() > 3 || part.find_first_not_of("0123456789") != std::string::npos)
            return std::cout << "INVALID\n", 0;
        int value = std::stoi(part);
        if (value > 255) return std::cout << "INVALID\n", 0;
        octets.push_back(value);
    }
    if (octets.size() != 4) return std::cout << "INVALID\n", 0;
    for (std::size_t i = 0; i < octets.size(); ++i)
        std::cout << (i ? "." : "") << octets[i];
    std::cout << '\n';
}
