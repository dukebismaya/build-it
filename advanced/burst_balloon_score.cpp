// Read n (0..500) and n balloon values (0..100000). Bursting a balloon earns
// left * value * right using its current neighbors, with 1 at either boundary.
// Print the largest achievable total. Time O(n^3), space O(n^2).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0 || n > 500) return 1;
    std::vector<long long> value(n + 2, 1);
    for (int i = 1; i <= n; ++i)
        if (!(std::cin >> value[i]) || value[i] < 0 || value[i] > 100000) return 1;
    std::vector<std::vector<long long>> best(n + 2, std::vector<long long>(n + 2));
    for (int span = 2; span <= n + 1; ++span) {
        for (int left = 0; left + span <= n + 1; ++left) {
            int right = left + span;
            // Choose the last balloon burst between the two surviving boundaries.
            for (int k = left + 1; k < right; ++k) {
                long long score = best[left][k] + best[k][right] + value[left] * value[k] * value[right];
                best[left][right] = std::max(best[left][right], score);
            }
        }
    }
    std::cout << best[0][n + 1] << '\n';
}
