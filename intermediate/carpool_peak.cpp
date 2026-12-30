// Read n trips as passenger count, pickup, dropoff. Print peak occupancy.
// At a shared stop passengers can leave before others board.
#include <algorithm>
#include <iostream>
#include <map>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::map<int, long long> changes;
    for (int i = 0; i < n; ++i) {
        int count, pickup, dropoff;
        if (!(std::cin >> count >> pickup >> dropoff) || count < 0 || pickup >= dropoff) return 1;
        changes[pickup] += count;
        changes[dropoff] -= count;
    }
    long long peak = 0, onboard = 0;
    for (const auto& stop : changes) {
        onboard += stop.second;
        peak = std::max(peak, onboard);
    }
    std::cout << peak << '\n';
}
