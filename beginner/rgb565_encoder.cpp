// Read red, green and blue (0..255). Keep their top 5, 6 and 5 bits
// respectively and print the packed RGB565 word in four uppercase hex digits.
#include <iomanip>
#include <iostream>

int main() {
    int r, g, b;
    if (!(std::cin >> r >> g >> b) || r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255)
        return 1;
    int packed = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
    std::cout << std::uppercase << std::hex << std::setw(4) << std::setfill('0') << packed << '\n';
}
