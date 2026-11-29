/*
 * ============================================================
 *     CDCL Boolean SAT Solver (2-Watched Literals & 1-UIP)
 * ============================================================
 *
 * Description:
 *   Modern SAT solvers (MiniSat, Chaff, Glucose, Kissat) are built
 *   on Conflict-Driven Clause Learning (CDCL, Marques-Silva &
 *   Sakallah 1999; Moskewicz et al. 2001):
 *
 *     1. Two-Watched-Literals Unit Propagation (BCP):
 *        Each clause of length >= 2 watches only its first two
 *        literals (c[0], c[1]). When literal L becomes FALSE, we
 *        only inspect clauses watching ~L and look for a non-false
 *        replacement literal c[k] (k >= 2) to swap into c[0]/c[1].
 *        No watch pointers need to be unlinked during backtracking!
 *
 *     2. Implication Graph & First-UIP (1-UIP) Conflict Analysis:
 *        When a watched clause falsifies all its literals at decision
 *        level > 0, we resolve the conflicting clause backwards along
 *        the trail using the antecedent reason clauses until ONLY ONE
 *        literal from the current decision level remains (the First
 *        Unique Implication Point).
 *
 *     3. Non-Chronological Backjumping & VSIDS Activity Bumping:
 *        The learned 1-UIP clause becomes an asserting unit clause
 *        at the second-highest decision level in the clause, allowing
 *        the solver to backjump directly across multiple levels and
 *        bump variable activity scores.
 *
 * Complexity:
 *   Solves structured and random 3-SAT / Pigeonhole / Graph Coloring
 *   CNF formulas orders of magnitude faster than naive DPLL.
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

namespace cdcl_sat {

    // Literals for variable v in 0..num_vars-1: positive = 2*v, negative = 2*v + 1, negation = lit ^ 1
    class CDCLSolver {
        int n_vars_;
        std::vector<std::vector<int>> clauses_;
        std::vector<std::vector<int>> watches_; // watches_[lit] = list of clause indices watching `lit`
        std::vector<int> assign_;               // -1 = unassigned, 0 = false, 1 = true
        std::vector<int> level_;                // decision level of variable
        std::vector<int> reason_;               // antecedent clause index (-1 if decision)
        std::vector<int> trail_;
        std::vector<int> trail_lim_;            // trail index at start of each decision level
        std::vector<double> activity_;
        double var_inc_ = 1.0;
        size_t qhead_ = 0;
        bool unsat_at_root_ = false;

        int lit_value(int lit) const {
            int v = assign_[lit >> 1];
            if (v == -1) return -1;
            return v ^ (lit & 1);
        }

        int current_level() const { return static_cast<int>(trail_lim_.size()); }

        void enqueue(int lit, int reason_clause) {
            int var = lit >> 1;
            assign_[var] = (lit & 1) ? 0 : 1;
            level_[var] = current_level();
            reason_[var] = reason_clause;
            trail_.push_back(lit);
        }

        // Returns conflicting clause index, or -1 if no conflict
        int propagate() {
            while (qhead_ < trail_.size()) {
                int p = trail_[qhead_++];
                int false_lit = p ^ 1;
                auto& ws = watches_[false_lit];
                size_t j = 0;
                int conflict = -1;

                for (size_t i = 0; i < ws.size(); ++i) {
                    int cid = ws[i];
                    auto& c = clauses_[cid];
                    if (c[0] == false_lit) std::swap(c[0], c[1]);
                    if (lit_value(c[0]) == 1) {
                        ws[j++] = cid;
                        continue;
                    }
                    // Look for a non-false replacement watch in c[2..]
                    bool found_new = false;
                    for (size_t k = 2; k < c.size(); ++k) {
                        if (lit_value(c[k]) != 0) {
                            std::swap(c[1], c[k]);
                            watches_[c[1]].push_back(cid);
                            found_new = true;
                            break;
                        }
                    }
                    if (found_new) continue;

                    ws[j++] = cid;
                    if (lit_value(c[0]) == 0) {
                        conflict = cid;
                        for (++i; i < ws.size(); ++i) ws[j++] = ws[i];
                        break;
                    } else {
                        enqueue(c[0], cid);
                    }
                }
                ws.resize(j);
                if (conflict != -1) return conflict;
            }
            return -1;
        }

        void backtrack_to(int target_level) {
            if (current_level() <= target_level) return;
            size_t lim = trail_lim_[target_level];
            for (size_t i = lim; i < trail_.size(); ++i) {
                int var = trail_[i] >> 1;
                assign_[var] = -1;
                reason_[var] = -1;
            }
            trail_.resize(lim);
            trail_lim_.resize(target_level);
            qhead_ = trail_.size();
        }

        // First-UIP conflict analysis: returns {learned_clause, backtrack_level}
        std::pair<std::vector<int>, int> analyze_conflict(int conflict_cid) {
            std::vector<int> learned = {-1}; // slot 0 reserved for the 1-UIP asserting literal
            std::vector<bool> seen(n_vars_, false);
            int path_c = 0;
            int p = -1;
            int idx = static_cast<int>(trail_.size()) - 1;
            int cur_cid = conflict_cid;

            do {
                const auto& c = clauses_[cur_cid];
                for (size_t k = (p == -1 ? 0 : 1); k < c.size(); ++k) {
                    int q = c[k];
                    int v = q >> 1;
                    if (!seen[v] && level_[v] > 0) {
                        seen[v] = true;
                        activity_[v] += var_inc_;
                        if (level_[v] >= current_level())
                            ++path_c;
                        else
                            learned.push_back(q);
                    }
                }
                while (!seen[trail_[idx] >> 1]) --idx;
                p = trail_[idx--];
                cur_cid = reason_[p >> 1];
                seen[p >> 1] = false;
                --path_c;
            } while (path_c > 0);

            learned[0] = p ^ 1; // 1-UIP literal

            // Put literal with second-highest decision level at learned[1] for valid watch
            int bt_level = 0;
            if (learned.size() > 1) {
                size_t max_i = 1;
                for (size_t i = 2; i < learned.size(); ++i)
                    if (level_[learned[i] >> 1] > level_[learned[max_i] >> 1]) max_i = i;
                std::swap(learned[1], learned[max_i]);
                bt_level = level_[learned[1] >> 1];
            }
            var_inc_ *= 1.05;
            return {learned, bt_level};
        }

        int pick_branch_lit() const {
            int best_v = -1;
            double best_act = -1.0;
            for (int v = 0; v < n_vars_; ++v) {
                if (assign_[v] == -1 && activity_[v] > best_act) {
                    best_act = activity_[v];
                    best_v = v;
                }
            }
            return (best_v == -1) ? -1 : (2 * best_v);
        }

    public:
        int learned_clauses = 0;

        explicit CDCLSolver(int num_vars)
            : n_vars_(num_vars), watches_(2 * num_vars),
              assign_(num_vars, -1), level_(num_vars, 0),
              reason_(num_vars, -1), activity_(num_vars, 0.0) {}

        // Clause of signed 1-based DIMACS literals (+v or -v)
        void add_clause(const std::vector<int>& dimacs_lits) {
            std::vector<int> c;
            for (int d : dimacs_lits) {
                int v = std::abs(d) - 1;
                int lit = (d > 0) ? (2 * v) : (2 * v + 1);
                c.push_back(lit);
                activity_[v] += 1.0;
            }
            // Deduplicate and check tautology
            std::sort(c.begin(), c.end());
            c.erase(std::unique(c.begin(), c.end()), c.end());
            for (size_t i = 1; i < c.size(); ++i)
                if ((c[i] ^ c[i - 1]) == 1) return; // tautological clause

            if (c.empty()) { unsat_at_root_ = true; return; }
            if (c.size() == 1) {
                int val = lit_value(c[0]);
                if (val == 0) unsat_at_root_ = true;
                else if (val == -1) enqueue(c[0], -1);
                return;
            }
            int cid = static_cast<int>(clauses_.size());
            clauses_.push_back(c);
            watches_[c[0]].push_back(cid);
            watches_[c[1]].push_back(cid);
        }

        bool solve() {
            if (unsat_at_root_) return false;
            if (propagate() != -1) return false;

            for (;;) {
                int conflict = propagate();
                if (conflict != -1) {
                    if (current_level() == 0) return false;
                    auto [learned, bt_level] = analyze_conflict(conflict);
                    backtrack_to(bt_level);
                    ++learned_clauses;
                    if (learned.size() == 1) {
                        enqueue(learned[0], -1);
                    } else {
                        int cid = static_cast<int>(clauses_.size());
                        clauses_.push_back(learned);
                        watches_[learned[0]].push_back(cid);
                        watches_[learned[1]].push_back(cid);
                        enqueue(learned[0], cid);
                    }
                } else {
                    int next_lit = pick_branch_lit();
                    if (next_lit == -1) return true; // all variables assigned!
                    trail_lim_.push_back(static_cast<int>(trail_.size()));
                    enqueue(next_lit, -1);
                }
            }
        }

        std::vector<bool> model() const {
            std::vector<bool> m(n_vars_, false);
            for (int v = 0; v < n_vars_; ++v) m[v] = (assign_[v] == 1);
            return m;
        }
    };

    bool verify_model(const std::vector<std::vector<int>>& cnf, const std::vector<bool>& model) {
        for (const auto& cl : cnf) {
            bool sat = false;
            for (int d : cl) {
                bool val = model[std::abs(d) - 1];
                if ((d > 0 && val) || (d < 0 && !val)) { sat = true; break; }
            }
            if (!sat) return false;
        }
        return true;
    }

} // namespace cdcl_sat

int main() {
    using namespace cdcl_sat;
    std::cout << "============================================================\n";
    std::cout << "     CDCL Boolean SAT Solver (2-Watched Literals & 1-UIP)\n";
    std::cout << "============================================================\n\n";

    // Test 1: Unsatisfiable Pigeonhole Principle PHP(5 pigeons, 4 holes) -> 20 variables
    {
        int P = 5, H = 4;
        CDCLSolver php(P * H);
        auto var = [&](int p, int h) { return p * H + h + 1; };
        for (int p = 0; p < P; ++p) {
            std::vector<int> cl;
            for (int h = 0; h < H; ++h) cl.push_back(var(p, h));
            php.add_clause(cl);
        }
        for (int h = 0; h < H; ++h)
            for (int p1 = 0; p1 < P; ++p1)
                for (int p2 = p1 + 1; p2 < P; ++p2)
                    php.add_clause({-var(p1, h), -var(p2, h)});

        bool sat = php.solve();
        std::cout << "Pigeonhole PHP(5 pigeons, 4 holes): " << (sat ? "SAT" : "UNSAT")
                  << " (learned " << php.learned_clauses << " 1-UIP conflict clauses)\n";
    }

    // Test 2: 200 random 3-SAT formulas cross-checked against 2^N truth-table brute force
    std::mt19937 rng(2026);
    bool ok = true;
    int sat_count = 0, unsat_count = 0;
    for (int trial = 0; trial < 200 && ok; ++trial) {
        int n = 10, m = 35 + (rng() % 20); // near 3-SAT phase transition (~4.26 * N)
        CDCLSolver solver(n);
        std::vector<std::vector<int>> cnf;
        for (int i = 0; i < m; ++i) {
            std::vector<int> cl(3);
            for (int k = 0; k < 3; ++k) {
                int v = 1 + (rng() % n);
                cl[k] = (rng() & 1) ? v : -v;
            }
            cnf.push_back(cl);
            solver.add_clause(cl);
        }
        bool got_sat = solver.solve();
        if (got_sat) {
            ++sat_count;
            if (!verify_model(cnf, solver.model())) ok = false;
        } else {
            ++unsat_count;
            // Verify UNSAT against all 2^10 = 1024 assignments
            for (int mask = 0; mask < (1 << n); ++mask) {
                std::vector<bool> m_bits(n);
                for (int i = 0; i < n; ++i) m_bits[i] = ((mask >> i) & 1) != 0;
                if (verify_model(cnf, m_bits)) { ok = false; break; }
            }
        }
    }

    std::cout << "200 phase-transition 3-SAT instances (" << sat_count << " SAT, "
              << unsat_count << " UNSAT) vs truth-table oracle: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
