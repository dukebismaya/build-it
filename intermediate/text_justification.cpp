// Read a positive width and whitespace-separated words (each at most that wide).
// Pack lines greedily. Spread extra spaces left to right. The last line and
// single-word lines are left-aligned. All output lines have exactly width bytes.
#include <iostream>
#include <string>
#include <vector>

void printLine(const std::vector<std::string>& words, std::size_t letters,
               std::size_t width, bool last) {
    const auto gaps = words.size() - 1;
    if (last || gaps == 0) {
        for (std::size_t i = 0; i < words.size(); ++i)
            std::cout << (i ? " " : "") << words[i];
        std::cout << std::string(width - letters - gaps, ' ');
    } else {
        const auto spaces = width - letters;
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (i > 0) std::cout << std::string(spaces / gaps + (i <= spaces % gaps), ' ');
            std::cout << words[i];
        }
    }
    std::cout << '\n';
}

int main() {
    int limit;
    if (!(std::cin >> limit) || limit < 1) return 1;
    const auto width = static_cast<std::size_t>(limit);
    std::vector<std::string> line;
    std::size_t letters = 0;
    std::string word;
    while (std::cin >> word) {
        if (word.size() > width) return 1;
        if (letters + line.size() + word.size() > width) {
            printLine(line, letters, width, false);
            line.clear();
            letters = 0;
        }
        line.push_back(word);
        letters += word.size();
    }
    if (!line.empty()) printLine(line, letters, width, true);
}
