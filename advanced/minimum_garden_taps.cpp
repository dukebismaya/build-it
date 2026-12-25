// Read garden length n (0..1000000) and n+1 nonnegative integer radii.
// Tap i covers [i-radius, i+radius]. Print the minimum taps covering [0,n],
// or -1 if impossible. Time and space O(n).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0 || n > 1000000) return 1;
    std::vector<int> reach(n + 1);
    for (int i = 0; i <= n; ++i) {
        int radius;
        if (!(std::cin >> radius) || radius < 0) return 1;
        radius = std::min(radius, n);
        int left = std::max(0, i - radius);
        reach[left] = std::max(reach[left], std::min(n, i + radius));
    }
    int covered = 0, farthest = 0, taps = 0;
    for (int x = 0; x < n; ++x) {
        farthest = std::max(farthest, reach[x]);
        if (x == covered) {
            if (farthest == x) {
                std::cout << "-1\n";
                return 0;
            }
            covered = farthest;
            ++taps;
        }
    }
    std::cout << taps << '\n';
}
