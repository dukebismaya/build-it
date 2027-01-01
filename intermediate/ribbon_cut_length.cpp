// Read ribbon count, desired piece count, and nonnegative integer lengths.
// Print the longest equal integer piece length yielding at least that many
// pieces, or zero if impossible. Binary search costs O(n log(max length+1)).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n;
    long long desired;
    if (!(std::cin >> n >> desired) || n < 0 || desired < 1) return 1;
    std::vector<int> lengths(n);
    long long low = 0, high = 0;
    for (int& length : lengths) {
        if (!(std::cin >> length) || length < 0) return 1;
        high = std::max(high, static_cast<long long>(length));
    }
    while (low < high) {
        long long mid = low + (high - low + 1) / 2;
        long long pieces = 0;
        for (int length : lengths) pieces += length / mid;
        if (pieces >= desired) low = mid;
        else high = mid - 1;
    }
    std::cout << low << '\n';
}
