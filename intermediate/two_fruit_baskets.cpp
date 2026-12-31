// Read n fruit type IDs. Find the longest contiguous harvest using at most
// two distinct types. A sliding window drops fruit from its left as needed.
#include <algorithm>
#include <iostream>
#include <map>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<int> fruit(n);
    std::map<int, int> count;
    int left = 0, best = 0;
    for (int right = 0; right < n; ++right) {
        if (!(std::cin >> fruit[right])) return 1;
        ++count[fruit[right]];
        while (count.size() > 2) {
            int type = fruit[left++];
            if (--count[type] == 0) count.erase(type);
        }
        best = std::max(best, right - left + 1);
    }
    std::cout << best << '\n';
}
