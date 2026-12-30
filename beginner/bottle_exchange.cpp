// Read full bottles and empties per refill (at least two). Print total drinks.
#include <iostream>

int main() {
    int full, rate;
    if (!(std::cin >> full >> rate) || full < 0 || rate < 2) return 1;
    long long total = full;
    int empty = full;
    while (empty >= rate) {
        int refills = empty / rate;
        total += refills;
        empty = empty % rate + refills;
    }
    std::cout << total << '\n';
}
