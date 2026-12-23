// Read three lines A, B, target (up to 2000 bytes per source). Print a string
// of A/B choices that builds the target while preserving each source's order,
// or IMPOSSIBLE. Empty lines are valid. Time and space O((|A|+1)(|B|+1)).
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::string a, b, target;
    if (!std::getline(std::cin, a) || !std::getline(std::cin, b) ||
        !std::getline(std::cin, target) || a.size() > 2000 || b.size() > 2000) return 1;
    if (a.size() + b.size() != target.size()) {
        std::cout << "IMPOSSIBLE\n";
        return 0;
    }
    std::vector<std::string> parent(a.size() + 1, std::string(b.size() + 1, '.'));
    parent[0][0] = '*';
    for (std::size_t i = 0; i <= a.size(); ++i) {
        for (std::size_t j = 0; j <= b.size(); ++j) {
            if (i && parent[i - 1][j] != '.' && a[i - 1] == target[i + j - 1]) parent[i][j] = 'A';
            else if (j && parent[i][j - 1] != '.' && b[j - 1] == target[i + j - 1]) parent[i][j] = 'B';
        }
    }
    std::size_t i = a.size(), j = b.size();
    if (parent[i][j] == '.') {
        std::cout << "IMPOSSIBLE\n";
        return 0;
    }
    std::string witness;
    while (i || j) {
        char choice = parent[i][j];
        witness += choice;
        if (choice == 'A') --i;
        else --j;
    }
    std::reverse(witness.begin(), witness.end());
    std::cout << witness << '\n';
}
