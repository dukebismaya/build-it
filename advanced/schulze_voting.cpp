// Read candidate count n, then an n by n matrix: entry (i,j) counts voters
// preferring i to j. Use winning votes as path strengths. Print all unbeaten
// candidates (1-based, ascending). Time O(n^3), space O(n^2).
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 1) return 1;
    std::vector<std::vector<int>> votes(n, std::vector<int>(n));
    for (auto& row : votes)
        for (int& value : row)
            if (!(std::cin >> value) || value < 0) return 1;
    auto strength = votes;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (votes[i][j] <= votes[j][i]) strength[i][j] = 0;
    for (int via = 0; via < n; ++via)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                strength[i][j] = std::max(strength[i][j], std::min(strength[i][via], strength[via][j]));

    bool first = true;
    for (int i = 0; i < n; ++i) {
        bool unbeaten = true;
        for (int j = 0; j < n; ++j)
            if (strength[j][i] > strength[i][j]) unbeaten = false;
        if (unbeaten) {
            std::cout << (first ? "" : " ") << i + 1;
            first = false;
        }
    }
    std::cout << '\n';
}
