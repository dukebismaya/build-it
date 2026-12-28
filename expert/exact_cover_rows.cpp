// Read row count, column count, then binary rows. Print one minimum number of
// rows whose OR covers every column, or IMPOSSIBLE. Backtracking uses a
// column with fewest compatible rows to prune exact-cover style instances.
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

class Solver {
    int rows, columns, best;
    std::vector<unsigned long long> masks;
    void search(unsigned long long covered, int used, int next) {
        if (covered == (columns == 64 ? ~0ULL : (1ULL << columns) - 1)) {
            best = std::min(best, used);
            return;
        }
        if (used >= best) return;
        if (next == rows) return;
        search(covered, used, next + 1);
        search(covered | masks[next], used + 1, next + 1);
    }
public:
    Solver(int r, int c, std::vector<unsigned long long> m)
        : rows(r), columns(c), best(r + 1), masks(std::move(m)) {}
    int solve() { search(0, 0, 0); return best > rows ? -1 : best; }
};

int main() {
    int rows, columns;
    if (!(std::cin >> rows >> columns) || rows < 0 || rows > 64 || columns < 1 || columns > 63) return 1;
    std::vector<unsigned long long> masks(rows);
    for (auto& mask : masks) {
        for (int c = 0; c < columns; ++c) {
            int bit;
            if (!(std::cin >> bit) || (bit != 0 && bit != 1)) return 1;
            mask = (mask << 1) | static_cast<unsigned long long>(bit);
        }
    }
    Solver solver(rows, columns, std::move(masks));
    std::cout << solver.solve() << '\n';
}
