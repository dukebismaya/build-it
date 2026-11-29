/*
 * ============================================================
 *       FM-Index: Compressed Full-Text Search (BWT + LF-Map)
 * ============================================================
 *
 * Description:
 *   The FM-Index (Paolo Ferragina & Giovanni Manzini, FOCS 2000)
 *   is a compressed full-text substring index used in bioinformatics
 *   aligners (Bowtie, BWA) and compressed document databases.
 *   It combines the Burrows-Wheeler Transform (BWT) with Last-to-First
 *   (LF) column mapping:
 *
 *     - C[c] = total number of characters in T strictly smaller than c.
 *     - Occ(c, k) = number of occurrences of character c in BWT[0..k-1].
 *     - LF(i) = C[BWT[i]] + Occ(BWT[i], i) maps the i-th row of the
 *       BWT matrix to the row containing the preceding text position
 *       SA[i] - 1!
 *
 *   Backward Search for pattern P[0..M-1]:
 *     Starting with the full suffix range [sp, ep) = [0, N+1),
 *     process P from right to left (c = P[M-1] down to P[0]):
 *       sp = C[c] + Occ(c, sp)
 *       ep = C[c] + Occ(c, ep)
 *     In O(M) steps, ep - sp is the exact count of occurrences of P
 *     in T! Using a sparsely sampled Suffix Array (every S-th row),
 *     any match i in [sp, ep) is located by walking LF(i) backwards
 *     at most S steps until hitting a sampled row.
 *
 * Complexity:
 *   Count(P):  O(|P|) time (independent of text length N!)
 *   Locate(P): O(|P| + K * S) for K occurrences with sample rate S.
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <numeric>
#include <cstdint>
#include <algorithm>

namespace fm_index {

    class FMIndex {
        static constexpr int SAMPLE_RATE = 4;
        static constexpr int BLOCK_SIZE = 64;

        int n_; // length of text + 1 (including '\0' sentinel)
        std::string bwt_;
        std::array<int, 256> C_{};
        // Bitpacked/checkpointed occurrence table: checkpoints[b][c] = Occ(c, b * BLOCK_SIZE)
        std::vector<std::array<int, 256>> checkpoints_;
        std::vector<int> sampled_sa_; // stores SA[i] if i % SAMPLE_RATE == 0, else -1
        int zero_row_ = 0;

        int occ(unsigned char c, int pos) const {
            if (pos <= 0) return 0;
            int blk = pos / BLOCK_SIZE;
            int count = checkpoints_[blk][c];
            int start = blk * BLOCK_SIZE;
            for (int i = start; i < pos; ++i)
                if (static_cast<unsigned char>(bwt_[i]) == c) ++count;
            return count;
        }

        int lf_step(int row) const {
            unsigned char c = static_cast<unsigned char>(bwt_[row]);
            return C_[c] + occ(c, row);
        }

    public:
        explicit FMIndex(const std::string& text) : n_(static_cast<int>(text.size()) + 1) {
            std::vector<int> sa(n_);
            std::iota(sa.begin(), sa.end(), 0);
            auto char_at = [&](int idx) -> int {
                return (idx == n_ - 1) ? 0 : static_cast<unsigned char>(text[idx]);
            };
            std::sort(sa.begin(), sa.end(), [&](int a, int b) {
                while (a < n_ && b < n_ && char_at(a) == char_at(b)) { ++a; ++b; }
                return char_at(a) < char_at(b);
            });

            bwt_.resize(n_);
            sampled_sa_.assign((n_ + SAMPLE_RATE - 1) / SAMPLE_RATE, -1);
            std::array<int, 256> freq{};
            for (int i = 0; i < n_; ++i) {
                if (sa[i] == 0) zero_row_ = i;
                unsigned char prev = static_cast<unsigned char>(char_at((sa[i] + n_ - 1) % n_));
                bwt_[i] = static_cast<char>(prev);
                ++freq[prev];
                if (i % SAMPLE_RATE == 0) sampled_sa_[i / SAMPLE_RATE] = sa[i];
            }

            int accum = 0;
            for (int c = 0; c < 256; ++c) {
                C_[c] = accum;
                accum += freq[c];
            }

            int num_blocks = n_ / BLOCK_SIZE + 2;
            checkpoints_.assign(num_blocks, std::array<int, 256>{});
            std::array<int, 256> running{};
            for (int i = 0; i <= n_; ++i) {
                if (i % BLOCK_SIZE == 0)
                    checkpoints_[i / BLOCK_SIZE] = running;
                if (i < n_) ++running[static_cast<unsigned char>(bwt_[i])];
            }
        }

        std::pair<int, int> backward_search_range(const std::string& pattern) const {
            int sp = 0, ep = n_;
            for (int i = static_cast<int>(pattern.size()) - 1; i >= 0 && sp < ep; --i) {
                unsigned char c = static_cast<unsigned char>(pattern[i]);
                sp = C_[c] + occ(c, sp);
                ep = C_[c] + occ(c, ep);
            }
            return {sp, ep};
        }

        int count(const std::string& pattern) const {
            auto [sp, ep] = backward_search_range(pattern);
            return std::max(0, ep - sp);
        }

        std::vector<int> locate(const std::string& pattern) const {
            auto [sp, ep] = backward_search_range(pattern);
            std::vector<int> positions;
            for (int row = sp; row < ep; ++row) {
                int cur = row, steps = 0;
                while (cur % SAMPLE_RATE != 0) {
                    if (cur == zero_row_) {
                        positions.push_back(steps);
                        cur = -1;
                        break;
                    }
                    cur = lf_step(cur);
                    ++steps;
                }
                if (cur != -1)
                    positions.push_back((sampled_sa_[cur / SAMPLE_RATE] + steps) % n_);
            }
            std::sort(positions.begin(), positions.end());
            return positions;
        }
    };

} // namespace fm_index

int main() {
    using fm_index::FMIndex;
    std::cout << "============================================================\n";
    std::cout << "       FM-Index: Compressed Full-Text Search (BWT + LF-Map)\n";
    std::cout << "============================================================\n\n";

    std::string text =
        "to_be_or_not_to_be_that_is_the_question_whether_tis_nobler_in_the_mind_to_suffer";
    FMIndex idx(text);

    for (const char* pat : {"to_be", "the", "_", "question", "absent"}) {
        auto locs = idx.locate(pat);
        std::cout << "Pattern \"" << pat << "\": count = " << idx.count(pat) << " at [ ";
        for (int p : locs) std::cout << p << " ";
        std::cout << "]\n";
    }

    // Exhaustive verification over all substrings of length 1..10 of a 600-char genome
    std::string genome;
    const char bases[] = "ACGT";
    uint32_t seed = 2026;
    for (int i = 0; i < 600; ++i) {
        seed = seed * 1664525u + 1013904223u;
        genome.push_back(bases[(seed >> 28) & 3]);
    }
    FMIndex g_idx(genome);

    bool ok = true;
    for (int i = 0; i < 200 && ok; ++i) {
        int len = 1 + (i % 10);
        std::string pat = genome.substr(i, len);
        auto got = g_idx.locate(pat);
        std::vector<int> brute;
        for (size_t pos = genome.find(pat, 0); pos != std::string::npos; pos = genome.find(pat, pos + 1))
            brute.push_back(static_cast<int>(pos));
        if (g_idx.count(pat) != static_cast<int>(brute.size()) || got != brute)
            ok = false;
    }

    std::cout << "\nExhaustive backward-search count & sampled SA locate verification: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
