// Read n daily temperatures. For each day print the number of days until
// a strictly warmer day, or zero if none follows. Time and space O(n).
#include <iostream>
#include <utility>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<int> wait(n);
    std::vector<std::pair<int, int>> pending;  // Day and temperature.
    for (int day = 0; day < n; ++day) {
        int temperature;
        if (!(std::cin >> temperature)) return 1;
        while (!pending.empty() && pending.back().second < temperature) {
            int earlier = pending.back().first;
            wait[earlier] = day - earlier;
            pending.pop_back();
        }
        pending.emplace_back(day, temperature);
    }
    for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << wait[i];
    std::cout << '\n';
}
