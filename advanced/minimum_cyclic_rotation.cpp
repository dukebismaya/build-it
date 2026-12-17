// Read one line and print its lexicographically smallest cyclic rotation
// (unsigned byte order). Time O(n), auxiliary space O(1) beyond the input.
#include <algorithm>
#include <iostream>
#include <string>

int main() {
    std::string line;
    if (!std::getline(std::cin, line)) return 1;
    const std::size_t n = line.size();
    std::size_t i = 0, j = 1, matched = 0;
    while (i < n && j < n && matched < n) {
        unsigned char a = line[(i + matched) % n];
        unsigned char b = line[(j + matched) % n];
        if (a == b) {
            ++matched;
            continue;
        }
        // Each start in the losing prefix has a better shifted counterpart.
        if (a > b) {
            i += matched + 1;
            if (i == j) ++i;
        } else {
            j += matched + 1;
            if (i == j) ++j;
        }
        matched = 0;
    }
    std::size_t start = std::min(i, j);
    std::cout.write(line.data() + start, n - start);
    std::cout.write(line.data(), start);
    std::cout << '\n';
}
