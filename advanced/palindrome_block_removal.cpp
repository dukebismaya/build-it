// Read one line of up to 300 bytes. A move deletes a nonempty contiguous
// palindrome; the remaining pieces join. Print the fewest moves to empty it.
// Interval DP uses O(n^3) time and O(n^2) space.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::string line;
    if (!std::getline(std::cin, line) || line.size() > 300) return 1;
    int n = static_cast<int>(line.size());
    std::vector<std::vector<int>> moves(n + 1, std::vector<int>(n + 1));
    for (int i = n - 1; i >= 0; --i) {
        for (int end = i + 1; end <= n; ++end) {
            int best = 1 + moves[i + 1][end];
            for (int k = i + 1; k < end; ++k) {
                if (line[i] != line[k]) continue;
                // Add both equal ends to the final deletion of the interior.
                // Adjacent equal ends need a deletion of their own.
                int together = std::max(1, moves[i + 1][k]);
                best = std::min(best, together + moves[k + 1][end]);
            }
            moves[i][end] = best;
        }
    }
    std::cout << moves[0][n] << '\n';
}
