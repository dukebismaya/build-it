// Read row and column counts (1..100 and 1..10), then seat rows using '.' for
// usable and '#' for broken. Students may not sit side by side or diagonally
// adjacent in consecutive rows. Print the maximum number who can sit.
#include <algorithm>
#include <bitset>
#include <iostream>
#include <string>
#include <vector>

int main() {
    int rows, cols;
    if (!(std::cin >> rows >> cols) || rows < 1 || rows > 100 || cols < 1 || cols > 10) return 1;
    int states = 1 << cols;
    std::vector<int> masks;
    for (int m = 0; m < states; ++m)
        if ((m & (m << 1)) == 0) masks.push_back(m);
    std::vector<std::vector<int>> compatible(states);
    for (int now : masks)
        for (int prev : masks)
            if (!(now & ((prev << 1) | (prev >> 1)))) compatible[now].push_back(prev);

    std::vector<int> best(states, -1);
    best[0] = 0;
    for (int r = 0; r < rows; ++r) {
        std::string row;
        if (!(std::cin >> row) || static_cast<int>(row.size()) != cols ||
            row.find_first_not_of(".#") != std::string::npos) return 1;
        int usable = 0;
        for (int c = 0; c < cols; ++c)
            if (row[c] == '.') usable |= 1 << c;
        std::vector<int> next(states, -1);
        for (int now : masks) {
            if (now & ~usable) continue;
            int prior = -1;
            for (int prev : compatible[now]) prior = std::max(prior, best[prev]);
            if (prior >= 0) next[now] = prior + static_cast<int>(std::bitset<10>(now).count());
        }
        best.swap(next);
    }
    std::cout << *std::max_element(best.begin(), best.end()) << '\n';
}
