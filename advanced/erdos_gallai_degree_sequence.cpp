// Read n followed by n integer degrees. Print YES if a simple undirected graph
// has exactly these degrees, otherwise NO. Erdos-Gallai takes O(n log n)
// here using sorted prefix sums and a binary search per inequality.
#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<int> degree(n);
    bool valid = true;
    for (int& d : degree) {
        if (!(std::cin >> d)) return 1;
        if (d < 0 || d >= n) valid = false;
    }
    std::sort(degree.begin(), degree.end(), std::greater<int>());
    std::vector<long long> prefix(degree.size() + 1);
    for (int i = 0; i < n; ++i) prefix[i + 1] = prefix[i] + degree[i];
    valid = valid && prefix.back() % 2 == 0;
    for (long long k = 1; valid && k <= n; ++k) {
        auto split = std::lower_bound(degree.begin() + k, degree.end(), k, std::greater<long long>());
        auto p = split - degree.begin();
        // The first k vertices can use k(k-1) internal degree contributions.
        long long capacity = k * (k - 1) + k * (p - k) + prefix.back() - prefix[p];
        valid = prefix[k] <= capacity;
    }
    std::cout << (valid ? "YES" : "NO") << '\n';
}
