// Read n (0..100) integer box colors. Removing k consecutive boxes of one
// color earns k squared points. Gaps close after each move. Print the maximum.
#include <algorithm>
#include <iostream>
#include <vector>

class Solver {
    const std::vector<int>& colors;
    int n;
    std::vector<int> memo;
public:
    explicit Solver(const std::vector<int>& input)
        : colors(input), n(static_cast<int>(input.size())), memo(n * n * n, -1) {}

    // extra counts matching boxes carried immediately to the right.
    int score(int left, int right, int extra) {
        if (left > right) return 0;
        while (right > left && colors[right] == colors[right - 1]) {
            --right;
            ++extra;
        }
        int& best = memo[(left * n + right) * n + extra];
        if (best >= 0) return best;
        best = score(left, right - 1, 0) + (extra + 1) * (extra + 1);
        for (int i = left; i < right; ++i)
            if (colors[i] == colors[right])
                best = std::max(best, score(i + 1, right - 1, 0) + score(left, i, extra + 1));
        return best;
    }
};

int main() {
    int n;
    if (!(std::cin >> n) || n < 0 || n > 100) return 1;
    std::vector<int> colors(n);
    for (int& color : colors)
        if (!(std::cin >> color)) return 1;
    Solver solver(colors);
    std::cout << solver.score(0, n - 1, 0) << '\n';
}
