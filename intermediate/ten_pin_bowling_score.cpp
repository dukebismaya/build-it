// Read pin counts for the rolls of one complete ten-pin game, separated by
// whitespace. Print the score, or INVALID for an impossible or incomplete game.
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

bool scoreGame(const std::vector<int>& rolls, int& score) {
    std::size_t i = 0;
    for (int frame = 1; frame < 10; ++frame) {
        if (i + 1 >= rolls.size()) return false;
        int first = rolls[i], second = rolls[i + 1];
        if (first == 10) {
            if (i + 2 >= rolls.size()) return false;
            score += 10 + second + rolls[i + 2];
            ++i;
        } else {
            if (first + second > 10) return false;
            score += first + second;
            if (first + second == 10) {
                if (i + 2 >= rolls.size()) return false;
                score += rolls[i + 2];
            }
            i += 2;
        }
    }
    if (i + 1 >= rolls.size()) return false;
    int first = rolls[i], second = rolls[i + 1];
    if (first != 10 && first + second > 10) return false;
    bool bonus = first + second >= 10;
    if (rolls.size() - i != (bonus ? 3u : 2u)) return false;
    int third = bonus ? rolls[i + 2] : 0;
    // After a tenth-frame strike, two bonus rolls share a rack unless the
    // first bonus is also a strike.
    if (first == 10 && second < 10 && second + third > 10) return false;
    score += first + second + third;
    return true;
}

int main() {
    std::vector<int> rolls;
    std::string token;
    while (std::cin >> token) {
        std::istringstream input(token);
        int pins;
        if (!(input >> pins) || !input.eof() || pins < 0 || pins > 10 || rolls.size() >= 21) {
            std::cout << "INVALID\n";
            return 0;
        }
        rolls.push_back(pins);
    }
    int score = 0;
    if (scoreGame(rolls, score)) std::cout << score << '\n';
    else std::cout << "INVALID\n";
}
