// Read cache capacity, request count, then integer page IDs. Print the fewest
// possible misses starting with an empty cache. Evict the resident page whose
// next use is farthest away. Time O(n log(n+1)), space O(n).
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <utility>
#include <vector>

int main() {
    int capacity, n;
    if (!(std::cin >> capacity >> n) || capacity < 0 || n < 0) return 1;
    std::vector<int> pages(n), next(n, n);
    for (int& page : pages)
        if (!(std::cin >> page)) return 1;
    std::map<int, int> last;
    for (int i = n - 1; i >= 0; --i) {
        auto it = last.find(pages[i]);
        if (it != last.end()) next[i] = it->second;
        last[pages[i]] = i;
    }
    std::set<std::pair<int, int>> resident;
    int misses = 0;
    for (int i = 0; i < n; ++i) {
        // A cached page requested now has i as its recorded next use.
        if (resident.erase({i, pages[i]}) == 0) {
            ++misses;
            if (capacity == 0) continue;
            if (resident.size() == static_cast<std::size_t>(capacity))
                resident.erase(std::prev(resident.end()));
        }
        resident.emplace(next[i], pages[i]);
    }
    std::cout << misses << '\n';
}
