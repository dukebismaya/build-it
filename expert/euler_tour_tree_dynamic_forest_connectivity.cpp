/*
 * ============================================================
 *       Euler Tour Tree (ETT) Online Dynamic Forest
 * ============================================================
 *
 * Description:
 *   An Euler Tour Tree (Monika Henzinger & Valerie King, STOC 1995)
 *   maintains a forest of undirected trees under online topological
 *   updates (`link(u, v)`, `cut(u, v)`) and component-wide queries
 *   (`connected(u, v)`, `update_vertex(u, val)`, `component_sum(u)`)
 *   in O(log N) amortized time per operation.
 *
 *   Representation:
 *     - Each undirected tree is represented by its directed Euler
 *       tour sequence of vertex-appearance nodes (1 primary node
 *       per vertex carrying its weight, plus 2 directed boundary
 *       edge-visit nodes per tree edge).
 *     - Every Euler tour is stored in an implicit parent-pointer
 *       Splay Tree, so `find_root(node)` identifies the connected
 *       component in O(log N).
 *     - `reroot_tour(u)` rotates the circular Euler tour at vertex u's
 *       primary node by splitting before u and concatenating the
 *       prefix to the end.
 *     - `link(u, v)` reroots both tours at u and v and concatenates
 *       them with the two new directed edge appearances (u->v) and (v->u).
 *     - `cut(u, v)` locates the two appearances of edge {u, v}, splits
 *       out the inner tour between them, and splices the outer segments
 *       back together!
 *
 * Complexity:
 *   link / cut / connected / update / component_sum: O(log N) amortized
 *   Space: O(N)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <map>
#include <queue>
#include <random>
#include <utility>
#include <algorithm>

namespace euler_tour_tree {

    class EulerTourTree {
        struct Node {
            int ch[2] = {0, 0};
            int p = 0;
            int sz = 1;
            long long val = 0;
            long long sum = 0;
        };

        int n_;
        std::vector<Node> t_; // 1..n_ are primary vertex nodes; > n_ are directed edge nodes
        std::vector<int> free_pool_;
        std::map<std::pair<int, int>, int> edge_node_;

        void pull(int x) {
            if (!x) return;
            int l = t_[x].ch[0], r = t_[x].ch[1];
            t_[x].sz = 1 + (l ? t_[l].sz : 0) + (r ? t_[r].sz : 0);
            t_[x].sum = t_[x].val + (l ? t_[l].sum : 0) + (r ? t_[r].sum : 0);
        }

        int dir(int x) const { return t_[t_[x].p].ch[1] == x; }

        void rotate(int x) {
            int y = t_[x].p, z = t_[y].p, d = dir(x);
            t_[y].ch[d] = t_[x].ch[d ^ 1];
            if (t_[x].ch[d ^ 1]) t_[t_[x].ch[d ^ 1]].p = y;
            t_[x].ch[d ^ 1] = y;
            t_[y].p = x;
            t_[x].p = z;
            if (z) t_[z].ch[t_[z].ch[1] == y] = x;
            pull(y);
            pull(x);
        }

        void splay(int x) {
            if (!x) return;
            while (t_[x].p) {
                int y = t_[x].p, z = t_[y].p;
                if (z) rotate(dir(x) == dir(y) ? y : x);
                rotate(x);
            }
        }

        int leftmost(int x) {
            splay(x);
            while (t_[x].ch[0]) x = t_[x].ch[0];
            splay(x);
            return x;
        }

        int rightmost(int x) {
            splay(x);
            while (t_[x].ch[1]) x = t_[x].ch[1];
            splay(x);
            return x;
        }

        int join(int a, int b) {
            if (!a) return b;
            if (!b) return a;
            a = rightmost(a);
            splay(b);
            t_[a].ch[1] = b;
            t_[b].p = a;
            pull(a);
            return a;
        }

        // Split sequence containing x into [.. < x] and [x ..]
        std::pair<int, int> split_before(int x) {
            splay(x);
            int l = t_[x].ch[0];
            t_[x].ch[0] = 0;
            if (l) t_[l].p = 0;
            pull(x);
            return {l, x};
        }

        // Split sequence containing x into [.. <= x] and [> x ..]
        std::pair<int, int> split_after(int x) {
            splay(x);
            int r = t_[x].ch[1];
            t_[x].ch[1] = 0;
            if (r) t_[r].p = 0;
            pull(x);
            return {x, r};
        }

        // Rotate circular tour so node x is at the very front
        int reroot_tour(int x) {
            auto [l, r] = split_before(x);
            return join(r, l);
        }

        int alloc_edge_node() {
            if (!free_pool_.empty()) {
                int id = free_pool_.back();
                free_pool_.pop_back();
                t_[id] = Node{};
                return id;
            }
            t_.push_back(Node{});
            return static_cast<int>(t_.size()) - 1;
        }

    public:
        explicit EulerTourTree(int n, const std::vector<long long>& init_weights)
            : n_(n), t_(n + 1) {
            for (int i = 1; i <= n_; ++i) {
                t_[i].val = t_[i].sum = init_weights[i - 1];
            }
        }

        bool connected(int u, int v) {
            ++u; ++v;
            return leftmost(u) == leftmost(v);
        }

        bool link(int u, int v) {
            if (connected(u, v)) return false;
            int nu = u + 1, nv = v + 1;
            int e_uv = alloc_edge_node();
            int e_vu = alloc_edge_node();
            edge_node_[{u, v}] = e_uv;
            edge_node_[{v, u}] = e_vu;

            int tu = reroot_tour(nu);
            int tv = reroot_tour(nv);
            join(join(join(tu, e_uv), tv), e_vu);
            return true;
        }

        bool cut(int u, int v) {
            auto it1 = edge_node_.find({u, v});
            if (it1 == edge_node_.end()) return false;
            int e1 = it1->second;
            int e2 = edge_node_[{v, u}];
            edge_node_.erase({u, v});
            edge_node_.erase({v, u});

            // Determine which of e1, e2 appears first in the tour
            auto [l1, r1] = split_before(e1);
            if (l1 != 0) {
                int left_min = leftmost(l1);
                int e2_min = leftmost(e2);
                bool e2_in_left = (e2_min == left_min);
                int right_min = leftmost(r1);
                join(left_min, right_min);
                if (e2_in_left) std::swap(e1, e2);
            }

            auto [A, rest1] = split_before(e1);
            auto [only_e1, rest2] = split_after(e1);
            auto [B, rest3] = split_before(e2);
            auto [only_e2, C] = split_after(e2);
            (void)rest1; (void)rest2; (void)rest3;
            (void)only_e1; (void)only_e2;

            join(A, C); // B is now a separate tour!
            free_pool_.push_back(e1);
            free_pool_.push_back(e2);
            return true;
        }

        void set_weight(int u, long long w) {
            int nu = u + 1;
            splay(nu);
            t_[nu].val = w;
            pull(nu);
        }

        long long component_sum(int u) {
            int nu = u + 1;
            splay(nu);
            return t_[nu].sum;
        }
    };

} // namespace euler_tour_tree

int main() {
    using euler_tour_tree::EulerTourTree;
    std::cout << "============================================================\n";
    std::cout << "       Euler Tour Tree (ETT) Online Dynamic Forest\n";
    std::cout << "============================================================\n\n";

    std::mt19937 rng(2026);
    const int N = 150;
    std::vector<long long> weights(N);
    for (int i = 0; i < N; ++i) weights[i] = 1 + (rng() % 100);

    EulerTourTree ett(N, weights);
    std::vector<std::vector<bool>> adj(N, std::vector<bool>(N, false));
    std::vector<std::pair<int, int>> active_edges;

    auto bfs_sum_and_reach = [&](int s, int target) -> std::pair<bool, long long> {
        std::vector<bool> vis(N, false);
        std::queue<int> q;
        q.push(s); vis[s] = true;
        long long sum = 0;
        while (!q.empty()) {
            int u = q.front(); q.pop();
            sum += weights[u];
            for (int v = 0; v < N; ++v)
                if (adj[u][v] && !vis[v]) { vis[v] = true; q.push(v); }
        }
        return {vis[target], sum};
    };

    bool ok = true;
    int links = 0, cuts = 0;
    for (int op = 0; op < 10000 && ok; ++op) {
        int act = rng() % 10;
        if (act < 4) {
            int u = rng() % N, v = rng() % N;
            if (u != v && ett.link(u, v)) {
                adj[u][v] = adj[v][u] = true;
                active_edges.push_back({u, v});
                ++links;
            }
        } else if (act < 6 && !active_edges.empty()) {
            size_t idx = rng() % active_edges.size();
            auto [u, v] = active_edges[idx];
            if (!ett.cut(u, v)) ok = false;
            adj[u][v] = adj[v][u] = false;
            active_edges[idx] = active_edges.back();
            active_edges.pop_back();
            ++cuts;
        } else if (act < 8) {
            int u = rng() % N;
            long long nw = 1 + (rng() % 200);
            weights[u] = nw;
            ett.set_weight(u, nw);
        } else {
            int u = rng() % N, v = rng() % N;
            auto [exp_conn, exp_sum] = bfs_sum_and_reach(u, v);
            if (ett.connected(u, v) != exp_conn || ett.component_sum(u) != exp_sum)
                ok = false;
        }
    }

    std::cout << "Executed 10,000 online dynamic forest ops (" << links << " links, "
              << cuts << " cuts, weight updates & component queries).\n";
    std::cout << "Verification against BFS oracle: " << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
