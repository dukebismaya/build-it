// Read the page count (1..100000). Print one row per folded sheet, outermost
// first: front left/right, then back left/right. Zero denotes a blank page.
#include <iostream>

int main() {
    int pages;
    if (!(std::cin >> pages) || pages < 1 || pages > 100000) return 1;
    int last = (pages + 3) / 4 * 4;
    auto page = [pages](int p) { return p <= pages ? p : 0; };
    for (int first = 1; first < last; first += 2, last -= 2)
        std::cout << page(last) << ' ' << page(first) << ' '
                  << page(first + 1) << ' ' << page(last - 1) << '\n';
}
