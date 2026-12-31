// Read two equal-width decimal odometer readings (1..18 digits).
// Print the forward distance assuming less than one full revolution.
#include <iostream>
#include <string>

int main() {
    std::string before, after;
    if (!(std::cin >> before >> after) || before.size() != after.size() || before.size() > 18 ||
        before.find_first_not_of("0123456789") != std::string::npos ||
        after.find_first_not_of("0123456789") != std::string::npos) return 1;
    long long cycle = 1;
    for (std::size_t i = 0; i < before.size(); ++i) cycle *= 10;
    long long distance = std::stoll(after) - std::stoll(before);
    std::cout << (distance < 0 ? distance + cycle : distance) << '\n';
}
