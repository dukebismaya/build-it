/*
 * ============================================================
 *   Polynomial Newton Inversion, Division & Multipoint Eval
 * ============================================================
 *
 * Description:
 *   Over the NTT-friendly prime field F_p (p = 998244353 = 119*2^23 + 1,
 *   primitive root g = 3), formal power series operations that
 *   take O(N^2) classically are accelerated to near-linear time:
 *
 *     1. Formal Power Series Newton Inversion (Sieving / Kung 1974):
 *        Given A(x) with A(0) != 0, compute B_k(x) = A(x)^{-1} mod x^{2^k}
 *        by doubling the precision each step:
 *          B_{k+1}(x) = B_k(x) * (2 - A(x) * B_k(x)) mod x^{2^{k+1}}
 *        Total time: T(N) = T(N/2) + O(N log N) = O(N log N).
 *
 *     2. Fast Euclidean Polynomial Division with Remainder:
 *        Given A(x) (deg n) and B(x) (deg m <= n), reverse their
 *        coefficients:
 *          Q^R(x) = A^R(x) * (B^R(x))^{-1} mod x^{n - m + 1}
 *        and R(x) = A(x) - B(x) * Q(x) in O(N log N) time!
 *
 *     3. Fast Multipoint Evaluation (Moenck & Borodin 1972):
 *        Evaluate P(x) at M points x_0, ..., x_{M-1} simultaneously:
 *          - Build the subproduct segment tree T[u](x) = prod_{i in u} (x - x_i).
 *          - Top-down, reduce P_u(x) = P_{parent}(x) mod T[u](x).
 *          - At leaf i, P(x) mod (x - x_i) is the constant P(x_i)!
 *        Total time: O(N log^2 N).
 *
 * Complexity:
 *   Polynomial Inverse & Div/Mod: O(N log N)
 *   Multipoint Evaluation:        O(N log^2 N)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <cstdint>
#include <random>
#include <algorithm>

namespace poly_ntt {

    constexpr int64_t MOD = 998244353LL;
    constexpr int64_t PRIMITIVE_ROOT = 3LL;

    using Poly = std::vector<int64_t>;

    int64_t mod_pow(int64_t b, int64_t e) {
        int64_t r = 1;
        b %= MOD;
        if (b < 0) b += MOD;
        while (e > 0) {
            if (e & 1) r = r * b % MOD;
            b = b * b % MOD;
            e >>= 1;
        }
        return r;
    }

    int64_t mod_inv(int64_t a) { return mod_pow(a, MOD - 2); }

    void ntt(Poly& a, bool invert) {
        int n = static_cast<int>(a.size());
        for (int i = 1, j = 0; i < n; ++i) {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(a[i], a[j]);
        }
        for (int len = 2; len <= n; len <<= 1) {
            int64_t wlen = mod_pow(PRIMITIVE_ROOT, (MOD - 1) / len);
            if (invert) wlen = mod_inv(wlen);
            for (int i = 0; i < n; i += len) {
                int64_t w = 1;
                for (int j = 0; j < len / 2; ++j) {
                    int64_t u = a[i + j];
                    int64_t v = a[i + j + len / 2] * w % MOD;
                    a[i + j] = (u + v < MOD) ? (u + v) : (u + v - MOD);
                    a[i + j + len / 2] = (u - v >= 0) ? (u - v) : (u - v + MOD);
                    w = w * wlen % MOD;
                }
            }
        }
        if (invert) {
            int64_t n_inv = mod_inv(n);
            for (int64_t& x : a) x = x * n_inv % MOD;
        }
    }

    void trim(Poly& p) {
        while (p.size() > 1 && p.back() == 0) p.pop_back();
    }

    Poly multiply(const Poly& a, const Poly& b) {
        if (a.empty() || b.empty()) return {0};
        int need = static_cast<int>(a.size() + b.size()) - 1;
        int n = 1;
        while (n < need) n <<= 1;
        Poly fa(a.begin(), a.end()), fb(b.begin(), b.end());
        fa.resize(n, 0);
        fb.resize(n, 0);
        ntt(fa, false);
        ntt(fb, false);
        for (int i = 0; i < n; ++i) fa[i] = fa[i] * fb[i] % MOD;
        ntt(fa, true);
        fa.resize(need);
        trim(fa);
        return fa;
    }

    Poly subtract(const Poly& a, const Poly& b) {
        Poly r(std::max(a.size(), b.size()), 0);
        for (size_t i = 0; i < a.size(); ++i) r[i] = a[i];
        for (size_t i = 0; i < b.size(); ++i) r[i] = (r[i] - b[i] + MOD) % MOD;
        trim(r);
        return r;
    }

    // Formal power series inverse A(x)^{-1} mod x^m via Newton iteration
    Poly poly_inv(const Poly& a, int m) {
        Poly b = {mod_inv(a[0])};
        int k = 1;
        while (k < m) {
            k <<= 1;
            Poly a_cut(std::min<int>(k, static_cast<int>(a.size())), 0);
            for (size_t i = 0; i < a_cut.size(); ++i) a_cut[i] = a[i];
            // b = b * (2 - a_cut * b) mod x^k
            Poly ab = multiply(a_cut, b);
            ab.resize(k, 0);
            for (int i = 0; i < k; ++i) ab[i] = (MOD - ab[i]) % MOD;
            ab[0] = (ab[0] + 2) % MOD;
            b = multiply(b, ab);
            b.resize(k, 0);
        }
        b.resize(m);
        return b;
    }

    // Fast polynomial division with remainder: A(x) = B(x)*Q(x) + R(x)
    std::pair<Poly, Poly> divmod(Poly a, Poly b) {
        trim(a); trim(b);
        if (a.size() < b.size()) return {{0}, a};
        int k = static_cast<int>(a.size() - b.size()) + 1;
        Poly ar(a.rbegin(), a.rend());
        Poly br(b.rbegin(), b.rend());
        ar.resize(k);
        br.resize(std::min<int>(k, static_cast<int>(br.size())));
        Poly q = multiply(ar, poly_inv(br, k));
        q.resize(k);
        std::reverse(q.begin(), q.end());
        trim(q);
        Poly r = subtract(a, multiply(b, q));
        return {q, r};
    }

    // Fast multipoint evaluation of P(x) at points pts[0..m-1] in O(N log^2 N)
    std::vector<int64_t> multipoint_evaluate(const Poly& P, const std::vector<int64_t>& pts) {
        int m = static_cast<int>(pts.size());
        std::vector<Poly> tree(4 * m);

        auto build = [&](auto& self, int u, int l, int r) -> void {
            if (l == r) {
                tree[u] = {(MOD - pts[l] % MOD) % MOD, 1}; // (x - x_l)
                return;
            }
            int mid = (l + r) / 2;
            self(self, 2 * u, l, mid);
            self(self, 2 * u + 1, mid + 1, r);
            tree[u] = multiply(tree[2 * u], tree[2 * u + 1]);
        };
        build(build, 1, 0, m - 1);

        std::vector<int64_t> ans(m);
        auto down = [&](auto& self, int u, int l, int r, const Poly& cur) -> void {
            Poly rem = divmod(cur, tree[u]).second;
            if (l == r) {
                ans[l] = rem.empty() ? 0 : rem[0];
                return;
            }
            int mid = (l + r) / 2;
            self(self, 2 * u, l, mid, rem);
            self(self, 2 * u + 1, mid + 1, r, rem);
        };
        down(down, 1, 0, m - 1, P);
        return ans;
    }

    int64_t horner_eval(const Poly& p, int64_t x) {
        int64_t r = 0;
        for (int i = static_cast<int>(p.size()) - 1; i >= 0; --i)
            r = (r * x + p[i]) % MOD;
        return r;
    }

} // namespace poly_ntt

int main() {
    using namespace poly_ntt;
    std::cout << "============================================================\n";
    std::cout << "   Polynomial Newton Inversion, Division & Multipoint Eval\n";
    std::cout << "============================================================\n\n";

    std::mt19937 rng(2026);
    const int N = 500;
    Poly A(N), B(N / 2);
    for (int i = 0; i < N; ++i) A[i] = 1 + (rng() % (MOD - 1));
    for (int i = 0; i < N / 2; ++i) B[i] = 1 + (rng() % (MOD - 1));

    // 1. Verify Newton inverse: A(x) * A(x)^{-1} == 1 (mod x^N)
    auto invA = poly_inv(A, N);
    auto prod = multiply(A, invA);
    prod.resize(N, 0);
    bool ok_inv = (prod[0] == 1);
    for (int i = 1; i < N; ++i) if (prod[i] != 0) ok_inv = false;

    // 2. Verify fast polynomial division: A(x) == B(x)*Q(x) + R(x) and deg(R) < deg(B)
    auto [Q, R] = divmod(A, B);
    Poly recon = subtract(A, multiply(B, Q));
    bool ok_div = (recon == R) && (R.size() < B.size());

    // 3. Verify O(N log^2 N) subproduct-tree multipoint evaluation against O(N^2) Horner
    std::vector<int64_t> pts(N);
    for (int i = 0; i < N; ++i) pts[i] = rng() % MOD;
    auto fast_vals = multipoint_evaluate(A, pts);
    bool ok_eval = true;
    for (int i = 0; i < N && ok_eval; ++i)
        if (fast_vals[i] != horner_eval(A, pts[i])) ok_eval = false;

    std::cout << "Degree N = " << N << " over F_998244353:\n";
    std::cout << "  1. Formal Power Series Newton Inversion (A * A^-1 = 1 mod x^N) : "
              << (ok_inv ? "PASSED" : "FAILED") << "\n";
    std::cout << "  2. Fast Polynomial Division (A = B*Q + R, deg R < deg B)       : "
              << (ok_div ? "PASSED" : "FAILED") << "\n";
    std::cout << "  3. Subproduct-Tree Multipoint Evaluation vs O(N^2) Horner      : "
              << (ok_eval ? "PASSED" : "FAILED") << "\n";

    bool ok = ok_inv && ok_div && ok_eval;
    std::cout << "\nOverall expert polynomial suite verification: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
