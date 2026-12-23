// Read a positive pixel width and height. Print the reduced aspect ratio
// assuming square pixels. Example: 1920 1080 -> 16:9.
#include <iostream>
#include <numeric>

int main() {
    long long width, height;
    if (!(std::cin >> width >> height) || width <= 0 || height <= 0) return 1;
    long long divisor = std::gcd(width, height);
    std::cout << width / divisor << ':' << height / divisor << '\n';
}
