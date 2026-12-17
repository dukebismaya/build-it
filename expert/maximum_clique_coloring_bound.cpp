// Read n, m and m undirected edges on vertices 1..n (n <= 64).
// Print the maximum clique size and one sorted witness. Worst-case exponential.
// Greedy coloring bounds how many more vertices a clique can contain.
#include <algorithm>
#include <bitset>
#include <iostream>
#include <vector>

using Vertices = std::bitset<64>;

class CliqueSearch {
    std::vector<Vertices> neighbors;
    std::vector<int> current, best;

    void expand(Vertices candidates) {
        std::vector<int> order, bounds;
        Vertices uncolored = candidates;
        int colors = 0;
        while (uncolored.any()) {
            ++colors;
            Vertices available = uncolored;
            for (int v = 0; v < static_cast<int>(neighbors.size()); ++v) {
                if (!available[v]) continue;
                order.push_back(v);
                bounds.push_back(colors);
                uncolored.reset(v);
                available &= ~neighbors[v];  // Same-color vertices must be independent.
            }
        }

        while (!order.empty()) {
            if (current.size() + bounds.back() <= best.size()) return;
            int v = order.back();
            order.pop_back();
            bounds.pop_back();
            current.push_back(v);
            if (current.size() > best.size()) best = current;
            expand(candidates & neighbors[v]);
            current.pop_back();
            candidates.reset(v);
        }
    }

public:
    explicit CliqueSearch(int n) : neighbors(n) {}

    void addEdge(int u, int v) {
        neighbors[u].set(v);
        neighbors[v].set(u);
    }

    std::vector<int> solve() {
        Vertices all;
        for (std::size_t v = 0; v < neighbors.size(); ++v) all.set(v);
        expand(all);
        std::sort(best.begin(), best.end());
        return best;
    }
};

int main() {
    int n, m;
    if (!(std::cin >> n >> m) || n < 0 || n > 64 || m < 0) return 1;
    CliqueSearch search(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        if (!(std::cin >> u >> v) || u < 1 || u > n || v < 1 || v > n || u == v) return 1;
        search.addEdge(u - 1, v - 1);
    }
    auto clique = search.solve();
    std::cout << clique.size() << '\n';
    for (std::size_t i = 0; i < clique.size(); ++i)
        std::cout << (i ? " " : "") << clique[i] + 1;
    std::cout << '\n';
}
