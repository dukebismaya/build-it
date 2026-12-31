// Read height, width and signed 32-bit cell effects (dimensions 1..1000).
// Move right or down to the bottom-right. Print minimum starting health so
// health stays at least one after every cell, including the starting cell.
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    int h, w;
    if (!(std::cin >> h >> w) || h < 1 || w < 1 || h > 1000 || w > 1000) return 1;
    std::vector<std::vector<int>> grid(h, std::vector<int>(w));
    for (auto& row : grid)
        for (int& effect : row)
            if (!(std::cin >> effect)) return 1;
    std::vector<long long> need(w + 1, std::numeric_limits<long long>::max());
    need[w - 1] = 1;
    for (int r = h - 1; r >= 0; --r)
        for (int c = w - 1; c >= 0; --c)
            need[c] = std::max(1LL, std::min(need[c], need[c + 1]) - grid[r][c]);
    std::cout << need[0] << '\n';
}
