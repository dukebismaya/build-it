// Read n buildings (left, right, height), then print skyline changes as x height.
// Buildings cover [left, right). Process all edges at one x before emitting a point.
// Time O(n log n), space O(n).
#include <algorithm>
#include <iostream>
#include <set>
#include <utility>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<std::pair<long long, long long>> edges;
    for (int i = 0; i < n; ++i) {
        long long left, right, height;
        if (!(std::cin >> left >> right >> height) || left >= right || height <= 0) return 1;
        edges.emplace_back(left, height);
        edges.emplace_back(right, -height);
    }
    std::sort(edges.begin(), edges.end());
    std::multiset<long long> active{0};  // Ground level is always present.
    long long previous = 0;
    for (std::size_t i = 0; i < edges.size();) {
        const auto x = edges[i].first;
        do {
            const auto change = edges[i++].second;
            if (change > 0) active.insert(change);
            else active.erase(active.find(-change));
        } while (i < edges.size() && edges[i].first == x);
        const auto height = *active.rbegin();
        if (height != previous) std::cout << x << ' ' << height << '\n';
        previous = height;
    }
}
