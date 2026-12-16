// Read the first 12 digits of an ISBN-13 and print the completed number.
// Example: 978030640615 -> 9780306406157
#include <iostream>
#include <string>

int main() {
    std::string prefix;
    if (!(std::cin >> prefix) || prefix.size() != 12 ||
        prefix.find_first_not_of("0123456789") != std::string::npos ||
        (prefix.substr(0, 3) != "978" && prefix.substr(0, 3) != "979")) {
        std::cerr << "Enter 12 digits beginning with 978 or 979.\n";
        return 1;
    }
    int sum = 0;
    for (std::size_t i = 0; i < prefix.size(); ++i) {
        sum += (prefix[i] - '0') * (i % 2 == 0 ? 1 : 3);
    }
    std::cout << prefix << (10 - sum % 10) % 10 << '\n';
}
