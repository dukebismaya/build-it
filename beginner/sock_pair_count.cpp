// Read n sock colors (one word each). Print the number of matching pairs.
#include <iostream>
#include <set>
#include <string>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::set<std::string> singles;
    int pairs = 0;
    for (int i = 0; i < n; ++i) {
        std::string color;
        if (!(std::cin >> color)) return 1;
        if (singles.erase(color)) ++pairs;
        else singles.insert(color);
    }
    std::cout << pairs << '\n';
}
