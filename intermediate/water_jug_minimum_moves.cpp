// Read two nonnegative jug capacities and a target. Starting with empty jugs,
// find the fewest fills, empties, or pours to get the target in either jug.
// Print -1 if impossible. BFS visits only reachable boundary states.
#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <queue>
#include <set>
#include <utility>

int main() {
    int a, b, target;
    if (!(std::cin >> a >> b >> target) || a < 0 || b < 0 || target < 0) return 1;
    if (target == 0) {
        std::cout << "0\n";
        return 0;
    }
    if (target > std::max(a, b) || target % std::gcd(a, b) != 0) {
        std::cout << "-1\n";
        return 0;
    }
    using State = std::pair<int, int>;
    std::queue<std::pair<State, long long>> queue;
    std::set<State> visited{{0, 0}};
    queue.push({{0, 0}, 0});
    while (!queue.empty()) {
        auto [jugs, moves] = queue.front();
        queue.pop();
        auto [x, y] = jugs;
        if (x == target || y == target) {
            std::cout << moves << '\n';
            return 0;
        }
        int toB = std::min(x, b - y), toA = std::min(y, a - x);
        std::array<State, 6> next{{{a, y}, {x, b}, {0, y}, {x, 0},
                                   {x - toB, y + toB}, {x + toA, y - toA}}};
        for (State state : next)
            if (visited.insert(state).second) queue.push({state, moves + 1});
    }
}
