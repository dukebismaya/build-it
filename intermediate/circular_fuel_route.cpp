// Read n stations in route order, each with fuel supplied and fuel needed to
// reach the next station (nonnegative 32-bit integers). Starting empty, print
// the first feasible 1-based starting station, or -1. O(n) time, O(1) space.
#include <cstdint>
#include <iostream>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1) return 1;
    std::int64_t total = 0, tank = 0;
    int start = 0;
    for (int i = 0; i < n; ++i) {
        std::int32_t supply, cost;
        if (!(std::cin >> supply >> cost) || supply < 0 || cost < 0) return 1;
        std::int64_t net = supply - cost;
        total += net;
        tank += net;
        if (tank < 0) {
            // Any later start in this failed stretch would arrive with no more fuel.
            start = i + 1;
            tank = 0;
        }
    }
    std::cout << (total < 0 ? -1 : start + 1) << '\n';
}
