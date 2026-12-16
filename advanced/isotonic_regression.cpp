// Least-squares fit of a nondecreasing sequence by pooling adjacent violators.
// Read n followed by n signed 32-bit observations. Print the fitted values.
// Example: 4 1 5 3 6 -> 1 4 4 6. Time O(n), space O(n).
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>

struct Block {
    std::int64_t sum;
    int size;

    long double mean() const {
        return static_cast<long double>(sum) / size;
    }
};

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<Block> blocks;
    for (int i = 0; i < n; ++i) {
        std::int32_t value;
        if (!(std::cin >> value)) return 1;
        Block current{value, 1};
        // A descending pair must share a fitted value, their pooled mean.
        while (!blocks.empty() && blocks.back().mean() > current.mean()) {
            current.sum += blocks.back().sum;
            current.size += blocks.back().size;
            blocks.pop_back();
        }
        blocks.push_back(current);
    }
    std::cout << std::setprecision(15);
    bool first = true;
    for (const auto& block : blocks) {
        for (int i = 0; i < block.size; ++i) {
            std::cout << (first ? "" : " ") << block.mean();
            first = false;
        }
    }
    std::cout << '\n';
}
