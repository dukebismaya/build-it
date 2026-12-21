// Read one line of A/B point winners in a single standard tennis game.
// Print the final score, or INVALID if the input continues after game point
// has been won. An empty line represents the start of the game.
#include <iostream>
#include <string>

int main() {
    std::string points;
    if (!std::getline(std::cin, points)) return 1;
    std::size_t a = 0, b = 0;
    auto won = [](std::size_t x, std::size_t y) {
        return x >= 4 && x > y && x - y >= 2;
    };
    for (char point : points) {
        if ((point != 'A' && point != 'B') || won(a, b) || won(b, a)) {
            std::cout << "INVALID\n";
            return 0;
        }
        if (point == 'A') ++a;
        else ++b;
    }
    const char* scores[] = {"0", "15", "30", "40"};
    if (won(a, b)) std::cout << "GAME A\n";
    else if (won(b, a)) std::cout << "GAME B\n";
    else if (a < 3 || b < 3) std::cout << scores[a] << '-' << scores[b] << '\n';
    else if (a == b) std::cout << "DEUCE\n";
    else std::cout << (a > b ? "ADVANTAGE A\n" : "ADVANTAGE B\n");
}
