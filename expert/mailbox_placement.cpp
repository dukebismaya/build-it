// Read n, k (1 <= k <= n <= 300), then n integer house coordinates.
// Place k mailboxes to minimize total distance to the nearest mailbox.
// A contiguous sorted group is best served at its median. Time O(k*n^2).
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    int n, k;
    if (!(std::cin >> n >> k) || k < 1 || k > n || n > 300) return 1;
    std::vector<int> house(n);
    for (int& x : house)
        if (!(std::cin >> x)) return 1;
    std::sort(house.begin(), house.end());
    std::vector<std::vector<long long>> cost(n, std::vector<long long>(n));
    for (int len = 2; len <= n; ++len) {
        for (int left = 0; left + len <= n; ++left) {
            int right = left + len - 1;
            cost[left][right] = cost[left + 1][right - 1] +
                static_cast<long long>(house[right]) - house[left];
        }
    }
    constexpr long long infinity = std::numeric_limits<long long>::max() / 2;
    std::vector<long long> best(n + 1, infinity);
    best[0] = 0;
    for (int boxes = 1; boxes <= k; ++boxes) {
        std::vector<long long> next(n + 1, infinity);
        for (int end = boxes; end <= n; ++end)
            for (int start = boxes - 1; start < end; ++start)
                next[end] = std::min(next[end], best[start] + cost[start][end - 1]);
        best.swap(next);
    }
    std::cout << best[n] << '\n';
}
