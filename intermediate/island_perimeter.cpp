// Read height, width and rows of 0 (water) and 1 (land), without separators.
// Print the total land perimeter, including lake shores and disconnected islands.
// O(height * width) time and O(width) space.
#include <iostream>
#include <string>

int main() {
    int height, width;
    if (!(std::cin >> height >> width) || height < 1 || width < 1) return 1;
    std::string above(width, '0');
    unsigned long long perimeter = 0;
    for (int r = 0; r < height; ++r) {
        std::string row;
        if (!(std::cin >> row) || row.size() != above.size() ||
            row.find_first_not_of("01") != std::string::npos) return 1;
        for (int c = 0; c < width; ++c) {
            if (row[c] == '0') continue;
            perimeter += 4;
            if (above[c] == '1') perimeter -= 2;
            if (c > 0 && row[c - 1] == '1') perimeter -= 2;
        }
        above.swap(row);
    }
    std::cout << perimeter << '\n';
}
