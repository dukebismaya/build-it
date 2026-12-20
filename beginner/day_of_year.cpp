// Read a Gregorian date as year month day. Print its 1-based day of the year.
// Example: 2024 3 1 -> 61. Invalid dates produce INVALID.
#include <iostream>

int main() {
    int year, month, day;
    if (!(std::cin >> year >> month >> day)) return 1;
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    const int days[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > days[month - 1]) {
        std::cout << "INVALID\n";
        return 0;
    }
    for (int i = 0; i < month - 1; ++i) day += days[i];
    std::cout << day << '\n';
}
