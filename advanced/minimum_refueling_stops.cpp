// Read target distance, initial fuel, station count, then (position, fuel)
// pairs in any order. Inputs are nonnegative 32-bit integers; positions must
// be within the route. One fuel unit covers one distance unit, tank unlimited.
// Print the minimum stop count or -1 if unreachable. O(n log n) time.
#include <algorithm>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

int main() {
    int target, initial, n;
    if (!(std::cin >> target >> initial >> n) || target < 0 || initial < 0 || n < 0) return 1;
    std::vector<std::pair<int, int>> stations(n);
    for (auto& [position, fuel] : stations)
        if (!(std::cin >> position >> fuel) || position < 0 || position > target || fuel < 0) return 1;
    std::sort(stations.begin(), stations.end());
    std::priority_queue<int> reachable;
    long long range = initial;
    int stops = 0;
    std::size_t i = 0;
    while (range < target) {
        while (i < stations.size() && stations[i].first <= range) {
            reachable.push(stations[i].second);
            ++i;
        }
        if (reachable.empty() || reachable.top() == 0) {
            std::cout << "-1\n";
            return 0;
        }
        range += reachable.top();
        reachable.pop();
        ++stops;
    }
    std::cout << stops << '\n';
}
