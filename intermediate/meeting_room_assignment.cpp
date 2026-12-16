// Read n followed by n (start, end) pairs. Intervals include start and exclude end.
// Print the minimum room count, then one room ID per meeting in input order.
// Sorting and heap operations take O(n log n) time and O(n) space.
#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

struct Meeting {
    long long start, end;
    int index;
};

int main() {
    int n;
    if (!(std::cin >> n) || n < 0) return 1;
    std::vector<Meeting> meetings(n);
    for (int i = 0; i < n; ++i) {
        auto& m = meetings[i];
        m.index = i;
        if (!(std::cin >> m.start >> m.end) || m.start >= m.end) return 1;
    }
    std::stable_sort(meetings.begin(), meetings.end(), [](const Meeting& a, const Meeting& b) {
        return a.start < b.start;
    });

    using Room = std::pair<long long, int>;  // Last end time and room ID.
    std::priority_queue<Room, std::vector<Room>, std::greater<Room>> rooms;
    std::vector<int> assignment(n);
    int roomCount = 0;
    for (const auto& m : meetings) {
        int id;
        if (!rooms.empty() && rooms.top().first <= m.start) {
            id = rooms.top().second;
            rooms.pop();
        } else {
            id = ++roomCount;  // Every existing room is occupied at m.start.
        }
        assignment[m.index] = id;
        rooms.emplace(m.end, id);
    }
    std::cout << roomCount << '\n';
    for (int i = 0; i < n; ++i) std::cout << (i ? " " : "") << assignment[i];
    std::cout << '\n';
}
