/*
 * ============================================================
 *       Geohash Spatial Codec & 2D Morton Z-Order Curve
 * ============================================================
 *
 * Description:
 *   Space-filling curves map 2D spatial coordinates into 1D keys
 *   so standard B-trees and key-value stores (Redis GEO, DynamoDB,
 *   PostGIS) can index 2D proximity queries as 1D prefix/range scans:
 *
 *   1. Morton Code (Z-Order Curve, Guy Macdonald Morton 1966):
 *      Interleaves the 32 bits of integer coordinates (x, y) into a
 *      64-bit integer (x in even bits, y in odd bits) in O(1) using
 *      parallel SWAR bit-dilation masks (`0x0000FFFF0000FFFF`, ...,
 *      `0x5555555555555555`).
 *
 *   2. Geohash (Gustavo Niemeyer, 2008):
 *      Recursively bisects longitude [-180, +180] (even bits) and
 *      latitude [-90, +90] (odd bits), packing every 5 interleaved
 *      bits into a Base32 character from `0123456789bcdefghjkmnpqrstuvwxyz`.
 *      Points sharing a long Geohash prefix lie in the same bounding
 *      box!
 *
 * Complexity:
 *   Morton encode / decode: O(1) (6 bitwise mask+shift steps)
 *   Geohash encode / decode (precision P): O(P)
 * ============================================================
 */

#include <iostream>
#include <string>
#include <cstdint>
#include <cmath>
#include <array>
#include <random>
#include <iomanip>

namespace spatial_curves {

    // Spread 32 low bits into even bit positions of a 64-bit word
    uint64_t part1by1(uint32_t v) {
        uint64_t x = v;
        x = (x | (x << 16)) & 0x0000FFFF0000FFFFULL;
        x = (x | (x <<  8)) & 0x00FF00FF00FF00FFULL;
        x = (x | (x <<  4)) & 0x0F0F0F0F0F0F0F0FULL;
        x = (x | (x <<  2)) & 0x3333333333333333ULL;
        x = (x | (x <<  1)) & 0x5555555555555555ULL;
        return x;
    }

    // Compact even bit positions of a 64-bit word back into 32 low bits
    uint32_t compact1by1(uint64_t x) {
        x &= 0x5555555555555555ULL;
        x = (x | (x >>  1)) & 0x3333333333333333ULL;
        x = (x | (x >>  2)) & 0x0F0F0F0F0F0F0F0FULL;
        x = (x | (x >>  4)) & 0x00FF00FF00FF00FFULL;
        x = (x | (x >>  8)) & 0x0000FFFF0000FFFFULL;
        x = (x | (x >> 16)) & 0x00000000FFFFFFFFULL;
        return static_cast<uint32_t>(x);
    }

    uint64_t morton_encode_2d(uint32_t x, uint32_t y) {
        return part1by1(x) | (part1by1(y) << 1);
    }

    std::pair<uint32_t, uint32_t> morton_decode_2d(uint64_t code) {
        return {compact1by1(code), compact1by1(code >> 1)};
    }

    constexpr char GEOHASH_BASE32[] = "0123456789bcdefghjkmnpqrstuvwxyz";

    struct GeoBox {
        double min_lat, max_lat, min_lon, max_lon;
        double center_lat() const { return 0.5 * (min_lat + max_lat); }
        double center_lon() const { return 0.5 * (min_lon + max_lon); }
    };

    std::string geohash_encode(double lat, double lon, int precision = 9) {
        double lat_lo = -90.0, lat_hi = 90.0;
        double lon_lo = -180.0, lon_hi = 180.0;
        bool is_lon = true;
        int bit = 0, ch_idx = 0;
        std::string hash;
        hash.reserve(precision);

        while (static_cast<int>(hash.size()) < precision) {
            if (is_lon) {
                double mid = 0.5 * (lon_lo + lon_hi);
                if (lon >= mid) { ch_idx = (ch_idx << 1) | 1; lon_lo = mid; }
                else            { ch_idx = (ch_idx << 1);     lon_hi = mid; }
            } else {
                double mid = 0.5 * (lat_lo + lat_hi);
                if (lat >= mid) { ch_idx = (ch_idx << 1) | 1; lat_lo = mid; }
                else            { ch_idx = (ch_idx << 1);     lat_hi = mid; }
            }
            is_lon = !is_lon;
            if (++bit == 5) {
                hash.push_back(GEOHASH_BASE32[ch_idx]);
                bit = 0;
                ch_idx = 0;
            }
        }
        return hash;
    }

    GeoBox geohash_decode_box(const std::string& hash) {
        static const std::array<int, 256> lut = [] {
            std::array<int, 256> t{};
            t.fill(-1);
            for (int i = 0; i < 32; ++i) t[static_cast<unsigned char>(GEOHASH_BASE32[i])] = i;
            return t;
        }();
        double lat_lo = -90.0, lat_hi = 90.0;
        double lon_lo = -180.0, lon_hi = 180.0;
        bool is_lon = true;
        for (char c : hash) {
            int v = lut[static_cast<unsigned char>(c)];
            for (int b = 4; b >= 0; --b) {
                int bit = (v >> b) & 1;
                if (is_lon) {
                    double mid = 0.5 * (lon_lo + lon_hi);
                    if (bit) lon_lo = mid; else lon_hi = mid;
                } else {
                    double mid = 0.5 * (lat_lo + lat_hi);
                    if (bit) lat_lo = mid; else lat_hi = mid;
                }
                is_lon = !is_lon;
            }
        }
        return {lat_lo, lat_hi, lon_lo, lon_hi};
    }

} // namespace spatial_curves

int main() {
    using namespace spatial_curves;
    std::cout << "============================================================\n";
    std::cout << "       Geohash Spatial Codec & 2D Morton Z-Order Curve\n";
    std::cout << "============================================================\n\n";

    // Famous Wikipedia Geohash test vector: (57.64911, 10.40744) in Jutland -> "u4pruydqqvj"
    std::string jutland = geohash_encode(57.64911, 10.40744, 11);
    auto box = geohash_decode_box(jutland);
    std::cout << "Geohash(57.64911, 10.40744, len=11) = \"" << jutland
              << "\" (expected \"u4pruydqqvj\")\n";
    std::cout << "Decoded center = (" << std::fixed << std::setprecision(6)
              << box.center_lat() << ", " << box.center_lon() << ")\n";

    bool ok = (jutland == "u4pruydqqvj");

    std::mt19937 rng(2026);
    for (int i = 0; i < 100000 && ok; ++i) {
        uint32_t x = rng(), y = rng();
        uint64_t code = morton_encode_2d(x, y);
        auto [dx, dy] = morton_decode_2d(code);
        if (dx != x || dy != y) ok = false;
    }

    for (int i = 0; i < 5000 && ok; ++i) {
        double lat = -90.0 + (rng() % 1800000) / 10000.0;
        double lon = -180.0 + (rng() % 3600000) / 10000.0;
        std::string gh = geohash_encode(lat, lon, 9);
        GeoBox gb = geohash_decode_box(gh);
        if (lat < gb.min_lat - 1e-12 || lat > gb.max_lat + 1e-12 ||
            lon < gb.min_lon - 1e-12 || lon > gb.max_lon + 1e-12)
            ok = false;
    }

    std::cout << "\nWikipedia Geohash vector, 100,000 SWAR Morton bijections & 5,000 bbox checks: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
