// Read arrival time, first departure and service interval, in whole minutes.
// Departures repeat indefinitely from the first departure. Print minutes to
// wait; arriving exactly at a departure gives zero. Example: 12 5 6 -> 5.
#include <iostream>

int main() {
    long long arrival, first, interval;
    if (!(std::cin >> arrival >> first >> interval) || arrival < 0 || first < 0 || interval <= 0)
        return 1;
    long long wait;
    if (arrival <= first) wait = first - arrival;
    else {
        long long elapsed = (arrival - first) % interval;
        wait = elapsed == 0 ? 0 : interval - elapsed;
    }
    std::cout << wait << '\n';
}
