// Read n, the costs of 1-, 7- and 30-day passes, then n positive travel dates
// in any order. A pass includes its start date. Print the least cost covering
// every date. All inputs fit signed 32-bit integers; costs are nonnegative.
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    int n;
    std::array<int, 3> cost;
    if (!(std::cin >> n) || n < 0) return 1;
    for (int& price : cost)
        if (!(std::cin >> price) || price < 0) return 1;
    std::vector<int> dates(n);
    for (int& day : dates)
        if (!(std::cin >> day) || day < 1) return 1;
    std::sort(dates.begin(), dates.end());
    dates.erase(std::unique(dates.begin(), dates.end()), dates.end());
    const std::array<int, 3> duration{1, 7, 30};
    std::vector<long long> best(dates.size() + 1);
    for (int i = static_cast<int>(dates.size()) - 1; i >= 0; --i) {
        best[i] = std::numeric_limits<long long>::max();
        for (int p = 0; p < 3; ++p) {
            long long expiry = static_cast<long long>(dates[i]) + duration[p];
            auto next = std::lower_bound(dates.begin() + i, dates.end(), expiry);
            best[i] = std::min(best[i], cost[p] + best[next - dates.begin()]);
        }
    }
    std::cout << best[0] << '\n';
}
