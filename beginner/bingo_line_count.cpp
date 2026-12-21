// Read a 5x5 card as five binary strings (1 = marked, 0 = unmarked).
// Print the count of completed rows, columns and full diagonals.
// All cells, including the center, use their supplied marks.
#include <array>
#include <iostream>
#include <string>

int main() {
    std::array<int, 5> columns{};
    int lines = 0, diagonal = 0, reverseDiagonal = 0;
    for (int r = 0; r < 5; ++r) {
        std::string row;
        if (!(std::cin >> row) || row.size() != 5 ||
            row.find_first_not_of("01") != std::string::npos) return 1;
        if (row == "11111") ++lines;
        for (int c = 0; c < 5; ++c) columns[c] += row[c] - '0';
        diagonal += row[r] - '0';
        reverseDiagonal += row[4 - r] - '0';
    }
    for (int marks : columns) lines += marks == 5;
    std::cout << lines + (diagonal == 5) + (reverseDiagonal == 5) << '\n';
}
