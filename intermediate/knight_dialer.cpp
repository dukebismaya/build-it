// Count digit strings of length n (1..1,000,000) on a telephone keypad where
// each step is a chess knight move. Any starting digit is allowed. Print the
// count modulo 1,000,000,007. Time O(n), extra space O(1).
#include <array>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1 || n > 1000000) return 1;
    const int mod = 1000000007;
    const std::array<std::vector<int>, 10> moves{{
        {4, 6}, {6, 8}, {7, 9}, {4, 8}, {0, 3, 9}, {}, {0, 1, 7}, {2, 6}, {1, 3}, {2, 4}
    }};
    std::array<int, 10> counts;
    counts.fill(1);
    for (int length = 1; length < n; ++length) {
        std::array<int, 10> next{};
        for (int digit = 0; digit < 10; ++digit)
            for (int destination : moves[digit])
                next[destination] = (next[destination] + counts[digit]) % mod;
        counts = next;
    }
    int total = 0;
    for (int value : counts) total = (total + value) % mod;
    std::cout << total << '\n';
}
