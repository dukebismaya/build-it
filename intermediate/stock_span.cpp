// Read n daily prices. For each day print how many consecutive days up to
// and including it had prices no higher than its price. O(n) time and space.
#include <iostream>
#include <utility>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<std::pair<long long, int>> stack;
    for (int i = 0; i < n; ++i) {
        long long price;
        if (!(std::cin >> price)) return 1;
        int span = 1;
        while (!stack.empty() && stack.back().first <= price) {
            span += stack.back().second;
            stack.pop_back();
        }
        stack.emplace_back(price, span);
        std::cout << (i ? " " : "") << span;
    }
    std::cout << '\n';
}
