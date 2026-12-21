// Read stop count, starting floor, then the requested floors in travel order.
// Floors are signed 32-bit integers. Print total floors traveled, including
// movement below ground level. Example: 3 0 5 -2 1 -> 15.
#include <cstdint>
#include <cstdlib>
#include <iostream>

int main() {
    int n;
    std::int32_t floor;
    if (!(std::cin >> n >> floor) || n < 0) return 1;
    long long distance = 0;
    for (int i = 0; i < n; ++i) {
        std::int32_t next;
        if (!(std::cin >> next)) return 1;
        distance += std::abs(static_cast<long long>(next) - floor);
        floor = next;
    }
    std::cout << distance << '\n';
}
