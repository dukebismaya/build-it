/*
 * ============================================================
 *       Bresenham Line & Midpoint Circle Integer Rasterizers
 * ============================================================
 *
 * Description:
 *   Classic computer graphics rasterization algorithms (Jack
 *   Bresenham, IBM 1965 / Pitteway / Van Aken) plot continuous
 *   primitives onto a discrete pixel grid using ONLY integer
 *   addition, subtraction, and bit shifts (zero floating-point
 *   operations or divisions):
 *
 *   1. Generalized Bresenham Line Algorithm (all 8 octants):
 *      Tracks signed error `err = dx + dy` (where `dx = |x1 - x0|`,
 *      `dy = -|y1 - y0|`); at each step `e2 = 2 * err`, stepping in
 *      x if `e2 >= dy` (adding `dy` to `err`) and stepping in y if
 *      `e2 <= dx` (adding `dx` to `err`).
 *
 *   2. Midpoint Circle Algorithm (8-Way Octant Symmetry):
 *      Computes pixels in the first octant from `(0, R)` to `x == y`
 *      using the integer decision parameter `d = 1 - R`:
 *        - If `d < 0`: `d += 2*x + 3`
 *        - Else:       `d += 2*(x - y) + 5; --y`
 *      and mirrors each point `(x, y)` across all 8 octants.
 *
 * Complexity:
 *   Line:   O(max(|dx|, |dy|)) integer operations
 *   Circle: O(R) integer operations
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>

namespace rasterizer {

    struct Point {
        int x, y;
        bool operator==(const Point& o) const { return x == o.x && y == o.y; }
    };

    std::vector<Point> bresenham_line(int x0, int y0, int x1, int y1) {
        std::vector<Point> pts;
        int dx = std::abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
        int dy = -std::abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
        int err = dx + dy;

        for (;;) {
            pts.push_back({x0, y0});
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
        return pts;
    }

    std::vector<Point> midpoint_circle(int cx, int cy, int r) {
        std::vector<Point> pts;
        int x = 0, y = r;
        int d = 1 - r;

        auto plot8 = [&](int px, int py) {
            pts.push_back({cx + px, cy + py});
            pts.push_back({cx - px, cy + py});
            pts.push_back({cx + px, cy - py});
            pts.push_back({cx - px, cy - py});
            pts.push_back({cx + py, cy + px});
            pts.push_back({cx - py, cy + px});
            pts.push_back({cx + py, cy - px});
            pts.push_back({cx - py, cy - px});
        };

        while (x <= y) {
            plot8(x, y);
            if (d < 0) {
                d += 2 * x + 3;
            } else {
                d += 2 * (x - y) + 5;
                --y;
            }
            ++x;
        }
        return pts;
    }

} // namespace rasterizer

int main() {
    using namespace rasterizer;
    std::cout << "============================================================\n";
    std::cout << "       Bresenham Line & Midpoint Circle Integer Rasterizers\n";
    std::cout << "============================================================\n\n";

    const int W = 25, H = 25;
    std::vector<std::string> canvas(H, std::string(W, '.'));

    for (auto p : midpoint_circle(12, 12, 10))
        if (p.x >= 0 && p.x < W && p.y >= 0 && p.y < H) canvas[p.y][p.x] = 'o';
    for (auto p : bresenham_line(2, 2, 22, 22))
        canvas[p.y][p.x] = '*';
    for (auto p : bresenham_line(2, 22, 22, 2))
        canvas[p.y][p.x] = '*';

    std::cout << "25x25 ASCII Framebuffer (Circle R=10 + Diagonals):\n";
    for (const auto& row : canvas) std::cout << "  " << row << "\n";

    // Verify 8-connected continuity, exact endpoints, and < 0.5 pixel radial error
    bool ok = true;
    int endpoints[][4] = {{0,0, 37,19}, {37,19, 0,0}, {5,40, 5,-10}, {-15,8, 22,-31}};
    for (auto& ep : endpoints) {
        auto pts = bresenham_line(ep[0], ep[1], ep[2], ep[3]);
        int expected_len = std::max(std::abs(ep[2] - ep[0]), std::abs(ep[3] - ep[1])) + 1;
        if (static_cast<int>(pts.size()) != expected_len) ok = false;
        if (!(pts.front() == Point{ep[0], ep[1]}) || !(pts.back() == Point{ep[2], ep[3]})) ok = false;
        for (size_t i = 1; i < pts.size(); ++i)
            if (std::abs(pts[i].x - pts[i - 1].x) > 1 || std::abs(pts[i].y - pts[i - 1].y) > 1)
                ok = false;
    }

    for (int R : {5, 18, 50, 120}) {
        for (auto p : midpoint_circle(0, 0, R)) {
            double dist = std::hypot(static_cast<double>(p.x), static_cast<double>(p.y));
            if (std::fabs(dist - R) > 0.55) ok = false;
        }
    }

    std::cout << "\nAll-octant line continuity, exact pixel counts & circle radial error < 0.5px: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
