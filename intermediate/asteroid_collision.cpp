// Read n nonzero signed sizes. Positive moves right, negative moves left.
// When bodies meet, the smaller disappears; equal sizes both disappear.
// Print survivors in original order. Time O(n).
#include <iostream>
#include <vector>

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<int> survivors;
    for (int i = 0; i < n; ++i) {
        int body;
        if (!(std::cin >> body) || !body) return 1;
        while (body < 0 && !survivors.empty() && survivors.back() > 0) {
            long long impact = static_cast<long long>(survivors.back()) + body;
            if (impact <= 0) survivors.pop_back();
            if (impact >= 0) body = 0;
        }
        if (body) survivors.push_back(body);
    }
    for (std::size_t i = 0; i < survivors.size(); ++i)
        std::cout << (i ? " " : "") << survivors[i];
    std::cout << '\n';
}
