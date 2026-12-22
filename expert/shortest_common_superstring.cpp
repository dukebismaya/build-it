// Read n (0..16) and n whitespace-separated strings of at most 100 bytes.
// Print one shortest string containing every input as a substring.
// Remove contained words, then maximize saved overlap with subset DP.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0 || n > 16) return 1;
    std::vector<std::string> input(n), words;
    for (auto& word : input)
        if (!(std::cin >> word) || word.size() > 100) return 1;
    std::sort(input.begin(), input.end());
    input.erase(std::unique(input.begin(), input.end()), input.end());
    for (const auto& word : input) {
        bool contained = std::any_of(input.begin(), input.end(), [&](const auto& other) {
            return other.size() > word.size() && other.find(word) != std::string::npos;
        });
        if (!contained) words.push_back(word);
    }
    n = static_cast<int>(words.size());
    if (n == 0) {
        std::cout << '\n';
        return 0;
    }
    std::vector<std::vector<int>> overlap(n, std::vector<int>(n));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            auto k = std::min(words[i].size(), words[j].size());
            while (k > 0 && words[i].compare(words[i].size() - k, k, words[j], 0, k) != 0) --k;
            overlap[i][j] = static_cast<int>(k);
        }
    }
    int states = 1 << n;
    std::vector<std::vector<int>> saved(states, std::vector<int>(n, -1));
    std::vector<std::vector<int>> parent(states, std::vector<int>(n, -1));
    for (int i = 0; i < n; ++i) saved[1 << i][i] = 0;
    for (int mask = 1; mask < states; ++mask) {
        for (int last = 0; last < n; ++last) {
            if (saved[mask][last] < 0) continue;
            for (int next = 0; next < n; ++next) {
                if (mask & (1 << next)) continue;
                int extended = mask | (1 << next);
                int score = saved[mask][last] + overlap[last][next];
                if (score > saved[extended][next]) {
                    saved[extended][next] = score;
                    parent[extended][next] = last;
                }
            }
        }
    }
    int mask = states - 1;
    int last = static_cast<int>(std::max_element(saved[mask].begin(), saved[mask].end()) - saved[mask].begin());
    std::vector<int> order;
    while (last != -1) {
        order.push_back(last);
        int previous = parent[mask][last];
        mask ^= 1 << last;
        last = previous;
    }
    std::reverse(order.begin(), order.end());
    std::cout << words[order.front()];
    for (int i = 1; i < n; ++i)
        std::cout << words[order[i]].substr(overlap[order[i - 1]][order[i]]);
    std::cout << '\n';
}
