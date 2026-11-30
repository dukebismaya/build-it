/*
 * ============================================================
 *            Piece Table Text Editor Buffer (VS Code)
 * ============================================================
 *
 * Description:
 *   The Piece Table (Charles Simonyi, Bravo editor 1974; used in
 *   VS Code, AbiWord, and MS Word) represents an editable document
 *   without ever copying or shifting the original file buffer:
 *
 *     - `original_`: read-only buffer containing the initial file.
 *     - `add_`: append-only buffer where all newly typed text is
 *       appended.
 *     - `pieces_`: sequence of spans `{is_add, offset, length}`
 *       whose concatenation forms the current logical document!
 *
 *   Operations:
 *     - `insert(pos, text)`: appends `text` to `add_`, splits the
 *       piece covering `pos` into at most two pieces, and inserts
 *       a new piece pointing to the appended slice in `add_`.
 *     - `erase(pos, len)`: trims or removes the pieces overlapping
 *       `[pos, pos + len)` without touching `original_` or `add_`!
 *     - Because `original_` and `add_` are append-only/immutable,
 *       `undo()` and `redo()` only need to snapshot/restore the
 *       lightweight descriptor vector `pieces_`!
 *
 * Complexity:
 *   insert / erase: O(P) where P is the number of active pieces
 *   undo / redo:    O(P) metadata copy (zero text characters copied!)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>

namespace piece_table {

    class PieceTable {
        struct Piece {
            bool in_add;
            size_t offset;
            size_t length;
        };

        std::string original_;
        std::string add_;
        std::vector<Piece> pieces_;
        size_t total_len_ = 0;

        std::vector<std::vector<Piece>> undo_stack_;
        std::vector<std::vector<Piece>> redo_stack_;

        void save_history() {
            undo_stack_.push_back(pieces_);
            redo_stack_.clear();
        }

        void recompute_len() {
            total_len_ = 0;
            for (const auto& p : pieces_) total_len_ += p.length;
        }

        const std::string& buffer_of(const Piece& p) const {
            return p.in_add ? add_ : original_;
        }

    public:
        explicit PieceTable(std::string initial_content)
            : original_(std::move(initial_content)) {
            if (!original_.empty()) {
                pieces_.push_back({false, 0, original_.size()});
                total_len_ = original_.size();
            }
        }

        size_t size() const { return total_len_; }
        size_t piece_count() const { return pieces_.size(); }

        void insert(size_t pos, const std::string& text) {
            if (text.empty()) return;
            save_history();
            size_t add_off = add_.size();
            add_ += text;
            Piece new_piece{true, add_off, text.size()};

            size_t cur = 0;
            std::vector<Piece> next;
            next.reserve(pieces_.size() + 2);
            bool inserted = false;

            for (const auto& p : pieces_) {
                if (!inserted && pos <= cur + p.length) {
                    size_t left_len = pos - cur;
                    size_t right_len = p.length - left_len;
                    if (left_len > 0)
                        next.push_back({p.in_add, p.offset, left_len});
                    // Coalesce contiguous appends to the previous piece if possible
                    if (!next.empty() && next.back().in_add &&
                        next.back().offset + next.back().length == new_piece.offset) {
                        next.back().length += new_piece.length;
                    } else {
                        next.push_back(new_piece);
                    }
                    if (right_len > 0)
                        next.push_back({p.in_add, p.offset + left_len, right_len});
                    inserted = true;
                } else {
                    next.push_back(p);
                }
                cur += p.length;
            }
            if (!inserted) next.push_back(new_piece);
            pieces_.swap(next);
            total_len_ += text.size();
        }

        void erase(size_t pos, size_t len) {
            if (len == 0 || pos >= total_len_) return;
            len = std::min(len, total_len_ - pos);
            save_history();

            size_t del_start = pos, del_end = pos + len, cur = 0;
            std::vector<Piece> next;
            for (const auto& p : pieces_) {
                size_t p_start = cur, p_end = cur + p.length;
                if (p_end <= del_start || p_start >= del_end) {
                    next.push_back(p);
                } else {
                    if (p_start < del_start) {
                        size_t left_len = del_start - p_start;
                        next.push_back({p.in_add, p.offset, left_len});
                    }
                    if (p_end > del_end) {
                        size_t cut = del_end - p_start;
                        next.push_back({p.in_add, p.offset + cut, p_end - del_end});
                    }
                }
                cur = p_end;
            }
            pieces_.swap(next);
            total_len_ -= len;
        }

        bool undo() {
            if (undo_stack_.empty()) return false;
            redo_stack_.push_back(std::move(pieces_));
            pieces_ = std::move(undo_stack_.back());
            undo_stack_.pop_back();
            recompute_len();
            return true;
        }

        bool redo() {
            if (redo_stack_.empty()) return false;
            undo_stack_.push_back(std::move(pieces_));
            pieces_ = std::move(redo_stack_.back());
            redo_stack_.pop_back();
            recompute_len();
            return true;
        }

        std::string to_string() const {
            std::string out;
            out.reserve(total_len_);
            for (const auto& p : pieces_)
                out.append(buffer_of(p), p.offset, p.length);
            return out;
        }
    };

} // namespace piece_table

int main() {
    using piece_table::PieceTable;
    std::cout << "============================================================\n";
    std::cout << "            Piece Table Text Editor Buffer (VS Code)\n";
    std::cout << "============================================================\n\n";

    PieceTable doc("Hello world!");
    doc.insert(5, ", brave new");
    std::cout << "After insert: \"" << doc.to_string() << "\" (" << doc.piece_count() << " pieces)\n";
    doc.erase(5, 7); // remove ", brave"
    std::cout << "After erase : \"" << doc.to_string() << "\" (" << doc.piece_count() << " pieces)\n";
    doc.undo();
    std::cout << "After undo  : \"" << doc.to_string() << "\"\n";
    doc.redo();
    std::cout << "After redo  : \"" << doc.to_string() << "\"\n";

    std::mt19937 rng(2026);
    std::string ref = "Initial document body for randomized Piece Table verification.";
    PieceTable pt(ref);
    std::vector<std::string> history;
    bool ok = true;

    for (int op = 0; op < 1500 && ok; ++op) {
        int act = rng() % 10;
        if (act < 5) {
            size_t pos = rng() % (ref.size() + 1);
            std::string ins = "edit_" + std::to_string(op) + "_";
            history.push_back(ref);
            ref.insert(pos, ins);
            pt.insert(pos, ins);
        } else if (act < 8 && !ref.empty()) {
            size_t pos = rng() % ref.size();
            size_t len = 1 + (rng() % std::min<size_t>(20, ref.size() - pos));
            history.push_back(ref);
            ref.erase(pos, len);
            pt.erase(pos, len);
        } else if (!history.empty()) {
            pt.undo();
            if (pt.to_string() != history.back()) ok = false;
            pt.redo();
        }
        if (pt.to_string() != ref || pt.size() != ref.size()) ok = false;
    }

    std::cout << "\nRandom edit session (1,500 insert/erase/undo/redo ops) vs std::string: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
