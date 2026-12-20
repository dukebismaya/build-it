// Read n and n rows of three nonnegative 32-bit costs for painting each house
// red, green, or blue. Print the minimum total with adjacent colors different.
// Time O(n), extra space O(1).
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::array<long long, 3> previous{};
    for (int house = 0; house < n; ++house) {
        std::array<long long, 3> next{};
        for (int color = 0; color < 3; ++color) {
            std::int32_t cost;
            if (!(std::cin >> cost) || cost < 0) return 1;
            next[color] = cost + std::min(previous[(color + 1) % 3], previous[(color + 2) % 3]);
        }
        previous = next;
    }
    std::cout << *std::min_element(previous.begin(), previous.end()) << '\n';
}
