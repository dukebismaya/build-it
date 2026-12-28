// Read n jobs as (start, finish, value), then print the maximum value of a
// compatible subset. Jobs touching at an endpoint are compatible. O(n log n).
#include <algorithm>
#include <iostream>
#include <vector>

struct Job { int start, finish, value; };

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<Job> jobs(n);
    for (auto& job : jobs)
        if (!(std::cin >> job.start >> job.finish >> job.value) ||
            job.start > job.finish || job.value < 0) return 1;
    std::sort(jobs.begin(), jobs.end(), [](const Job& a, const Job& b) {
        return a.finish < b.finish;
    });
    std::vector<int> finishes;
    for (const auto& job : jobs) finishes.push_back(job.finish);
    std::vector<long long> best(n + 1);
    for (int i = 1; i <= n; ++i) {
        const auto& job = jobs[i - 1];
        int previous = static_cast<int>(std::upper_bound(finishes.begin(), finishes.end(), job.start) - finishes.begin());
        best[i] = std::max(best[i - 1], best[previous] + job.value);
    }
    std::cout << best[n] << '\n';
}
