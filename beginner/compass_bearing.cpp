// Read an integer bearing in degrees clockwise from north.
// Print the nearest of 16 compass directions. Example: -90 -> W.
#include <iostream>

int main() {
    long long degrees;
    if (!(std::cin >> degrees)) return 1;
    int normalized = static_cast<int>((degrees % 360 + 360) % 360);
    const char* directions[] = {"N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
                                "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};
    // Each sector spans 22.5 degrees. Quarter-degree units keep rounding exact.
    int sector = ((4 * normalized + 45) / 90) % 16;
    std::cout << directions[sector] << '\n';
}
