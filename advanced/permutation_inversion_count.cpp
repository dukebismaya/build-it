// Read n (0..1000), k (0..10000). Count permutations of 1..n with exactly
// k inversions, modulo 1000000007. Inserting the largest item adds 0..size-1
// inversions. A sliding sum computes each DP row in O(k) time.
#include <iostream>
#include <vector>

int main() {
    int n, k;
    if (!(std::cin >> n >> k) || n < 0 || n > 1000 || k < 0 || k > 10000) return 1;
    constexpr int mod = 1000000007;
    std::vector<int> count(k + 1), next(k + 1);
    count[0] = 1;
    for (int size = 1; size <= n; ++size) {
        int window = 0;
        for (int j = 0; j <= k; ++j) {
            window = (window + count[j]) % mod;
            if (j >= size) window = (window - count[j - size] + mod) % mod;
            next[j] = window;
        }
        count.swap(next);
    }
    std::cout << count[k] << '\n';
}
