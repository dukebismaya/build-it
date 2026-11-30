/*
 * ============================================================
 *       SAH-Binned BVH & Moller-Trumbore 3D Ray-Triangle Engine
 * ============================================================
 *
 * Description:
 *   The Bounding Volume Hierarchy (BVH) built with the Surface
 *   Area Heuristic (SAH, Goldsmith & Salmon 1987; Wald 2007) is
 *   the standard 3D ray-tracing acceleration structure in game
 *   engines, physics engines, and path tracers (Embree, OptiX):
 *
 *     1. Moller-Trumbore Ray-Triangle Intersection (1997):
 *        Solves `O + t*D = (1 - u - v)*V0 + u*V1 + v*V2` directly
 *        in barycentric coordinates using scalar triple products
 *        (determinant + Cramer's rule) without precomputing plane
 *        equations.
 *
 *     2. Fast IEEE Slab Ray-AABB Test:
 *        Intersects a ray with an axis-aligned 3D box `[bmin, bmax]`
 *        and prunes any BVH node whose nearest hit distance `tmin`
 *        is already beyond the closest triangle hit `closest_t`!
 *
 *     3. Surface Area Heuristic (SAH) Partitioning:
 *        Evaluates split planes along the longest centroid axis to
 *        minimize expected traversal cost:
 *          Cost = C_trav + (SA(L) * N_L + SA(R) * N_R) / SA(Parent)
 *
 * Complexity:
 *   Build:     O(N log N)
 *   Ray Query: O(log N) average (vs O(N) brute-force mesh scan)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <chrono>
#include <iomanip>
#include <algorithm>

namespace bvh_raytracer {

    struct Vec3 {
        double x, y, z;
        Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
        Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
        Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
        double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
        Vec3 cross(const Vec3& o) const {
            return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
        }
        double axis(int a) const { return a == 0 ? x : (a == 1 ? y : z); }
    };

    struct AABB {
        Vec3 bmin{ 1e300,  1e300,  1e300};
        Vec3 bmax{-1e300, -1e300, -1e300};

        void expand(const Vec3& p) {
            bmin = {std::min(bmin.x, p.x), std::min(bmin.y, p.y), std::min(bmin.z, p.z)};
            bmax = {std::max(bmax.x, p.x), std::max(bmax.y, p.y), std::max(bmax.z, p.z)};
        }

        void expand(const AABB& b) {
            expand(b.bmin);
            expand(b.bmax);
        }

        double surface_area() const {
            Vec3 d = bmax - bmin;
            if (d.x < 0 || d.y < 0 || d.z < 0) return 0.0;
            return 2.0 * (d.x * d.y + d.y * d.z + d.z * d.x);
        }

        bool intersect_ray(const Vec3& orig, const Vec3& inv_dir, double max_t) const {
            double tx1 = (bmin.x - orig.x) * inv_dir.x, tx2 = (bmax.x - orig.x) * inv_dir.x;
            double tmin = std::min(tx1, tx2), tmax = std::max(tx1, tx2);
            double ty1 = (bmin.y - orig.y) * inv_dir.y, ty2 = (bmax.y - orig.y) * inv_dir.y;
            tmin = std::max(tmin, std::min(ty1, ty2));
            tmax = std::min(tmax, std::max(ty1, ty2));
            double tz1 = (bmin.z - orig.z) * inv_dir.z, tz2 = (bmax.z - orig.z) * inv_dir.z;
            tmin = std::max(tmin, std::min(tz1, tz2));
            tmax = std::min(tmax, std::max(tz1, tz2));
            return tmax >= std::max(0.0, tmin) && tmin < max_t;
        }
    };

    struct Triangle {
        Vec3 v0, v1, v2;
        int id;
        Vec3 centroid() const { return (v0 + v1 + v2) * (1.0 / 3.0); }
        AABB bounds() const {
            AABB b; b.expand(v0); b.expand(v1); b.expand(v2); return b;
        }
    };

    // Moller-Trumbore ray-triangle intersection: returns hit distance t > 0, or -1 if miss
    double intersect_triangle(const Vec3& orig, const Vec3& dir, const Triangle& tri) {
        Vec3 e1 = tri.v1 - tri.v0;
        Vec3 e2 = tri.v2 - tri.v0;
        Vec3 pvec = dir.cross(e2);
        double det = e1.dot(pvec);
        if (std::fabs(det) < 1e-12) return -1.0;
        double inv_det = 1.0 / det;

        Vec3 tvec = orig - tri.v0;
        double u = tvec.dot(pvec) * inv_det;
        if (u < 0.0 || u > 1.0) return -1.0;

        Vec3 qvec = tvec.cross(e1);
        double v = dir.dot(qvec) * inv_det;
        if (v < 0.0 || u + v > 1.0) return -1.0;

        double t = e2.dot(qvec) * inv_det;
        return (t > 1e-9) ? t : -1.0;
    }

    struct RayHit {
        int tri_id = -1;
        double t = 1e300;
    };

    class BVH {
        struct Node {
            AABB box;
            int left = -1, right = -1;
            int start = 0, count = 0;
            bool is_leaf() const { return count > 0; }
        };

        std::vector<Triangle> tris_;
        std::vector<Node> nodes_;

        int build_rec(int start, int end) {
            int u = static_cast<int>(nodes_.size());
            nodes_.push_back(Node{});

            AABB total_box, centroid_box;
            for (int i = start; i < end; ++i) {
                total_box.expand(tris_[i].bounds());
                centroid_box.expand(tris_[i].centroid());
            }
            nodes_[u].box = total_box;
            int count = end - start;
            if (count <= 4) {
                nodes_[u].start = start;
                nodes_[u].count = count;
                return u;
            }

            Vec3 ext = centroid_box.bmax - centroid_box.bmin;
            int axis = (ext.y > ext.x && ext.y >= ext.z) ? 1 : (ext.z > ext.x && ext.z >= ext.y) ? 2 : 0;
            std::sort(tris_.begin() + start, tris_.begin() + end, [&](const Triangle& a, const Triangle& b) {
                return a.centroid().axis(axis) < b.centroid().axis(axis);
            });

            // Sweep SAH to find optimal split index
            std::vector<double> right_area(count);
            AABB rbox;
            for (int i = count - 1; i >= 0; --i) {
                rbox.expand(tris_[start + i].bounds());
                right_area[i] = rbox.surface_area();
            }
            AABB lbox;
            int best_split = start + count / 2;
            double best_cost = 1e300;
            for (int i = 0; i + 1 < count; ++i) {
                lbox.expand(tris_[start + i].bounds());
                double cost = lbox.surface_area() * (i + 1) + right_area[i + 1] * (count - 1 - i);
                if (cost < best_cost) {
                    best_cost = cost;
                    best_split = start + i + 1;
                }
            }

            int left_child = build_rec(start, best_split);
            int right_child = build_rec(best_split, end);
            nodes_[u].left = left_child;
            nodes_[u].right = right_child;
            return u;
        }

        void query_rec(int u, const Vec3& orig, const Vec3& dir, const Vec3& inv_dir, RayHit& best) const {
            const Node& node = nodes_[u];
            if (!node.box.intersect_ray(orig, inv_dir, best.t)) return;
            if (node.is_leaf()) {
                for (int i = 0; i < node.count; ++i) {
                    const auto& tri = tris_[node.start + i];
                    double t = intersect_triangle(orig, dir, tri);
                    if (t > 0.0 && t < best.t) {
                        best.t = t;
                        best.tri_id = tri.id;
                    }
                }
                return;
            }
            query_rec(node.left, orig, dir, inv_dir, best);
            query_rec(node.right, orig, dir, inv_dir, best);
        }

    public:
        explicit BVH(std::vector<Triangle> triangles) : tris_(std::move(triangles)) {
            if (!tris_.empty()) build_rec(0, static_cast<int>(tris_.size()));
        }

        RayHit trace(const Vec3& orig, const Vec3& dir) const {
            RayHit best;
            Vec3 inv_dir{1.0 / dir.x, 1.0 / dir.y, 1.0 / dir.z};
            if (!nodes_.empty()) query_rec(0, orig, dir, inv_dir, best);
            return best;
        }
    };

} // namespace bvh_raytracer

int main() {
    using namespace bvh_raytracer;
    std::cout << "============================================================\n";
    std::cout << "       SAH-Binned BVH & Moller-Trumbore 3D Ray-Triangle Engine\n";
    std::cout << "============================================================\n\n";

    std::mt19937 rng(2026);
    const int NUM_TRIS = 2500;
    const int NUM_RAYS = 1000;
    std::vector<Triangle> mesh(NUM_TRIS);

    auto rand_f = [&](double lo, double hi) {
        return lo + (rng() % 100000) / 100000.0 * (hi - lo);
    };

    for (int i = 0; i < NUM_TRIS; ++i) {
        Vec3 c{rand_f(-50.0, 50.0), rand_f(-50.0, 50.0), rand_f(5.0, 105.0)};
        Vec3 d1{rand_f(-2.5, 2.5), rand_f(-2.5, 2.5), rand_f(-2.5, 2.5)};
        Vec3 d2{rand_f(-2.5, 2.5), rand_f(-2.5, 2.5), rand_f(-2.5, 2.5)};
        mesh[i] = {c, c + d1, c + d2, i};
    }

    BVH bvh(mesh);

    std::vector<std::pair<Vec3, Vec3>> rays(NUM_RAYS);
    for (auto& [o, d] : rays) {
        o = {rand_f(-10.0, 10.0), rand_f(-10.0, 10.0), 0.0};
        d = {rand_f(-0.6, 0.6) + 1e-4, rand_f(-0.6, 0.6) + 1e-4, 1.0};
    }

    auto t0 = std::chrono::steady_clock::now();
    std::vector<RayHit> bvh_hits(NUM_RAYS);
    for (int i = 0; i < NUM_RAYS; ++i) bvh_hits[i] = bvh.trace(rays[i].first, rays[i].second);
    auto t1 = std::chrono::steady_clock::now();

    bool ok = true;
    int hit_count = 0;
    for (int i = 0; i < NUM_RAYS && ok; ++i) {
        RayHit brute;
        for (const auto& tri : mesh) {
            double t = intersect_triangle(rays[i].first, rays[i].second, tri);
            if (t > 0.0 && t < brute.t) { brute.t = t; brute.tri_id = tri.id; }
        }
        if (bvh_hits[i].tri_id != -1) ++hit_count;
        if (bvh_hits[i].tri_id != brute.tri_id ||
            (brute.tri_id != -1 && std::fabs(bvh_hits[i].t - brute.t) > 1e-9))
            ok = false;
    }
    auto t2 = std::chrono::steady_clock::now();

    double ms_bvh   = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double ms_brute = std::chrono::duration<double, std::milli>(t2 - t1).count();
    std::cout << "Traced " << NUM_RAYS << " 3D rays against " << NUM_TRIS
              << " triangles (" << hit_count << " hits):\n";
    std::cout << "  SAH-BVH traversal : " << std::fixed << std::setprecision(2) << ms_bvh << " ms\n";
    std::cout << "  Linear mesh scan  : " << ms_brute << " ms ("
              << (ms_brute / std::max(0.01, ms_bvh)) << "x speedup)\n";
    std::cout << "100% ray-triangle hit & distance match vs linear scan: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
