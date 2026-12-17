// Read n lowercase words in alien dictionary order. Print the lexicographically
// smallest valid order of the observed letters, or IMPOSSIBLE for a contradiction.
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    bool edge[26][26]{};
    std::array<int, 26> indegree{};
    std::array<bool, 26> present{};
    std::string previous;
    bool possible = true;
    for (int i = 0; i < n; ++i) {
        std::string word;
        if (!(std::cin >> word) || word.find_first_not_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos)
            return 1;
        for (char letter : word) present[letter - 'a'] = true;
        std::size_t k = 0;
        while (k < std::min(previous.size(), word.size()) && previous[k] == word[k]) ++k;
        if (k == word.size() && previous.size() > k) possible = false;
        if (k < previous.size() && k < word.size()) {
            int from = previous[k] - 'a', to = word[k] - 'a';
            if (!edge[from][to]) {
                edge[from][to] = true;
                ++indegree[to];
            }
        }
        previous = word;
    }
    std::priority_queue<int, std::vector<int>, std::greater<int>> ready;
    for (int i = 0; i < 26; ++i)
        if (present[i] && indegree[i] == 0) ready.push(i);
    std::string order;
    while (!ready.empty()) {
        int u = ready.top();
        ready.pop();
        order += static_cast<char>('a' + u);
        for (int v = 0; v < 26; ++v)
            if (edge[u][v] && --indegree[v] == 0) ready.push(v);
    }
    possible = possible && static_cast<int>(order.size()) == std::count(present.begin(), present.end(), true);
    std::cout << (possible ? order : "IMPOSSIBLE") << '\n';
}
