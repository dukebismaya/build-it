// Read n and n-1 undirected edges on vertices 1..n. Print the tree centers
// in ascending order. Removing each layer of leaves preserves the centers.
// Time and space O(n).
#include <algorithm>
#include <iostream>
#include <queue>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1) return 1;
    std::vector<std::vector<int>> neighbors(n);
    std::vector<int> degree(n);
    for (int i = 1; i < n; ++i) {
        int u, v;
        if (!(std::cin >> u >> v) || u < 1 || u > n || v < 1 || v > n || u == v) return 1;
        --u;
        --v;
        neighbors[u].push_back(v);
        neighbors[v].push_back(u);
        ++degree[u];
        ++degree[v];
    }

    std::queue<int> leaves;
    for (int i = 0; i < n; ++i)
        if (degree[i] == 1 || n == 1) leaves.push(i);
    int remaining = n;
    while (remaining > 2) {
        int layer = static_cast<int>(leaves.size());
        if (layer == 0) return 1;
        remaining -= layer;
        for (int i = 0; i < layer; ++i) {
            int leaf = leaves.front();
            leaves.pop();
            for (int next : neighbors[leaf])
                if (--degree[next] == 1) leaves.push(next);
        }
    }
    if (static_cast<int>(leaves.size()) != remaining) return 1;
    std::vector<int> centers;
    while (!leaves.empty()) {
        centers.push_back(leaves.front() + 1);
        leaves.pop();
    }
    std::sort(centers.begin(), centers.end());
    for (std::size_t i = 0; i < centers.size(); ++i)
        std::cout << (i ? " " : "") << centers[i];
    std::cout << '\n';
}
