// Read n (1..100) and an n by n grid of nonnegative 32-bit rewards, with -1
// for blocked cells. Two walkers go from top-left to bottom-right moving only
// right or down. Each visited cell pays once, even when used by both paths.
// Print the maximum total or IMPOSSIBLE. Time O(n^3), space O(n^2).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1 || n > 100) return 1;
    std::vector<std::vector<int>> grid(n, std::vector<int>(n));
    for (auto& row : grid)
        for (int& value : row)
            if (!(std::cin >> value) || value < -1) return 1;

    using Layer = std::vector<std::vector<long long>>;
    Layer previous(n, std::vector<long long>(n, -1));
    previous[0][0] = grid[0][0];
    for (int step = 1; step <= 2 * (n - 1); ++step) {
        Layer next(n, std::vector<long long>(n, -1));
        int first = std::max(0, step - n + 1), last = std::min(n - 1, step);
        for (int a = first; a <= last; ++a) {
            for (int b = first; b <= last; ++b) {
                int rewardA = grid[a][step - a], rewardB = grid[b][step - b];
                if (rewardA < 0 || rewardB < 0) continue;
                long long best = previous[a][b];
                if (a > 0) best = std::max(best, previous[a - 1][b]);
                if (b > 0) best = std::max(best, previous[a][b - 1]);
                if (a > 0 && b > 0) best = std::max(best, previous[a - 1][b - 1]);
                if (best >= 0) next[a][b] = best + rewardA + (a == b ? 0 : rewardB);
            }
        }
        previous.swap(next);
    }
    long long total = previous.back().back();
    if (total < 0) std::cout << "IMPOSSIBLE\n";
    else std::cout << total << '\n';
}
