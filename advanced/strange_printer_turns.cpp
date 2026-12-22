// Read one line of at most 200 bytes. A turn prints one repeated character
// on any interval, overwriting earlier characters. Print the minimum turns.
// Equal neighboring characters can always be printed together. For m runs,
// interval dynamic programming uses O(m^3) time and O(m^2) space.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::string text;
    if (!std::getline(std::cin, text) || text.size() > 200) return 1;
    text.erase(std::unique(text.begin(), text.end()), text.end());
    int n = static_cast<int>(text.size());
    if (n == 0) {
        std::cout << "0\n";
        return 0;
    }
    std::vector<std::vector<int>> turns(n, std::vector<int>(n));
    for (int left = n - 1; left >= 0; --left) {
        turns[left][left] = 1;
        for (int right = left + 1; right < n; ++right) {
            int best = 1 + turns[left + 1][right];
            for (int k = left + 1; k <= right; ++k) {
                // Extend the turn that paints k to also paint left, then
                // restore the characters between those two positions.
                if (text[left] == text[k])
                    best = std::min(best, turns[left + 1][k - 1] + turns[k][right]);
            }
            turns[left][right] = best;
        }
    }
    std::cout << turns[0][n - 1] << '\n';
}
