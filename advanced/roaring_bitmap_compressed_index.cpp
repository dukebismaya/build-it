/*
 * ============================================================
 *       Roaring Bitmap Compressed Posting-List Index
 * ============================================================
 *
 * Description:
 *   Roaring Bitmaps (Chambi, Lemire, Kaser, Godin, 2016) are the
 *   industry-standard compressed bitmap index in Apache Lucene,
 *   Elasticsearch, ClickHouse, Apache Spark, and Druid:
 *
 *     - A 32-bit integer x is split into its high 16 bits
 *       `chunk_key = x >> 16` and low 16 bits `low = x & 0xFFFF`.
 *     - Each 16-bit chunk [0..65535] dynamically chooses the most
 *       compact representation:
 *         1. ArrayContainer: sorted `std::vector<uint16_t>` when
 *            cardinality <= 4096 (< 8 KB).
 *         2. BitmapContainer: fixed 1024 x `uint64_t` bitset (8 KB)
 *            when cardinality > 4096.
 *     - Container conversions happen automatically at the 4096
 *       threshold, and set operations (AND / OR / cardinality)
 *       dispatch specialized Array-Array, Bitmap-Bitmap (hardware
 *       popcount), and Array-Bitmap kernels!
 *
 * Complexity:
 *   add / contains: O(log C) in sparse chunks, O(1) in dense chunks
 *   AND / OR:       O(1024) 64-bit word ops per dense 65,536-element chunk
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <array>
#include <set>
#include <cstdint>
#include <random>
#include <algorithm>

namespace roaring {

    int popcount64(uint64_t x) {
        x = x - ((x >> 1) & 0x5555555555555555ULL);
        x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
        x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
        return static_cast<int>((x * 0x0101010101010101ULL) >> 56);
    }

    struct Chunk {
        static constexpr size_t ARRAY_MAX = 4096;
        uint16_t high_key = 0;
        bool is_bitmap = false;
        size_t card = 0;
        std::vector<uint16_t> arr;
        std::vector<uint64_t> bits; // 1024 words = 65536 bits when is_bitmap == true

        void promote_to_bitmap() {
            bits.assign(1024, 0ULL);
            for (uint16_t v : arr) bits[v >> 6] |= (1ULL << (v & 63));
            arr.clear();
            arr.shrink_to_fit();
            is_bitmap = true;
        }

        void demote_to_array() {
            arr.clear();
            arr.reserve(card);
            for (int w = 0; w < 1024; ++w) {
                uint64_t word = bits[w];
                while (word) {
                    int b = 0;
                    uint64_t lsb = word & (~word + 1ULL);
                    while ((1ULL << b) != lsb) ++b;
                    arr.push_back(static_cast<uint16_t>((w << 6) | b));
                    word ^= lsb;
                }
            }
            bits.clear();
            bits.shrink_to_fit();
            is_bitmap = false;
        }

        void add(uint16_t v) {
            if (is_bitmap) {
                uint64_t mask = 1ULL << (v & 63);
                if (!(bits[v >> 6] & mask)) { bits[v >> 6] |= mask; ++card; }
            } else {
                auto it = std::lower_bound(arr.begin(), arr.end(), v);
                if (it == arr.end() || *it != v) {
                    arr.insert(it, v);
                    ++card;
                    if (card > ARRAY_MAX) promote_to_bitmap();
                }
            }
        }

        bool contains(uint16_t v) const {
            if (is_bitmap) return (bits[v >> 6] & (1ULL << (v & 63))) != 0;
            return std::binary_search(arr.begin(), arr.end(), v);
        }

        static Chunk intersect(const Chunk& a, const Chunk& b) {
            Chunk out;
            out.high_key = a.high_key;
            if (!a.is_bitmap && !b.is_bitmap) {
                std::set_intersection(a.arr.begin(), a.arr.end(),
                                      b.arr.begin(), b.arr.end(),
                                      std::back_inserter(out.arr));
                out.card = out.arr.size();
            } else if (a.is_bitmap && b.is_bitmap) {
                out.is_bitmap = true;
                out.bits.resize(1024);
                for (int w = 0; w < 1024; ++w) {
                    out.bits[w] = a.bits[w] & b.bits[w];
                    out.card += popcount64(out.bits[w]);
                }
                if (out.card <= ARRAY_MAX) out.demote_to_array();
            } else {
                const Chunk& sp = a.is_bitmap ? b : a;
                const Chunk& bm = a.is_bitmap ? a : b;
                for (uint16_t v : sp.arr)
                    if (bm.contains(v)) out.arr.push_back(v);
                out.card = out.arr.size();
            }
            return out;
        }

        static Chunk unite(const Chunk& a, const Chunk& b) {
            Chunk out;
            out.high_key = a.high_key;
            if (!a.is_bitmap && !b.is_bitmap) {
                std::set_union(a.arr.begin(), a.arr.end(),
                               b.arr.begin(), b.arr.end(),
                               std::back_inserter(out.arr));
                out.card = out.arr.size();
                if (out.card > ARRAY_MAX) out.promote_to_bitmap();
            } else {
                out.is_bitmap = true;
                out.bits.assign(1024, 0ULL);
                auto apply = [&](const Chunk& c) {
                    if (c.is_bitmap) {
                        for (int w = 0; w < 1024; ++w) out.bits[w] |= c.bits[w];
                    } else {
                        for (uint16_t v : c.arr) out.bits[v >> 6] |= (1ULL << (v & 63));
                    }
                };
                apply(a); apply(b);
                for (int w = 0; w < 1024; ++w) out.card += popcount64(out.bits[w]);
                if (out.card <= ARRAY_MAX) out.demote_to_array();
            }
            return out;
        }
    };

    class RoaringBitmap {
        std::vector<Chunk> chunks_;

        int find_chunk(uint16_t hi) const {
            int l = 0, r = static_cast<int>(chunks_.size()) - 1;
            while (l <= r) {
                int m = (l + r) / 2;
                if (chunks_[m].high_key == hi) return m;
                if (chunks_[m].high_key < hi) l = m + 1; else r = m - 1;
            }
            return -1;
        }

    public:
        void add(uint32_t x) {
            uint16_t hi = static_cast<uint16_t>(x >> 16);
            uint16_t lo = static_cast<uint16_t>(x & 0xFFFFu);
            auto it = std::lower_bound(chunks_.begin(), chunks_.end(), hi,
                                       [](const Chunk& c, uint16_t k) { return c.high_key < k; });
            if (it == chunks_.end() || it->high_key != hi) {
                Chunk nc; nc.high_key = hi;
                it = chunks_.insert(it, std::move(nc));
            }
            it->add(lo);
        }

        bool contains(uint32_t x) const {
            int idx = find_chunk(static_cast<uint16_t>(x >> 16));
            return idx != -1 && chunks_[idx].contains(static_cast<uint16_t>(x & 0xFFFFu));
        }

        size_t cardinality() const {
            size_t sum = 0;
            for (const auto& c : chunks_) sum += c.card;
            return sum;
        }

        size_t bitmap_chunk_count() const {
            size_t c = 0;
            for (const auto& ch : chunks_) if (ch.is_bitmap) ++c;
            return c;
        }

        static RoaringBitmap bitwise_and(const RoaringBitmap& A, const RoaringBitmap& B) {
            RoaringBitmap out;
            size_t i = 0, j = 0;
            while (i < A.chunks_.size() && j < B.chunks_.size()) {
                if (A.chunks_[i].high_key < B.chunks_[j].high_key) ++i;
                else if (A.chunks_[i].high_key > B.chunks_[j].high_key) ++j;
                else {
                    Chunk c = Chunk::intersect(A.chunks_[i], B.chunks_[j]);
                    if (c.card > 0) out.chunks_.push_back(std::move(c));
                    ++i; ++j;
                }
            }
            return out;
        }

        static RoaringBitmap bitwise_or(const RoaringBitmap& A, const RoaringBitmap& B) {
            RoaringBitmap out;
            size_t i = 0, j = 0;
            while (i < A.chunks_.size() && j < B.chunks_.size()) {
                if (A.chunks_[i].high_key < B.chunks_[j].high_key) out.chunks_.push_back(A.chunks_[i++]);
                else if (A.chunks_[i].high_key > B.chunks_[j].high_key) out.chunks_.push_back(B.chunks_[j++]);
                else out.chunks_.push_back(Chunk::unite(A.chunks_[i++], B.chunks_[j++]));
            }
            while (i < A.chunks_.size()) out.chunks_.push_back(A.chunks_[i++]);
            while (j < B.chunks_.size()) out.chunks_.push_back(B.chunks_[j++]);
            return out;
        }
    };

} // namespace roaring

int main() {
    using roaring::RoaringBitmap;
    std::cout << "============================================================\n";
    std::cout << "       Roaring Bitmap Compressed Posting-List Index\n";
    std::cout << "============================================================\n\n";

    RoaringBitmap A, B;
    std::set<uint32_t> setA, setB;
    std::mt19937 rng(2026);

    // Chunk 0: dense (> 4096 elements -> promotes to BitmapContainer)
    for (int i = 0; i < 12000; ++i) {
        uint32_t v1 = rng() % 30000;
        uint32_t v2 = rng() % 30000;
        A.add(v1); setA.insert(v1);
        B.add(v2); setB.insert(v2);
    }
    // Chunks 1..20: sparse (< 4096 elements -> stays ArrayContainer)
    for (int i = 0; i < 3000; ++i) {
        uint32_t v1 = (1 + (rng() % 20)) * 65536u + (rng() % 65536u);
        uint32_t v2 = (1 + (rng() % 20)) * 65536u + (rng() % 65536u);
        A.add(v1); setA.insert(v1);
        B.add(v2); setB.insert(v2);
    }

    auto C_and = RoaringBitmap::bitwise_and(A, B);
    auto C_or  = RoaringBitmap::bitwise_or(A, B);

    std::vector<uint32_t> ref_and, ref_or;
    std::set_intersection(setA.begin(), setA.end(), setB.begin(), setB.end(), std::back_inserter(ref_and));
    std::set_union(setA.begin(), setA.end(), setB.begin(), setB.end(), std::back_inserter(ref_or));

    std::cout << "|A| = " << A.cardinality() << " (" << A.bitmap_chunk_count() << " bitmap chunks), "
              << "|B| = " << B.cardinality() << "\n";
    std::cout << "|A AND B| = " << C_and.cardinality() << " (expected " << ref_and.size() << ")\n";
    std::cout << "|A OR  B| = " << C_or.cardinality()  << " (expected " << ref_or.size() << ")\n";

    bool ok = (A.cardinality() == setA.size()) &&
              (B.cardinality() == setB.size()) &&
              (C_and.cardinality() == ref_and.size()) &&
              (C_or.cardinality() == ref_or.size()) &&
              (A.bitmap_chunk_count() == 1);

    for (uint32_t v : ref_and) if (!C_and.contains(v)) { ok = false; break; }
    for (uint32_t v : ref_or)  if (!C_or.contains(v))  { ok = false; break; }

    std::cout << "\nHybrid Array/Bitmap container promotion, demotion & set ops: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
