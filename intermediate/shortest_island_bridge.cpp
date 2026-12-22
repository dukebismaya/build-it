// Read rows, columns and a binary grid containing exactly two 4-connected
// islands (1 = land). Print the fewest water cells needed to join the islands.
// Label components, then expand from every cell of the first island together.
// Time and space O(rows * columns).
#include <iostream>
#include <queue>
#include <string>
#include <utility>
#include <vector>

int main() {
    int rows, cols;
    if (!(std::cin >> rows >> cols) || rows < 1 || cols < 1) return 1;
    std::vector<std::string> grid(rows);
    for (auto& line : grid)
        if (!(std::cin >> line) || line.size() != static_cast<std::size_t>(cols) ||
            line.find_first_not_of("01") != std::string::npos) return 1;
    using Cell = std::pair<int, int>;
    auto neighbors = [&](int r, int c, auto visit) {
        if (r > 0) visit(r - 1, c);
        if (c > 0) visit(r, c - 1);
        if (r + 1 < rows) visit(r + 1, c);
        if (c + 1 < cols) visit(r, c + 1);
    };
    std::queue<Cell> frontier;
    int islands = 0;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (grid[r][c] != '1') continue;
            if (++islands > 2) return 1;
            const char label = islands == 1 ? 'A' : 'B';
            std::queue<Cell> component;
            component.emplace(r, c);
            grid[r][c] = label;
            while (!component.empty()) {
                auto [y, x] = component.front();
                component.pop();
                if (label == 'A') frontier.emplace(y, x);
                neighbors(y, x, [&](int ny, int nx) {
                    if (grid[ny][nx] == '1') {
                        grid[ny][nx] = label;
                        component.emplace(ny, nx);
                    }
                });
            }
        }
    }
    if (islands != 2) return 1;
    for (long long water = 0; !frontier.empty(); ++water) {
        for (auto layer = frontier.size(); layer > 0; --layer) {
            auto [r, c] = frontier.front();
            frontier.pop();
            bool reached = false;
            neighbors(r, c, [&](int y, int x) {
                if (grid[y][x] == 'B') reached = true;
                if (grid[y][x] == '0') {
                    grid[y][x] = 'A';
                    frontier.emplace(y, x);
                }
            });
            if (reached) {
                std::cout << water << '\n';
                return 0;
            }
        }
    }
}
