// Read row count, then each row's brick count and positive 32-bit widths.
// All rows must have equal width. Print the fewest brick interiors crossed
// by a straight vertical line strictly between the two outer edges.
#include <algorithm>
#include <iostream>
#include <map>

int main() {
    int rows;
    if (!(std::cin >> rows) || rows < 1) return 1;
    std::map<long long, int> aligned;
    int best = 0;
    long long width = 0;
    for (int r = 0; r < rows; ++r) {
        int count;
        if (!(std::cin >> count) || count < 1) return 1;
        long long position = 0;
        for (int i = 0; i < count; ++i) {
            int brick;
            if (!(std::cin >> brick) || brick < 1) return 1;
            position += brick;
            if (i + 1 < count) best = std::max(best, ++aligned[position]);
        }
        if (r == 0) width = position;
        else if (width != position) return 1;
    }
    std::cout << rows - best << '\n';
}
