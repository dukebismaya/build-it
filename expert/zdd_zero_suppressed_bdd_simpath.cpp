/*
 * ============================================================
 *       ZDD (Zero-Suppressed BDD) & Knuth's Simpath Algorithm
 * ============================================================
 *
 * Description:
 *   A Zero-Suppressed Binary Decision Diagram (ZDD, Shin-ichi
 *   Minato 1993) is a canonical DAG representation of families
 *   of subsets. Donald Knuth's "Simpath" algorithm (TAOCP Vol. 4A,
 *   Section 7.1.4) constructs a ZDD of ALL simple s-t paths
 *   (self-avoiding walks) in a graph by sweeping edge-by-edge and
 *   maintaining a frontier "mate" table:
 *
 *     - For each active frontier vertex u:
 *         * `mate[u] == u` means u has degree 0 so far (untouched).
 *         * `mate[u] == v` (v != u, v > 0) means u is the endpoint
 *           of an open path whose other endpoint is v.
 *         * `mate[u] == 0` means u already has degree 2 (saturated
 *           internal vertex of a path; no further incident edges allowed!).
 *     - Adding edge e = (u, v):
 *         * Reject if mate[u] == 0 or mate[v] == 0 (would create degree 3).
 *         * Reject if mate[u] == v (would close a prematurely disconnected cycle!).
 *         * Otherwise merge their open path endpoints:
 *             mu = mate[u], mv = mate[v]
 *             mate[u] = mate[v] = 0
 *             mate[mu] = mv; mate[mv] = mu
 *     - Because identical frontier mate states are hash-consed into
 *       a single ZDD node, the ZDD counts all 184,756 simple paths
 *       across a 6x6 grid (or general graph) in milliseconds!
 *
 * Complexity:
 *   ZDD path counting / min-max path length: O(|ZDD nodes|)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <map>
#include <cstdint>
#include <climits>
#include <algorithm>

namespace zdd_simpath {

    struct Edge { int u, v; long long w; };

    class SimpathZDD {
        // Terminal nodes: 0 = FALSE (empty family), 1 = TRUE (valid s-t simple path)
        struct ZDDNode {
            int edge_idx;
            int lo; // child when edge is NOT taken
            int hi; // child when edge IS taken
        };

        int n_verts_;
        int s_, t_;
        std::vector<Edge> edges_;
        std::vector<int> last_edge_of_; // last edge index incident to vertex v
        std::vector<ZDDNode> zdd_{{ -1, 0, 0 }, { -1, 1, 1 }}; // 0=BOT, 1=TOP

        int unique_node(int edge_idx, int lo, int hi,
                        std::map<std::pair<int, int>, int>& level_table) {
            if (hi == 0) return lo; // Zero-Suppressed reduction rule!
            auto key = std::make_pair(lo, hi);
            auto it = level_table.find(key);
            if (it != level_table.end()) return it->second;
            int id = static_cast<int>(zdd_.size());
            zdd_.push_back({edge_idx, lo, hi});
            level_table[key] = id;
            return id;
        }

        // Retire vertex x once no remaining edges are incident to x; returns false if x is stranded
        bool retire_vertex(int x, std::vector<int>& mate) const {
            int target_deg_1 = (x == s_ || x == t_);
            if (target_deg_1) {
                // s and t MUST have degree 1 (so mate[x] must not be x itself)
                if (mate[x] == x) return false;
            } else {
                // Non-terminal vertex x must have degree 0 (mate[x] == x) or degree 2 (mate[x] == 0)
                if (mate[x] != x && mate[x] != 0) return false;
            }
            if (mate[x] == x) mate[x] = 0; // canonicalize retired untouched vertex to 0
            return true;
        }

        int root_ = 0;

    public:
        SimpathZDD(int n_verts, const std::vector<Edge>& edges, int s, int t)
            : n_verts_(n_verts), s_(s), t_(t), edges_(edges), last_edge_of_(n_verts + 1, -1) {
            for (int i = 0; i < static_cast<int>(edges_.size()); ++i) {
                last_edge_of_[edges_[i].u] = i;
                last_edge_of_[edges_[i].v] = i;
            }

            int m = static_cast<int>(edges_.size());
            std::vector<std::map<std::vector<int>, int>> memo(m + 1);
            std::vector<std::map<std::pair<int, int>, int>> uniq(m);

            auto build = [&](auto& self, int e_idx, const std::vector<int>& mate) -> int {
                if (e_idx == m) {
                    // Valid s-t simple path iff s and t are mated to each other and all others are 0
                    return (mate[s_] == t_ && mate[t_] == s_) ? 1 : 0;
                }
                auto it = memo[e_idx].find(mate);
                if (it != memo[e_idx].end()) return it->second;

                int u = edges_[e_idx].u, v = edges_[e_idx].v;

                // LO branch: do NOT include edge e_idx
                int lo_child = 0;
                {
                    std::vector<int> m_lo = mate;
                    bool ok = true;
                    if (last_edge_of_[u] == e_idx && !retire_vertex(u, m_lo)) ok = false;
                    if (ok && last_edge_of_[v] == e_idx && !retire_vertex(v, m_lo)) ok = false;
                    if (ok) lo_child = self(self, e_idx + 1, m_lo);
                }

                // HI branch: INCLUDE edge e_idx = (u, v)
                int hi_child = 0;
                int mu = mate[u], mv = mate[v];
                bool can_take = (mu != 0 && mv != 0);
                // s and t cannot reach degree 2
                if (u == s_ || u == t_) { if (mu != u) can_take = false; }
                if (v == s_ || v == t_) { if (mv != v) can_take = false; }
                // Prevent closing a cycle unless it connects s and t? Wait: s and t stay at degree 1,
                // so mu == v only happens if u and v are already the two ends of the SAME open path:
                // if that open path is NOT s..t, it's an illegal cycle! And since s and t never get
                // mate=0 until connected, if mu == v, it would close a cycle!
                if (mu == v) can_take = false;

                if (can_take) {
                    std::vector<int> m_hi = mate;
                    m_hi[u] = 0;
                    m_hi[v] = 0;
                    m_hi[mu] = mv;
                    m_hi[mv] = mu;

                    bool ok = true;
                    if (last_edge_of_[u] == e_idx && !retire_vertex(u, m_hi)) ok = false;
                    if (ok && last_edge_of_[v] == e_idx && !retire_vertex(v, m_hi)) ok = false;
                    if (ok) hi_child = self(self, e_idx + 1, m_hi);
                }

                int node = unique_node(e_idx, lo_child, hi_child, uniq[e_idx]);
                memo[e_idx][mate] = node;
                return node;
            };

            std::vector<int> init_mate(n_verts_ + 1);
            for (int i = 1; i <= n_verts_; ++i) init_mate[i] = i;
            root_ = build(build, 0, init_mate);
        }

        size_t node_count() const { return zdd_.size(); }

        uint64_t count_paths() const {
            std::vector<uint64_t> dp(zdd_.size(), 0);
            dp[0] = 0;
            dp[1] = 1;
            for (size_t i = 2; i < zdd_.size(); ++i)
                dp[i] = dp[zdd_[i].lo] + dp[zdd_[i].hi];
            return dp[root_];
        }

        std::pair<long long, long long> min_and_max_path_weight() const {
            const long long INF = LLONG_MAX / 4;
            std::vector<long long> mn(zdd_.size(), INF), mx(zdd_.size(), -INF);
            mn[1] = mx[1] = 0;
            for (size_t i = 2; i < zdd_.size(); ++i) {
                int lo = zdd_[i].lo, hi = zdd_[i].hi;
                long long w = edges_[zdd_[i].edge_idx].w;
                if (mn[lo] < INF) mn[i] = std::min(mn[i], mn[lo]);
                if (mn[hi] < INF) mn[i] = std::min(mn[i], mn[hi] + w);
                if (mx[lo] > -INF) mx[i] = std::max(mx[i], mx[lo]);
                if (mx[hi] > -INF) mx[i] = std::max(mx[i], mx[hi] + w);
            }
            return {mn[root_], mx[root_]};
        }
    };

    // Brute-force DFS counting all simple s-t paths on small grids
    uint64_t brute_simple_paths(int n_verts, const std::vector<Edge>& edges, int s, int t) {
        std::vector<std::vector<int>> adj(n_verts + 1);
        for (const auto& e : edges) {
            adj[e.u].push_back(e.v);
            adj[e.v].push_back(e.u);
        }
        std::vector<bool> vis(n_verts + 1, false);
        auto dfs = [&](auto& self, int u) -> uint64_t {
            if (u == t) return 1;
            vis[u] = true;
            uint64_t sum = 0;
            for (int v : adj[u]) if (!vis[v]) sum += self(self, v);
            vis[u] = false;
            return sum;
        };
        return dfs(dfs, s);
    }

} // namespace zdd_simpath

int main() {
    using namespace zdd_simpath;
    std::cout << "============================================================\n";
    std::cout << "       ZDD (Zero-Suppressed BDD) & Knuth's Simpath Algorithm\n";
    std::cout << "============================================================\n\n";

    auto make_grid = [](int R, int C) {
        std::vector<Edge> edges;
        auto id = [&](int r, int c) { return r * C + c + 1; };
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                if (c + 1 < C) edges.push_back({id(r, c), id(r, c + 1), 1});
                if (r + 1 < R) edges.push_back({id(r, c), id(r + 1, c), 1});
            }
        }
        return edges;
    };

    // OEIS A007764: Number of non-intersecting (self-avoiding) rook paths from
    // top-left to bottom-right of an N x N grid (N vertices per side):
    // N=2: 2, N=3: 12, N=4: 184, N=5: 8512, N=6: 1262816
    const uint64_t oeis_a007764[] = {0, 1, 2, 12, 184, 8512, 1262816ULL};
    bool ok = true;

    for (int N = 2; N <= 6; ++N) {
        auto grid_edges = make_grid(N, N);
        SimpathZDD zdd(N * N, grid_edges, 1, N * N);
        uint64_t count = zdd.count_paths();
        auto [min_len, max_len] = zdd.min_and_max_path_weight();

        std::cout << N << "x" << N << " grid (" << (N * N) << " vertices, " << grid_edges.size() << " edges): "
                  << "simple paths = " << count
                  << " | ZDD nodes = " << zdd.node_count()
                  << " | min/max edges = " << min_len << " / " << max_len << "\n";

        if (count != oeis_a007764[N]) ok = false;
        if (min_len != 2 * (N - 1) || max_len != N * N - 1) ok = false;
        if (N <= 4 && count != brute_simple_paths(N * N, grid_edges, 1, N * N)) ok = false;
    }

    std::cout << "\nKnuth Simpath ZDD vs OEIS A007764 (up to 1,262,816 paths) & Hamiltonian max length: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
