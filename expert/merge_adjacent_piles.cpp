// Read n (1..200), k (2..200), and n nonnegative pile sizes. One move merges
// exactly k adjacent piles and costs their combined size. Print the minimum
// cost to form one pile, or -1. Interval DP uses O(n^3) time and O(n^2) space.
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    int n, k;
    if (!(std::cin >> n >> k) || n < 1 || n > 200 || k < 2 || k > 200) return 1;
    std::vector<long long> prefix(n + 1);
    for (int i = 0; i < n; ++i) {
        int pile;
        if (!(std::cin >> pile) || pile < 0) return 1;
        prefix[i + 1] = prefix[i] + pile;
    }
    if ((n - 1) % (k - 1)) { std::cout << "-1\n"; return 0; }
    std::vector<std::vector<long long>> cost(n, std::vector<long long>(n));
    for (int length = k; length <= n; ++length) {
        for (int left = 0; left + length <= n; ++left) {
            int right = left + length - 1;
            long long best = std::numeric_limits<long long>::max();
            // The left group must reduce to a single pile.
            for (int split = left; split < right; split += k - 1)
                best = std::min(best, cost[left][split] + cost[split + 1][right]);
            if ((length - 1) % (k - 1) == 0) best += prefix[right + 1] - prefix[left];
            cost[left][right] = best;
        }
    }
    std::cout << cost[0][n - 1] << '\n';
}
