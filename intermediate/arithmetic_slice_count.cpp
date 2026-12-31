// Read n signed 32-bit values. Count contiguous arithmetic slices of length
// at least three. Each equal successive difference extends all slices ending
// one position earlier and creates a new length-three slice.
#include <iostream>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    long long previous = 0, difference = 0, ending = 0, total = 0;
    for (int i = 0; i < n; ++i) {
        int value;
        if (!(std::cin >> value)) return 1;
        long long step = value - previous;
        ending = i >= 2 && step == difference ? ending + 1 : 0;
        total += ending;
        previous = value;
        difference = step;
    }
    std::cout << total << '\n';
}
