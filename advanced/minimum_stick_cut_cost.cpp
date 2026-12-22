// Read stick length, number of distinct cuts (0..300), then their positions.
// Each cut costs the current piece length. Print the minimum total cost over
// all cut orders. Time O(cuts^3), space O(cuts^2).
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    int length, n;
    if (!(std::cin >> length >> n) || length < 1 || n < 0 || n > 300) return 1;
    std::vector<int> position(n + 2);
    position.back() = length;
    for (int i = 1; i <= n; ++i)
        if (!(std::cin >> position[i]) || position[i] <= 0 || position[i] >= length) return 1;
    std::sort(position.begin(), position.end());
    if (std::adjacent_find(position.begin(), position.end()) != position.end()) return 1;
    std::vector<std::vector<long long>> cost(n + 2, std::vector<long long>(n + 2));
    for (int span = 2; span <= n + 1; ++span) {
        for (int left = 0; left + span <= n + 1; ++left) {
            int right = left + span;
            long long best = std::numeric_limits<long long>::max();
            for (int cut = left + 1; cut < right; ++cut)
                best = std::min(best, cost[left][cut] + cost[cut][right]);
            cost[left][right] = best + (position[right] - position[left]);
        }
    }
    std::cout << cost[0][n + 1] << '\n';
}
