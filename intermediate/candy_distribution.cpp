// Read n and n integer ratings. Give each child at least one candy, and
// more than either adjacent child with a lower rating. Print the minimum sum.
// Time and space O(n).
#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<int> ratings(n), candy(n, 1);
    for (int& rating : ratings)
        if (!(std::cin >> rating)) return 1;
    for (int i = 1; i < n; ++i)
        if (ratings[i] > ratings[i - 1]) candy[i] = candy[i - 1] + 1;
    for (int i = n - 2; i >= 0; --i)
        if (ratings[i] > ratings[i + 1]) candy[i] = std::max(candy[i], candy[i + 1] + 1);
    std::cout << std::accumulate(candy.begin(), candy.end(), 0LL) << '\n';
}
