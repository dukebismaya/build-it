// Read customer count, open checkout count, and service durations.
// In arrival order assign each customer to the earliest available checkout.
// Print the time when the final checkout finishes.
#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <vector>

int main() {
    int n, lanes;
    if (!(std::cin >> n >> lanes) || n < 0 || lanes < 1) return 1;
    std::priority_queue<long long, std::vector<long long>, std::greater<long long>> freeAt;
    for (int i = 0; i < std::min(n, lanes); ++i) freeAt.push(0);
    long long finish = 0;
    for (int i = 0; i < n; ++i) {
        int duration;
        if (!(std::cin >> duration) || duration < 0) return 1;
        long long end = freeAt.top() + duration;
        freeAt.pop();
        freeAt.push(end);
        finish = std::max(finish, end);
    }
    std::cout << finish << '\n';
}
