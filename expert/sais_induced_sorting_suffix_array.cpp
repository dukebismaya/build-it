/*
 * ============================================================
 *       SA-IS: Linear-Time O(N) Suffix Array by Induced Sorting
 * ============================================================
 *
 * Description:
 *   The SA-IS algorithm (Nong, Zhang & Chan, DCC 2009: "Linear
 *   Suffix Array Construction by Almost Pure Induced-Sorting")
 *   constructs the Suffix Array of a string of length N in strict
 *   O(N) time and O(N) space:
 *
 *     1. Classify each position i in 0..N as S-type (S[i..] < S[i+1..])
 *        or L-type (S[i..] > S[i+1..]) in a single right-to-left scan,
 *        where the sentinel S[N] = 0 is S-type.
 *     2. A position i > 0 is Leftmost-S (LMS) if S[i-1] is L-type
 *        and S[i] is S-type.
 *     3. Bucket-place LMS positions at the tails of their character
 *        buckets and run Induced Sorting:
 *          - Left-to-right scan: induce L-type suffixes at bucket heads.
 *          - Right-to-left scan: induce S-type suffixes at bucket tails.
 *        This single pass sorts all LMS-substrings!
 *     4. Assign rank names to sorted LMS-substrings. If any two LMS
 *        substrings share a rank, recursively call SA-IS on the
 *        reduced string of length <= N / 2 to obtain the exact LMS
 *        order; otherwise invert directly.
 *     5. Place LMS suffixes in their exact order and run Induced
 *        Sorting one final time to obtain the full Suffix Array,
 *        followed by Kasai's O(N) LCP array construction.
 *
 * Complexity:
 *   Time:  T(N) = T(N/2) + O(N) = O(N)
 *   Space: O(N)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <numeric>
#include <random>
#include <algorithm>

namespace sais_linear {

    // Core SA-IS on integer alphabet s[0..n-1] with s[n-1] == 0 as unique smallest sentinel
    std::vector<int> sais_core(const std::vector<int>& s, int alpha_size) {
        int n = static_cast<int>(s.size());
        std::vector<bool> is_s(n, false);
        is_s[n - 1] = true;
        for (int i = n - 2; i >= 0; --i)
            is_s[i] = (s[i] < s[i + 1]) || (s[i] == s[i + 1] && is_s[i + 1]);

        auto is_lms = [&](int i) { return i > 0 && is_s[i] && !is_s[i - 1]; };

        std::vector<int> bucket_sizes(alpha_size, 0);
        for (int c : s) ++bucket_sizes[c];

        std::vector<int> bucket_head(alpha_size), bucket_tail(alpha_size);
        auto reset_heads = [&]() {
            int sum = 0;
            for (int c = 0; c < alpha_size; ++c) { bucket_head[c] = sum; sum += bucket_sizes[c]; }
        };
        auto reset_tails = [&]() {
            int sum = 0;
            for (int c = 0; c < alpha_size; ++c) { sum += bucket_sizes[c]; bucket_tail[c] = sum - 1; }
        };

        std::vector<int> sa(n, -1);
        auto induce = [&](const std::vector<int>& lms_order) {
            std::fill(sa.begin(), sa.end(), -1);
            reset_tails();
            for (int i = static_cast<int>(lms_order.size()) - 1; i >= 0; --i) {
                int p = lms_order[i];
                sa[bucket_tail[s[p]]--] = p;
            }
            reset_heads();
            for (int i = 0; i < n; ++i) {
                int j = sa[i] - 1;
                if (j >= 0 && !is_s[j]) sa[bucket_head[s[j]]++] = j;
            }
            reset_tails();
            for (int i = n - 1; i >= 0; --i) {
                int j = sa[i] - 1;
                if (j >= 0 && is_s[j]) sa[bucket_tail[s[j]]--] = j;
            }
        };

        std::vector<int> lms_positions;
        for (int i = 1; i < n; ++i) if (is_lms(i)) lms_positions.push_back(i);
        induce(lms_positions);

        // Extract LMS positions in sorted LMS-substring order
        std::vector<int> sorted_lms;
        sorted_lms.reserve(lms_positions.size());
        for (int p : sa) if (is_lms(p)) sorted_lms.push_back(p);

        auto lms_equal = [&](int a, int b) {
            int d = 0;
            for (;;) {
                if (s[a + d] != s[b + d] || is_s[a + d] != is_s[b + d]) return false;
                if (d > 0 && (is_lms(a + d) || is_lms(b + d)))
                    return is_lms(a + d) && is_lms(b + d);
                ++d;
            }
        };

        std::vector<int> lms_rank(n, -1);
        int cur_rank = 0;
        lms_rank[sorted_lms[0]] = 0;
        for (size_t i = 1; i < sorted_lms.size(); ++i) {
            if (!lms_equal(sorted_lms[i - 1], sorted_lms[i])) ++cur_rank;
            lms_rank[sorted_lms[i]] = cur_rank;
        }

        int m = static_cast<int>(lms_positions.size());
        std::vector<int> summary;
        summary.reserve(m);
        for (int p : lms_positions) summary.push_back(lms_rank[p]);

        std::vector<int> exact_lms(m);
        if (cur_rank + 1 < m) {
            auto summary_sa = sais_core(summary, cur_rank + 1);
            for (int i = 0; i < m; ++i) exact_lms[i] = lms_positions[summary_sa[i]];
        } else {
            exact_lms = std::move(sorted_lms);
        }

        induce(exact_lms);
        return sa;
    }

    std::vector<int> build_suffix_array(const std::string& str) {
        int n = static_cast<int>(str.size());
        std::vector<int> s(n + 1);
        for (int i = 0; i < n; ++i) s[i] = static_cast<unsigned char>(str[i]) + 1;
        s[n] = 0; // unique sentinel
        auto sa = sais_core(s, 257);
        sa.erase(sa.begin()); // remove sentinel at sa[0] == n
        return sa;
    }

    // Kasai's O(N) LCP array: lcp[i] = LCP(str[sa[i]..], str[sa[i+1]..])
    std::vector<int> build_lcp_kasai(const std::string& str, const std::vector<int>& sa) {
        int n = static_cast<int>(str.size());
        if (n <= 1) return {};
        std::vector<int> rank(n), lcp(n - 1);
        for (int i = 0; i < n; ++i) rank[sa[i]] = i;
        int h = 0;
        for (int i = 0; i < n; ++i) {
            if (rank[i] == n - 1) { h = 0; continue; }
            int j = sa[rank[i] + 1];
            while (i + h < n && j + h < n && str[i + h] == str[j + h]) ++h;
            lcp[rank[i]] = h;
            if (h > 0) --h;
        }
        return lcp;
    }

} // namespace sais_linear

int main() {
    using namespace sais_linear;
    std::cout << "============================================================\n";
    std::cout << "       SA-IS: Linear-Time O(N) Suffix Array by Induced Sorting\n";
    std::cout << "============================================================\n\n";

    std::string demo = "mmiissiissiippii";
    auto sa = build_suffix_array(demo);
    auto lcp = build_lcp_kasai(demo, sa);
    std::cout << "String: \"" << demo << "\"\n";
    for (size_t i = 0; i < sa.size(); ++i) {
        std::cout << "  SA[" << i << "] = " << sa[i]
                  << "  LCP = " << (i + 1 < sa.size() ? lcp[i] : 0)
                  << "  \"" << demo.substr(sa[i]) << "\"\n";
    }

    std::mt19937 rng(2026);
    bool ok = true;
    for (int trial = 0; trial < 300 && ok; ++trial) {
        int n = 1 + rng() % 250;
        int alpha = 1 + rng() % 5;
        std::string s(n, ' ');
        for (char& c : s) c = static_cast<char>('a' + rng() % alpha);

        auto got_sa = build_suffix_array(s);
        std::vector<int> brute_sa(n);
        std::iota(brute_sa.begin(), brute_sa.end(), 0);
        std::sort(brute_sa.begin(), brute_sa.end(), [&](int a, int b) {
            return s.compare(a, std::string::npos, s, b, std::string::npos) < 0;
        });
        if (got_sa != brute_sa) ok = false;

        auto got_lcp = build_lcp_kasai(s, got_sa);
        for (int i = 0; i + 1 < n && ok; ++i) {
            int a = got_sa[i], b = got_sa[i + 1], l = 0;
            while (a + l < n && b + l < n && s[a + l] == s[b + l]) ++l;
            if (got_lcp[i] != l) ok = false;
        }
    }

    std::cout << "\nRandom recursive SA-IS & Kasai LCP verification (300 strings, low/high alphabet): "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
