// Read exponent e (0..10) and a missing cell (zero-based row and column) on a
// 2^e square board. Print 0 for the hole and a common positive ID for each
// L-tromino. Each quadrant recurses with one real or newly covered hole.
#include <array>
#include <iostream>
#include <utility>
#include <vector>

using Board = std::vector<std::vector<int>>;
using Cell = std::pair<int, int>;

void tile(Board& board, int top, int left, int size, Cell hole, int& id) {
    if (size == 1) return;
    int half = size / 2;
    int midRow = top + half, midCol = left + half;
    int quadrant = 2 * (hole.first >= midRow) + (hole.second >= midCol);
    std::array<Cell, 4> holes;
    ++id;
    for (int q = 0; q < 4; ++q) {
        if (q == quadrant) holes[q] = hole;
        else {
            int r = midRow - 1 + q / 2, c = midCol - 1 + q % 2;
            board[r][c] = id;
            holes[q] = {r, c};
        }
    }
    for (int q = 0; q < 4; ++q)
        tile(board, top + (q / 2) * half, left + (q % 2) * half, half, holes[q], id);
}

int main() {
    int exponent, r, c;
    if (!(std::cin >> exponent >> r >> c) || exponent < 0 || exponent > 10) return 1;
    int size = 1 << exponent;
    if (r < 0 || r >= size || c < 0 || c >= size) return 1;
    Board board(size, std::vector<int>(size));
    int id = 0;
    tile(board, 0, 0, size, {r, c}, id);
    for (const auto& row : board) {
        for (int i = 0; i < size; ++i) std::cout << (i ? " " : "") << row[i];
        std::cout << '\n';
    }
}
