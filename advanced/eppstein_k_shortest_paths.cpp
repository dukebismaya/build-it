/*
 * ============================================================
 *       Eppstein's K Shortest Paths Algorithm (Persistent Heap)
 * ============================================================
 *
 * Description:
 *   David Eppstein's 1998 algorithm ("Finding the k Shortest Paths",
 *   SIAM J. Comput.) finds the K shortest s-t walks in a directed
 *   weighted graph in O(E + V log V + K log K) time:
 *
 *     1. Run Dijkstra backwards from target T on the reversed graph
 *        to compute shortest-path distances `dist[u]` to T and a
 *        shortest-path arborescence tree T_0 rooted at T.
 *     2. For every non-tree edge e = (u -> v, w) with dist[v] < INF,
 *        define its SIDETRACK penalty (extra length incurred by
 *        detouring across e):
 *          delta(e) = w + dist[v] - dist[u] >= 0.
 *     3. For each vertex u, its valid sidetracks are all non-tree
 *        edges out of u OR out of any ancestor of u in T_0. We store
 *        these in a PERSISTENT Leftist Heap `H[u]` built top-down
 *        along T_0: `H[u] = merge(H[tree_next[u]], local_heap(u))`.
 *     4. Any s-t walk corresponds 1-to-1 with a sequence of sidetrack
 *        edges; a priority queue explores the implicit binary heap
 *        DAG of sidetrack extensions in O(K log K) time!
 *
 * Complexity:
 *   Time:  O(E + V log V + K log K)
 *   Space: O(E + V log V + K)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <queue>
#include <climits>
#include <random>
#include <algorithm>

namespace eppstein_ksp {

    struct Edge { int u, v; long long w; int id; };

    class EppsteinKShortest {
        struct HeapNode {
            long long delta;
            int to;
            int rank = 1;
            int left = 0, right = 0;
        };

        std::vector<HeapNode> pool_{{0, -1, 0, 0, 0}}; // index 0 = null sentinel

        int clone_node(int x) {
            pool_.push_back(pool_[x]);
            return static_cast<int>(pool_.size()) - 1;
        }

        int new_node(long long delta, int to) {
            pool_.push_back({delta, to, 1, 0, 0});
            return static_cast<int>(pool_.size()) - 1;
        }

        int merge_persistent(int a, int b) {
            if (!a) return b;
            if (!b) return a;
            if (pool_[b].delta < pool_[a].delta) std::swap(a, b);
            int u = clone_node(a);
            int r = merge_persistent(pool_[u].right, b);
            pool_[u].right = r;
            if (pool_[pool_[u].left].rank < pool_[pool_[u].right].rank)
                std::swap(pool_[u].left, pool_[u].right);
            pool_[u].rank = pool_[pool_[u].right].rank + 1;
            return u;
        }

    public:
        std::vector<long long> solve(int n, const std::vector<Edge>& edges, int s, int t, int K) {
            const long long INF = LLONG_MAX / 4;
            std::vector<std::vector<Edge>> adj(n), rev(n);
            for (const auto& e : edges) {
                adj[e.u].push_back(e);
                rev[e.v].push_back(e);
            }

            // 1. Reverse Dijkstra from t
            std::vector<long long> dist(n, INF);
            std::vector<int> tree_edge(n, -1), tree_next(n, -1);
            using P = std::pair<long long, int>;
            std::priority_queue<P, std::vector<P>, std::greater<P>> dij;
            dist[t] = 0;
            dij.push({0, t});
            std::vector<int> topo_order;

            while (!dij.empty()) {
                auto [d, u] = dij.top(); dij.pop();
                if (d != dist[u]) continue;
                topo_order.push_back(u);
                for (const auto& e : rev[u]) {
                    if (d + e.w < dist[e.u]) {
                        dist[e.u] = d + e.w;
                        tree_edge[e.u] = e.id;
                        tree_next[e.u] = u;
                        dij.push({dist[e.u], e.u});
                    }
                }
            }
            if (dist[s] >= INF) return {};

            // 2. Build persistent leftist heaps of sidetracks top-down along T_0
            std::vector<int> H(n, 0);
            for (int u : topo_order) {
                if (tree_next[u] != -1) H[u] = H[tree_next[u]];
                for (const auto& e : adj[u]) {
                    if (e.id == tree_edge[u] || dist[e.v] >= INF) continue;
                    long long delta = e.w + dist[e.v] - dist[u];
                    H[u] = merge_persistent(H[u], new_node(delta, e.v));
                }
            }

            // 3. Best-first search over the persistent sidetrack heap DAG
            std::vector<long long> ans;
            ans.push_back(dist[s]);
            if (K == 1 || !H[s]) return ans;

            struct State {
                long long cost;
                int h_node;
                bool operator>(const State& o) const { return cost > o.cost; }
            };
            std::priority_queue<State, std::vector<State>, std::greater<State>> pq;
            pq.push({dist[s] + pool_[H[s]].delta, H[s]});

            while (!pq.empty() && static_cast<int>(ans.size()) < K) {
                auto [cost, u] = pq.top(); pq.pop();
                ans.push_back(cost);

                int l = pool_[u].left, r = pool_[u].right;
                if (l) pq.push({cost - pool_[u].delta + pool_[l].delta, l});
                if (r) pq.push({cost - pool_[u].delta + pool_[r].delta, r});

                int v = pool_[u].to;
                if (H[v]) pq.push({cost + pool_[H[v]].delta, H[v]});
            }
            return ans;
        }
    };

    // Brute-force priority-queue walk expansion for verification
    std::vector<long long> brute_k_shortest(int n, const std::vector<Edge>& edges, int s, int t, int K) {
        std::vector<std::vector<Edge>> adj(n);
        for (const auto& e : edges) adj[e.u].push_back(e);
        using P = std::pair<long long, int>;
        std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
        pq.push({0, s});
        std::vector<int> count(n, 0);
        std::vector<long long> ans;

        while (!pq.empty() && static_cast<int>(ans.size()) < K) {
            auto [d, u] = pq.top(); pq.pop();
            if (++count[u] > K) continue;
            if (u == t) ans.push_back(d);
            for (const auto& e : adj[u]) pq.push({d + e.w, e.v});
        }
        return ans;
    }

} // namespace eppstein_ksp

int main() {
    using namespace eppstein_ksp;
    std::cout << "============================================================\n";
    std::cout << "       Eppstein's K Shortest Paths Algorithm (Persistent Heap)\n";
    std::cout << "============================================================\n\n";

    std::vector<Edge> demo = {
        {0, 1, 2, 0}, {1, 3, 3, 1}, {0, 2, 4, 2},
        {2, 3, 2, 3}, {1, 2, 1, 4}, {2, 1, 2, 5}, {3, 1, 4, 6}
    };
    EppsteinKShortest solver;
    auto top10 = solver.solve(4, demo, 0, 3, 10);
    std::cout << "Top 10 shortest 0->3 walk lengths (including cycles):\n  ";
    for (long long d : top10) std::cout << d << " ";
    std::cout << "\n";

    std::mt19937 rng(2026);
    bool ok = true;
    for (int trial = 0; trial < 80 && ok; ++trial) {
        int n = 8 + rng() % 12;
        int m = 2 * n + rng() % (3 * n);
        std::vector<Edge> edges;
        for (int i = 0; i < m; ++i) {
            int u = rng() % n, v = rng() % n;
            long long w = 1 + (rng() % 50);
            edges.push_back({u, v, w, i});
        }
        int K = 25;
        EppsteinKShortest ep;
        auto got = ep.solve(n, edges, 0, n - 1, K);
        auto ref = brute_k_shortest(n, edges, 0, n - 1, K);
        if (got != ref) ok = false;
    }

    std::cout << "\nRandom directed graphs (80 trials, K=25 shortest walks) vs Dijkstra-K expansion: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
