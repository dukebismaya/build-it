// Read a Gregorian year, month and day. Print the weekday in UTC using
// Zeller's congruence. Invalid dates print INVALID.
#include <iostream>
#include <string>

int main() {
    int year, month, day;
    if (!(std::cin >> year >> month >> day) || year < 1 || month < 1 || month > 12 || day < 1)
        return 1;
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    const int days[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (day > days[month - 1]) return std::cout << "INVALID\n", 0;
    int m = month < 3 ? month + 12 : month;
    int y = year - (month < 3);
    int h = (day + 13 * (m + 1) / 5 + y + y / 4 - y / 100 + y / 400) % 7;
    const char* names[] = {"Saturday", "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday"};
    std::cout << names[h] << '\n';
}
