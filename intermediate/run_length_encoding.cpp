// Read one line and print a compact count-character run-length encoding.
// Counts are decimal and adjacent runs always use separate fields, e.g. aaabb -> 3a2b.
#include <iostream>
#include <string>

int main() {
    std::string line;
    if (!std::getline(std::cin, line)) return 1;
    for (std::size_t i = 0; i < line.size();) {
        std::size_t end = i + 1;
        while (end < line.size() && line[end] == line[i]) ++end;
        std::cout << end - i << line[i];
        i = end;
    }
    std::cout << '\n';
}
