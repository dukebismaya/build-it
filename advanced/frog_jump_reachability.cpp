// Read n strictly increasing nonnegative 32-bit stone positions starting at 0.
// A frog first jumps one unit, then changes the previous jump length by at most
// one, always moving forward. Print YES if it can land on the final stone.
#include <iostream>
#include <map>
#include <set>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1) return 1;
    std::vector<int> position(n);
    std::map<long long, int> index;
    for (int i = 0; i < n; ++i) {
        if (!(std::cin >> position[i]) || (i == 0 && position[i] != 0) ||
            (i > 0 && position[i] <= position[i - 1])) return 1;
        index[position[i]] = i;
    }
    std::vector<std::set<long long>> jumps(n);
    jumps[0].insert(0);
    for (int i = 0; i < n; ++i) {
        for (long long last : jumps[i]) {
            for (long long length = last - 1; length <= last + 1; ++length) {
                if (length <= 0) continue;
                auto next = index.find(position[i] + length);
                if (next != index.end()) jumps[next->second].insert(length);
            }
        }
    }
    std::cout << (jumps.back().empty() ? "NO" : "YES") << '\n';
}
