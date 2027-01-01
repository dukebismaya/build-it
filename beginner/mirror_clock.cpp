// Read hour (1..12) and minute (0..59) on an analog clock.
// Print the time shown by its reflection in a vertical mirror.
#include <iomanip>
#include <iostream>

int main() {
    int hour, minute;
    if (!(std::cin >> hour >> minute) || hour < 1 || hour > 12 || minute < 0 || minute > 59)
        return 1;
    int reflected = (720 - (hour % 12 * 60 + minute)) % 720;
    int h = reflected / 60;
    std::cout << (h == 0 ? 12 : h) << ':' << std::setfill('0') << std::setw(2)
              << reflected % 60 << '\n';
}
