// Read two equal-length digit strings: secret and guess. Print the number of
// exact matches (bulls) and misplaced matches (cows). Example: 1123 0111 -> 1 1.
#include <algorithm>
#include <array>
#include <iostream>
#include <string>

int main() {
    std::string secret, guess;
    if (!(std::cin >> secret >> guess) || secret.size() != guess.size() ||
        secret.find_first_not_of("0123456789") != std::string::npos ||
        guess.find_first_not_of("0123456789") != std::string::npos) return 1;
    std::array<std::size_t, 10> needed{}, offered{};
    std::size_t bulls = 0, cows = 0;
    for (std::size_t i = 0; i < secret.size(); ++i) {
        if (secret[i] == guess[i]) ++bulls;
        else {
            ++needed[secret[i] - '0'];
            ++offered[guess[i] - '0'];
        }
    }
    for (int digit = 0; digit < 10; ++digit) cows += std::min(needed[digit], offered[digit]);
    std::cout << bulls << ' ' << cows << '\n';
}
