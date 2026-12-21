// Read n and n signed 32-bit coin values. Two players alternate taking either
// end, even if all remaining coins are negative. Print the first player's
// optimal final score minus the second's. O(n^2) time and O(n) space.
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<std::int32_t> coins(n);
    for (auto& value : coins)
        if (!(std::cin >> value)) return 1;
    std::vector<long long> best(coins.begin(), coins.end());
    for (int right = 1; right < n; ++right) {
        for (int left = right - 1; left >= 0; --left) {
            // The opponent gets the optimal difference on the remaining interval.
            best[left] = std::max(coins[left] - best[left + 1], coins[right] - best[left]);
        }
    }
    std::cout << (n == 0 ? 0 : best[0]) << '\n';
}
