// Convert a positive 64-bit signed column number to its spreadsheet label.
// Example: 28 -> AB
#include <algorithm>
#include <iostream>
#include <string>

int main() {
    long long column;
    if (!(std::cin >> column) || column < 1) {
        std::cerr << "Enter a positive column number.\n";
        return 1;
    }
    std::string label;
    while (column > 0) {
        --column;  // Spreadsheet digits run from A=1 through Z=26.
        label.push_back(static_cast<char>('A' + column % 26));
        column /= 26;
    }
    std::reverse(label.begin(), label.end());
    std::cout << label << '\n';
}
