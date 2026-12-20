// Decode three resistor value bands: two significant digits and a multiplier.
// Enter lowercase color names. Gold and silver multipliers are supported.
// Example: yellow violet red -> 4700 ohms.
#include <algorithm>
#include <array>
#include <iostream>
#include <string>

int main() {
    const std::array<std::string, 10> colors = {"black", "brown", "red", "orange", "yellow",
                                                "green", "blue", "violet", "gray", "white"};
    auto index = [&](const std::string& color) {
        return std::find(colors.begin(), colors.end(), color) - colors.begin();
    };
    std::string first, second, multiplier;
    if (!(std::cin >> first >> second >> multiplier)) return 1;
    auto a = index(first), b = index(second), power = index(multiplier);
    if (a == 10 || b == 10) return 1;
    long long digits = 10 * a + b;
    if (multiplier == "gold") std::cout << digits / 10 << '.' << digits % 10;
    else if (multiplier == "silver") std::cout << "0." << a << b;
    else {
        if (power == 10) return 1;
        while (power-- > 0) digits *= 10;
        std::cout << digits;
    }
    std::cout << " ohms\n";
}
