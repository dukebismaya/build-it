// Read n (1..2000) and nonnegative leaf weights (at most 10^9) in fixed order.
// Among binary trees preserving this leaf order, minimize sum(weight * depth).
// Print that cost; a single leaf has depth zero. Knuth's monotone split bounds
// reduce interval DP to O(n^2) time and space.
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1 || n > 2000) return 1;
    std::vector<long long> prefix(n + 1);
    for (int i = 0; i < n; ++i) {
        int weight;
        if (!(std::cin >> weight) || weight < 0 || weight > 1000000000) return 1;
        prefix[i + 1] = prefix[i] + weight;
    }
    std::vector<std::vector<long long>> cost(n, std::vector<long long>(n));
    std::vector<std::vector<int>> split(n, std::vector<int>(n));
    for (int i = 0; i < n; ++i) split[i][i] = i;
    for (int length = 2; length <= n; ++length) {
        for (int left = 0; left + length <= n; ++left) {
            int right = left + length - 1;
            long long best = std::numeric_limits<long long>::max();
            int upper = std::min(right - 1, split[left + 1][right]);
            for (int k = split[left][right - 1]; k <= upper; ++k) {
                long long candidate = cost[left][k] + cost[k + 1][right];
                if (candidate <= best) {
                    best = candidate;
                    split[left][right] = k;
                }
            }
            // Joining the two subtrees increases every leaf depth by one.
            cost[left][right] = best + prefix[right + 1] - prefix[left];
        }
    }
    std::cout << cost[0][n - 1] << '\n';
}
