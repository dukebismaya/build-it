// Read n, a positive target, and n signed 32-bit integers. Print the shortest
// contiguous length with sum at least target, or -1. Time and space O(n).
#include <algorithm>
#include <deque>
#include <iostream>
#include <utility>

int main() {
    int n;
    long long target;
    if (!(std::cin >> n >> target) || n < 0 || target <= 0) return 1;
    std::deque<std::pair<long long, int>> prefixes{{0, 0}};
    long long sum = 0;
    int best = -1;
    for (int i = 0; i < n; ++i) {
        int value;
        if (!(std::cin >> value)) return 1;
        sum += value;
        while (!prefixes.empty() && sum - prefixes.front().first >= target) {
            int length = i + 1 - prefixes.front().second;
            best = best < 0 ? length : std::min(best, length);
            prefixes.pop_front();
        }
        // A later prefix with a smaller sum dominates an earlier candidate.
        while (!prefixes.empty() && prefixes.back().first >= sum) prefixes.pop_back();
        prefixes.emplace_back(sum, i + 1);
    }
    std::cout << best << '\n';
}
