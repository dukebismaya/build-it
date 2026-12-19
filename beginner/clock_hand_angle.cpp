// Read a 24-hour clock's hour and minute. Print the smaller angle in degrees.
// Example: 3 30 -> 75.0
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>

int main() {
    int hour, minute;
    if (!(std::cin >> hour >> minute) || hour < 0 || hour >= 24 || minute < 0 || minute >= 60)
        return 1;

    // In half-degrees the hour hand moves one unit per minute.
    int difference = std::abs(60 * (hour % 12) + minute - 12 * minute);
    std::cout << std::fixed << std::setprecision(1)
              << std::min(difference, 720 - difference) / 2.0 << '\n';
}
