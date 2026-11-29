/*
 * ============================================================
 *       Highest-Label Preflow-Push (HLPP) Max-Flow Solver
 * ============================================================
 *
 * Description:
 *   Highest-Label Preflow-Push (Cheriyan & Maheshwari 1989;
 *   Cherkassky & Goldberg 1997) is the fastest practical maximum
 *   flow algorithm, running in O(V^2 * sqrt(E)) worst-case time:
 *
 *     - Always discharges an active vertex u (excess[u] > 0) with
 *       the MAXIMUM distance label height[u].
 *     - Global Relabeling Heuristic: Periodically runs a backwards
 *       BFS from the sink T in the residual graph to reset every
 *       vertex's height[u] to its exact shortest residual distance
 *       to T.
 *     - Gap Relabeling Heuristic: Maintains `gap_count[h]`, the
 *       number of vertices at height h. Whenever `gap_count[h]`
 *       drops to 0 for 0 < h < V, no vertex with height > h can
 *       ever reach T, so all vertices with h < height[v] < V are
 *       immediately lifted to V + 1 in a single sweep!
 *
 * Complexity:
 *   Time:  O(V^2 * sqrt(E)) worst-case, near-linear in practice
 *   Space: O(V + E)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <queue>
#include <climits>
#include <random>
#include <algorithm>

namespace hlpp_flow {

    class HLPPMaxFlow {
        struct Edge {
            int to, rev;
            long long cap;
        };

        int n_;
        std::vector<std::vector<Edge>> g_;
        std::vector<long long> excess_;
        std::vector<int> height_, gap_count_;
        std::vector<std::vector<int>> buckets_;
        int max_bucket_ = 0;
        int work_ = 0;

        void push_edge(int u, Edge& e) {
            long long d = std::min(excess_[u], e.cap);
            if (d <= 0) return;
            int v = e.to;
            if (excess_[v] == 0 && height_[v] < n_) {
                buckets_[height_[v]].push_back(v);
                max_bucket_ = std::max(max_bucket_, height_[v]);
            }
            e.cap -= d;
            g_[v][e.rev].cap += d;
            excess_[u] -= d;
            excess_[v] += d;
        }

        void global_relabel(int s, int t) {
            std::fill(height_.begin(), height_.end(), n_);
            std::fill(gap_count_.begin(), gap_count_.end(), 0);
            for (auto& b : buckets_) b.clear();
            max_bucket_ = 0;

            std::queue<int> q;
            height_[t] = 0;
            q.push(t);
            while (!q.empty()) {
                int u = q.front(); q.pop();
                int nh = height_[u] + 1;
                for (const auto& e : g_[u]) {
                    const auto& back = g_[e.to][e.rev];
                    if (back.cap > 0 && e.to != s && height_[e.to] == n_) {
                        height_[e.to] = nh;
                        ++gap_count_[nh];
                        if (excess_[e.to] > 0) {
                            buckets_[nh].push_back(e.to);
                            max_bucket_ = std::max(max_bucket_, nh);
                        }
                        q.push(e.to);
                    }
                }
            }
            height_[s] = n_;
        }

        void relabel(int u) {
            ++work_;
            int old_h = height_[u];
            int min_h = n_;
            for (const auto& e : g_[u])
                if (e.cap > 0) min_h = std::min(min_h, height_[e.to] + 1);

            if (--gap_count_[old_h] == 0 && old_h < n_) {
                // Gap Heuristic: lift all vertices with old_h < height[v] < n_
                for (int v = 0; v < n_; ++v) {
                    if (height_[v] > old_h && height_[v] < n_) {
                        --gap_count_[height_[v]];
                        height_[v] = n_;
                    }
                }
                height_[u] = n_;
                return;
            }
            height_[u] = min_h;
            if (min_h < n_) {
                ++gap_count_[min_h];
                buckets_[min_h].push_back(u);
                max_bucket_ = std::max(max_bucket_, min_h);
            }
        }

        void discharge(int u) {
            for (auto& e : g_[u]) {
                if (e.cap > 0 && height_[u] == height_[e.to] + 1) {
                    push_edge(u, e);
                    if (excess_[u] == 0) return;
                }
            }
            relabel(u);
        }

    public:
        explicit HLPPMaxFlow(int n)
            : n_(n), g_(n), excess_(n, 0), height_(n, 0),
              gap_count_(n + 1, 0), buckets_(n) {}

        void add_edge(int u, int v, long long cap) {
            if (u == v) return;
            g_[u].push_back({v, static_cast<int>(g_[v].size()), cap});
            g_[v].push_back({u, static_cast<int>(g_[u].size()) - 1, 0});
        }

        long long max_flow(int s, int t) {
            global_relabel(s, t);
            excess_[s] = LLONG_MAX / 4;
            for (auto& e : g_[s]) push_edge(s, e);
            excess_[s] = 0;

            while (max_bucket_ >= 0) {
                if (buckets_[max_bucket_].empty()) {
                    --max_bucket_;
                    continue;
                }
                int u = buckets_[max_bucket_].back();
                buckets_[max_bucket_].pop_back();
                if (u == s || u == t || height_[u] != max_bucket_ || excess_[u] == 0)
                    continue;
                discharge(u);
                if (work_ > 4 * n_) {
                    work_ = 0;
                    global_relabel(s, t);
                }
            }
            return excess_[t];
        }
    };

    // Independent Edmonds-Karp BFS augmenting paths for verification
    long long edmonds_karp_ref(int n, const std::vector<std::tuple<int, int, long long>>& edges, int s, int t) {
        struct E { int to, rev; long long cap; };
        std::vector<std::vector<E>> g(n);
        for (auto [u, v, c] : edges) {
            if (u == v) continue;
            g[u].push_back({v, static_cast<int>(g[v].size()), c});
            g[v].push_back({u, static_cast<int>(g[u].size()) - 1, 0});
        }
        long long flow = 0;
        for (;;) {
            std::vector<int> pv(n, -1), pe(n, -1);
            std::queue<int> q;
            q.push(s); pv[s] = s;
            while (!q.empty() && pv[t] == -1) {
                int u = q.front(); q.pop();
                for (int i = 0; i < static_cast<int>(g[u].size()); ++i) {
                    const auto& e = g[u][i];
                    if (e.cap > 0 && pv[e.to] == -1) {
                        pv[e.to] = u; pe[e.to] = i;
                        q.push(e.to);
                    }
                }
            }
            if (pv[t] == -1) break;
            long long aug = LLONG_MAX;
            for (int v = t; v != s; v = pv[v]) aug = std::min(aug, g[pv[v]][pe[v]].cap);
            for (int v = t; v != s; v = pv[v]) {
                auto& e = g[pv[v]][pe[v]];
                e.cap -= aug;
                g[v][e.rev].cap += aug;
            }
            flow += aug;
        }
        return flow;
    }

} // namespace hlpp_flow

int main() {
    using namespace hlpp_flow;
    std::cout << "============================================================\n";
    std::cout << "       Highest-Label Preflow-Push (HLPP) Max-Flow Solver\n";
    std::cout << "============================================================\n\n";

    std::mt19937 rng(2026);
    bool ok = true;
    long long checksum = 0;
    for (int trial = 0; trial < 150 && ok; ++trial) {
        int n = 10 + rng() % 50;
        int m = 2 * n + rng() % (5 * n);
        HLPPMaxFlow hlpp(n);
        std::vector<std::tuple<int, int, long long>> edges;
        for (int i = 0; i < m; ++i) {
            int u = rng() % n, v = rng() % n;
            long long c = 1 + (rng() % 500);
            if (u != v) {
                hlpp.add_edge(u, v, c);
                edges.push_back({u, v, c});
            }
        }
        long long f1 = hlpp.max_flow(0, n - 1);
        long long f2 = edmonds_karp_ref(n, edges, 0, n - 1);
        checksum += f1;
        if (f1 != f2) ok = false;
    }

    std::cout << "Tested 150 random directed networks (flow checksum = " << checksum << ").\n";
    std::cout << "HLPP with Global + Gap Relabeling vs Edmonds-Karp reference: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
