/*
 * ============================================================
 *          Verhoeff (D5) and Damm Quasigroup Check Digits
 * ============================================================
 *
 * Description:
 *   While the Luhn algorithm misses adjacent transpositions of
 *   0 and 9 ("09" <-> "90"), two algebraic check-digit schemes
 *   catch 100% of ALL single-digit transcription errors AND 100%
 *   of ALL adjacent digit transposition errors:
 *
 *   1. Verhoeff Algorithm (Jacobus Verhoeff, 1969 - used in India's
 *      12-digit Aadhaar national ID):
 *      Combines the non-commutative multiplication table d(j, k) of
 *      the Dihedral Group D_5 (symmetries of a regular pentagon,
 *      order 10) with powers of an 8-cycle permutation p^i and the
 *      group inverse inv(j):
 *        c = 0; for each digit d_i (right to left, i = 0, 1, ...):
 *          c = d(c, p(i mod 8, d_i))
 *      Valid iff final c == 0; check digit for payload is inv(c)
 *      when evaluated starting at i = 1.
 *
 *   2. Damm Algorithm (H. Michael Damm, 2004):
 *      Uses a single 10x10 totally anti-symmetric quasigroup table
 *      Q(c, digit) with Q(x, x) = 0 on the main diagonal (no
 *      position permutation table or inverse table needed!).
 *
 * Complexity:
 *   Time:  O(D) table lookups for a D-digit number; Space: O(1).
 * ============================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <iomanip>

namespace check_digits {

    // Dihedral group D_5 multiplication table
    constexpr int VERHOEFF_D[10][10] = {
        {0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
        {1, 2, 3, 4, 0, 6, 7, 8, 9, 5},
        {2, 3, 4, 0, 1, 7, 8, 9, 5, 6},
        {3, 4, 0, 1, 2, 8, 9, 5, 6, 7},
        {4, 0, 1, 2, 3, 9, 5, 6, 7, 8},
        {5, 9, 8, 7, 6, 0, 4, 3, 2, 1},
        {6, 5, 9, 8, 7, 1, 0, 4, 3, 2},
        {7, 6, 5, 9, 8, 2, 1, 0, 4, 3},
        {8, 7, 6, 5, 9, 3, 2, 1, 0, 4},
        {9, 8, 7, 6, 5, 4, 3, 2, 1, 0}
    };

    // Powers p^i of the permutation (0)(1 5 8 9 4 2 7 0->...)(3 6)
    constexpr int VERHOEFF_P[8][10] = {
        {0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
        {1, 5, 7, 6, 2, 8, 3, 0, 9, 4},
        {5, 8, 0, 3, 7, 9, 6, 1, 4, 2},
        {8, 9, 1, 6, 0, 4, 3, 5, 2, 7},
        {9, 4, 5, 3, 1, 2, 6, 8, 7, 0},
        {4, 2, 8, 6, 5, 7, 3, 9, 0, 1},
        {2, 7, 9, 3, 8, 0, 6, 4, 1, 5},
        {7, 0, 4, 6, 9, 1, 3, 2, 5, 8}
    };

    constexpr int VERHOEFF_INV[10] = {0, 4, 3, 2, 1, 5, 6, 7, 8, 9};

    char verhoeff_compute(const std::string& payload) {
        int c = 0;
        int n = static_cast<int>(payload.size());
        for (int i = 0; i < n; ++i) {
            int digit = payload[n - 1 - i] - '0';
            c = VERHOEFF_D[c][VERHOEFF_P[(i + 1) % 8][digit]];
        }
        return static_cast<char>('0' + VERHOEFF_INV[c]);
    }

    bool verhoeff_validate(const std::string& full_number) {
        int c = 0;
        int n = static_cast<int>(full_number.size());
        for (int i = 0; i < n; ++i) {
            int digit = full_number[n - 1 - i] - '0';
            c = VERHOEFF_D[c][VERHOEFF_P[i % 8][digit]];
        }
        return c == 0;
    }

    // Damm order-10 totally anti-symmetric quasigroup table
    constexpr int DAMM_Q[10][10] = {
        {0, 3, 1, 7, 5, 9, 8, 6, 4, 2},
        {7, 0, 9, 2, 1, 5, 4, 8, 6, 3},
        {4, 2, 0, 6, 8, 7, 1, 3, 5, 9},
        {1, 7, 5, 0, 9, 8, 3, 4, 2, 6},
        {6, 1, 2, 3, 0, 4, 5, 9, 7, 8},
        {3, 6, 7, 4, 2, 0, 9, 5, 8, 1},
        {5, 8, 6, 9, 7, 2, 0, 1, 3, 4},
        {8, 9, 4, 5, 3, 6, 2, 0, 1, 7},
        {9, 4, 3, 8, 6, 1, 7, 2, 0, 5},
        {2, 5, 8, 1, 4, 3, 6, 7, 9, 0}
    };

    char damm_compute(const std::string& payload) {
        int interim = 0;
        for (char ch : payload) interim = DAMM_Q[interim][ch - '0'];
        return static_cast<char>('0' + interim);
    }

    bool damm_validate(const std::string& full_number) {
        int interim = 0;
        for (char ch : full_number) interim = DAMM_Q[interim][ch - '0'];
        return interim == 0;
    }

} // namespace check_digits

int main() {
    using namespace check_digits;
    std::cout << "============================================================\n";
    std::cout << "          Verhoeff (D5) and Damm Quasigroup Check Digits\n";
    std::cout << "============================================================\n\n";

    // Famous textbook test vectors: Verhoeff("236") = '3' -> "2363", Damm("572") = '4' -> "5724"
    std::string v_full = std::string("236") + verhoeff_compute("236");
    std::string d_full = std::string("572") + damm_compute("572");
    std::cout << "Verhoeff(\"236\") -> \"" << v_full << "\" (expected \"2363\", valid="
              << (verhoeff_validate(v_full) ? "yes" : "no") << ")\n";
    std::cout << "Damm(\"572\")     -> \"" << d_full << "\" (expected \"5724\", valid="
              << (damm_validate(d_full) ? "yes" : "no") << ")\n";

    bool ok = (v_full == "2363" && d_full == "5724" &&
               verhoeff_validate(v_full) && damm_validate(d_full));

    // Exhaustively test all single-digit substitutions and all adjacent transpositions
    // (including "09" <-> "90") across 200 multi-digit payloads
    int single_tested = 0, transp_tested = 0;
    for (int id = 100000; id < 100200 && ok; ++id) {
        std::string payload = std::to_string(id) + "0990";
        std::string code_v = payload + verhoeff_compute(payload);
        std::string code_d = payload + damm_compute(payload);
        if (!verhoeff_validate(code_v) || !damm_validate(code_d)) ok = false;

        // Every single-digit replacement must be rejected
        for (size_t pos = 0; pos < code_v.size(); ++pos) {
            for (char ch = '0'; ch <= '9'; ++ch) {
                if (ch != code_v[pos]) {
                    std::string bad = code_v;
                    bad[pos] = ch;
                    if (verhoeff_validate(bad)) ok = false;
                    ++single_tested;
                }
                if (ch != code_d[pos]) {
                    std::string bad = code_d;
                    bad[pos] = ch;
                    if (damm_validate(bad)) ok = false;
                }
            }
        }
        // Every adjacent transposition of distinct digits must be rejected
        for (size_t pos = 0; pos + 1 < code_v.size(); ++pos) {
            if (code_v[pos] != code_v[pos + 1]) {
                std::string bad = code_v;
                std::swap(bad[pos], bad[pos + 1]);
                if (verhoeff_validate(bad)) ok = false;
                ++transp_tested;
            }
            if (code_d[pos] != code_d[pos + 1]) {
                std::string bad = code_d;
                std::swap(bad[pos], bad[pos + 1]);
                if (damm_validate(bad)) ok = false;
            }
        }
    }

    std::cout << "\nTested " << single_tested << " single-digit errors & " << transp_tested
              << " adjacent transpositions (including 09 <-> 90).\n";
    std::cout << "100% single-digit & transposition error detection: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
