// Read a zero-based frame number and integer frame rate (1..99).
// Print non-drop-frame HH:MM:SS:FF. Hours continue past 23.
#include <iomanip>
#include <iostream>

int main() {
    long long frame;
    int fps;
    if (!(std::cin >> frame >> fps) || frame < 0 || fps < 1 || fps > 99) return 1;
    long long seconds = frame / fps;
    std::cout << std::setfill('0') << std::setw(2) << seconds / 3600
              << ':' << std::setw(2) << seconds / 60 % 60
              << ':' << std::setw(2) << seconds % 60
              << ':' << std::setw(2) << frame % fps << '\n';
}
