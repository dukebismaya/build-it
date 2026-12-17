// Read n, m and m directed edges on vertices 1..n. Print the essential edges
// of the DAG, or CYCLIC. Sorting each adjacency list by topological position
// lets earlier neighbors account for every redundant outgoing edge.
// Space O(n+m). Reachability searches take O(n(n+m)) total time.
#include <algorithm>
#include <iostream>
#include <queue>
#include <vector>

int main() {
    int n, m;
    if (!(std::cin >> n >> m) || n < 0 || m < 0) return 1;
    std::vector<std::vector<int>> graph(n);
    std::vector<int> indegree(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        if (!(std::cin >> u >> v) || u < 1 || u > n || v < 1 || v > n) return 1;
        graph[u - 1].push_back(v - 1);
        ++indegree[v - 1];
    }
    std::queue<int> ready;
    for (int i = 0; i < n; ++i)
        if (indegree[i] == 0) ready.push(i);
    std::vector<int> rank(n);
    int count = 0;
    while (!ready.empty()) {
        int u = ready.front();
        ready.pop();
        rank[u] = count++;
        for (int v : graph[u])
            if (--indegree[v] == 0) ready.push(v);
    }
    if (count < n) {
        std::cout << "CYCLIC\n";
        return 0;
    }
    std::vector<int> seen(n, -1), stack;
    for (int u = 0; u < n; ++u) {
        auto& children = graph[u];
        std::sort(children.begin(), children.end(), [&](int a, int b) { return rank[a] < rank[b]; });
        for (int child : children) {
            if (seen[child] == u) continue;
            std::cout << u + 1 << ' ' << child + 1 << '\n';
            seen[child] = u;
            stack.push_back(child);
            while (!stack.empty()) {
                int v = stack.back();
                stack.pop_back();
                for (int w : graph[v]) {
                    if (seen[w] == u) continue;
                    seen[w] = u;
                    stack.push_back(w);
                }
            }
        }
    }
}
