// Read start word, target word, dictionary size, and dictionary words. Print
// the shortest number of one-letter changes from start to target, or -1.
// Every intermediate word must be in the supplied dictionary. O(N*L*alphabet).
#include <iostream>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

int main() {
    std::string start, target;
    int n;
    if (!(std::cin >> start >> target >> n) || n < 0 || start.size() != target.size()) return 1;
    std::unordered_set<std::string> words{start, target};
    for (int i = 0; i < n; ++i) {
        std::string word;
        if (!(std::cin >> word) || word.size() != start.size()) return 1;
        words.insert(word);
    }
    std::queue<std::pair<std::string, int>> pending;
    std::unordered_set<std::string> visited{start};
    pending.push({start, 1});
    while (!pending.empty()) {
        auto [word, distance] = pending.front();
        pending.pop();
        if (word == target) return std::cout << distance << '\n', 0;
        for (std::size_t i = 0; i < word.size(); ++i) {
            std::string next = word;
            for (char letter = 'a'; letter <= 'z'; ++letter) {
                next[i] = letter;
                if (words.contains(next) && visited.insert(next).second)
                    pending.push({next, distance + 1});
            }
        }
    }
    std::cout << "-1\n";
}
