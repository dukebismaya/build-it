// Read n, k (1 <= k <= n), and n nonnegative 32-bit page counts.
// Split the books, in order, into k nonempty groups. Print the smallest
// possible maximum group total. O(n log(total+1)) time and O(n) space.
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n, k;
    if (!(std::cin >> n >> k) || k < 1 || n < k) return 1;
    std::vector<int> pages(n);
    long long low = 0, high = 0;
    for (int& p : pages) {
        if (!(std::cin >> p) || p < 0) return 1;
        low = std::max(low, static_cast<long long>(p));
        high += p;
    }
    while (low < high) {
        long long limit = low + (high - low) / 2;
        long long load = 0;
        int groups = 1;
        for (int p : pages) {
            if (load + p > limit) {
                ++groups;
                load = 0;
            }
            load += p;
        }
        // Any feasible group can be subdivided to reach exactly k groups.
        if (groups <= k) high = limit;
        else low = limit + 1;
    }
    std::cout << low << '\n';
}
