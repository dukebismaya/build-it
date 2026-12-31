// Read n integers. Print the longest contiguous length whose comparisons
// strictly alternate between rising and falling. Time O(n), extra space O(1).
#include <algorithm>
#include <iostream>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    int previous = 0, lastSign = 0, length = 0, best = 0;
    for (int i = 0; i < n; ++i) {
        int value;
        if (!(std::cin >> value)) return 1;
        int sign = i == 0 ? 0 : (value > previous) - (value < previous);
        if (sign == 0) length = 1;
        else if (sign == -lastSign) ++length;
        else length = 2;
        best = std::max(best, length);
        previous = value;
        lastSign = sign;
    }
    std::cout << best << '\n';
}
