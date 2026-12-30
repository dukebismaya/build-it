// Read the circular dial on line one and the word on line two. Starting at
// index zero, pay one per rotation step or press. Print the least cost or -1.
// Two distance sweeps around a doubled dial give O(dial * word) time.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::string dial, word;
    if (!std::getline(std::cin, dial) || !std::getline(std::cin, word) ||
        dial.empty() || dial.size() > 10000 || word.size() > 10000) return 1;
    int n = static_cast<int>(dial.size());
    constexpr int unreachable = 1000000000;
    std::vector<int> cost(n, unreachable), distance(2 * n);
    cost[0] = 0;
    for (char letter : word) {
        for (int i = 0; i < 2 * n; ++i) distance[i] = cost[i % n];
        for (int i = 1; i < 2 * n; ++i)
            distance[i] = std::min(distance[i], distance[i - 1] + 1);
        for (int i = 2 * n - 2; i >= 0; --i)
            distance[i] = std::min(distance[i], distance[i + 1] + 1);
        for (int i = 0; i < n; ++i) {
            int nearest = std::min(distance[i], distance[i + n]);
            cost[i] = dial[i] == letter && nearest < unreachable ? nearest + 1 : unreachable;
        }
    }
    int answer = *std::min_element(cost.begin(), cost.end());
    std::cout << (answer == unreachable ? -1 : answer) << '\n';
}
