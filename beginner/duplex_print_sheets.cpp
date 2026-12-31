// Read document count and page counts. Each document starts on a fresh sheet.
// Print the sheets required when printing on both sides.
#include <iostream>

int main() {
    int count;
    if (!(std::cin >> count) || count < 0) return 1;
    long long sheets = 0;
    for (int i = 0; i < count; ++i) {
        int pages;
        if (!(std::cin >> pages) || pages < 0) return 1;
        sheets += pages / 2 + pages % 2;
    }
    std::cout << sheets << '\n';
}
