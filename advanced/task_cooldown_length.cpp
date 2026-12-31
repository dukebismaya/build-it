// Read n, cooldown, then n task labels. Tasks take one slot and equal labels
// need at least cooldown intervening slots. Reorder freely. Print minimum
// elapsed slots including idle time.
#include <algorithm>
#include <iostream>
#include <map>
#include <string>

int main() {
    int n, cooldown;
    if (!(std::cin >> n >> cooldown) || n < 0 || cooldown < 0) return 1;
    std::map<std::string, int> counts;
    int peak = 0;
    for (int i = 0; i < n; ++i) {
        std::string label;
        if (!(std::cin >> label)) return 1;
        peak = std::max(peak, ++counts[label]);
    }
    int tied = 0;
    for (const auto& entry : counts) tied += entry.second == peak;
    // The most frequent labels force peak-1 full blocks plus a final tail.
    long long blocks = (peak - 1LL) * (cooldown + 1LL) + tied;
    std::cout << std::max<long long>(n, blocks) << '\n';
}
