// Read one line. Split it into as many parts as possible so that every byte
// appears in only one part. Print the part lengths. Time O(n).
#include <algorithm>
#include <array>
#include <iostream>
#include <string>

int main() {
    std::string line;
    if (!std::getline(std::cin, line)) return 1;
    std::array<std::size_t, 256> last{};
    for (std::size_t i = 0; i < line.size(); ++i)
        last[static_cast<unsigned char>(line[i])] = i;
    std::size_t start = 0, end = 0;
    for (std::size_t i = 0; i < line.size(); ++i) {
        end = std::max(end, last[static_cast<unsigned char>(line[i])]);
        if (i == end) {
            std::cout << (start ? " " : "") << i - start + 1;
            start = i + 1;
        }
    }
    std::cout << '\n';
}
