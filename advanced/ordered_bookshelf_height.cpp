// Read n, shelf width, then n book (width,height) pairs in fixed order.
// Group consecutive books onto shelves. Minimize the sum of shelf heights.
// Print -1 if a book cannot fit. Time O(n^2), space O(n).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n, limit;
    if (!(std::cin >> n >> limit) || n < 0 || limit < 1) return 1;
    std::vector<int> width(n), height(n);
    for (int i = 0; i < n; ++i)
        if (!(std::cin >> width[i] >> height[i]) || width[i] < 1 || height[i] < 0) return 1;
    std::vector<long long> best(width.size() + 1);
    for (int i = 0; i < n; ++i) {
        if (width[i] > limit) { std::cout << "-1\n"; return 0; }
        best[i + 1] = best[i] + height[i];
        long long used = 0;
        int tallest = 0;
        for (int j = i; j >= 0; --j) {
            used += width[j];
            if (used > limit) break;
            tallest = std::max(tallest, height[j]);
            best[i + 1] = std::min(best[i + 1], best[j] + tallest);
        }
    }
    std::cout << best.back() << '\n';
}
