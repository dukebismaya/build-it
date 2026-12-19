// Read n nonnegative 32-bit file sizes. Merging two files costs their total size.
// Print the minimum cumulative cost, or OVERFLOW if it exceeds 64 unsigned bits.
// Repeatedly merging the two smallest files takes O(n log n) time and O(n) space.
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    using Size = std::uint64_t;
    std::priority_queue<Size, std::vector<Size>, std::greater<Size>> files;
    for (int i = 0; i < n; ++i) {
        std::int32_t size;
        if (!(std::cin >> size) || size < 0) return 1;
        files.push(size);
    }
    Size cost = 0;
    while (files.size() > 1) {
        Size a = files.top();
        files.pop();
        Size merged = a + files.top();
        files.pop();
        if (cost > std::numeric_limits<Size>::max() - merged) {
            std::cout << "OVERFLOW\n";
            return 0;
        }
        cost += merged;
        files.push(merged);
    }
    std::cout << cost << '\n';
}
