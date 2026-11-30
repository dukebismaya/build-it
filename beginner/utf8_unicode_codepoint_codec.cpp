/*
 * ============================================================
 *       RFC 3629 UTF-8 to Unicode Codepoint Codec & Validator
 * ============================================================
 *
 * Description:
 *   UTF-8 (Ken Thompson & Rob Pike, 1992 / RFC 3629) is a
 *   self-synchronizing variable-width (1 to 4 bytes) encoding of
 *   Unicode codepoints U+0000 .. U+10FFFF:
 *     - 1 byte  (U+0000   .. U+007F):   0xxxxxxx
 *     - 2 bytes (U+0080   .. U+07FF):   110xxxxx 10xxxxxx
 *     - 3 bytes (U+0800   .. U+FFFF):   1110xxxx 10xxxxxx 10xxxxxx
 *     - 4 bytes (U+10000  .. U+10FFFF): 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
 *
 *   Security & RFC 3629 Validation Rules:
 *     - Reject stray continuation bytes (10xxxxxx) or truncated sequences.
 *     - Reject OVERLONG encodings (e.g. encoding '/' = U+002F in
 *       2 bytes as 0xC0 0xAF to bypass path-traversal filters!).
 *     - Reject UTF-16 surrogate halves U+D800 .. U+DFFF.
 *     - Reject codepoints above U+10FFFF.
 *
 * Complexity:
 *   Time:  O(N) single pass; Space: O(1) beyond output buffer.
 * ============================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
#include <iomanip>

namespace utf8_codec {

    bool is_valid_codepoint(uint32_t cp) {
        return cp <= 0x10FFFFu && !(cp >= 0xD800u && cp <= 0xDFFFu);
    }

    bool encode_codepoint(uint32_t cp, std::string& out) {
        if (!is_valid_codepoint(cp)) return false;
        if (cp <= 0x7Fu) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FFu) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp <= 0xFFFFu) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
        return true;
    }

    bool decode_utf8(const std::string& s, std::vector<uint32_t>& out) {
        out.clear();
        size_t i = 0, n = s.size();
        while (i < n) {
            uint8_t b0 = static_cast<uint8_t>(s[i]);
            uint32_t cp = 0;
            size_t len = 0;
            uint32_t min_cp = 0;

            if ((b0 & 0x80u) == 0) {
                cp = b0; len = 1; min_cp = 0;
            } else if ((b0 & 0xE0u) == 0xC0u) {
                cp = b0 & 0x1Fu; len = 2; min_cp = 0x80u;
            } else if ((b0 & 0xF0u) == 0xE0u) {
                cp = b0 & 0x0Fu; len = 3; min_cp = 0x800u;
            } else if ((b0 & 0xF8u) == 0xF0u) {
                cp = b0 & 0x07u; len = 4; min_cp = 0x10000u;
            } else {
                return false;
            }

            if (i + len > n) return false;
            for (size_t k = 1; k < len; ++k) {
                uint8_t bk = static_cast<uint8_t>(s[i + k]);
                if ((bk & 0xC0u) != 0x80u) return false;
                cp = (cp << 6) | (bk & 0x3Fu);
            }
            if (cp < min_cp || !is_valid_codepoint(cp))
                return false; // reject overlong, surrogate, or > U+10FFFF
            out.push_back(cp);
            i += len;
        }
        return true;
    }

} // namespace utf8_codec

int main() {
    using namespace utf8_codec;
    std::cout << "============================================================\n";
    std::cout << "       RFC 3629 UTF-8 to Unicode Codepoint Codec & Validator\n";
    std::cout << "============================================================\n\n";

    // Sample codepoints across all 4 UTF-8 byte lengths:
    // 'A' (U+0041), 'é' (U+00E9), '€' (U+20AC), '🚀' (U+1F680)
    std::vector<uint32_t> sample = {0x0041u, 0x00E9u, 0x20ACu, 0x1F680u};
    std::string encoded;
    for (uint32_t cp : sample) encode_codepoint(cp, encoded);

    std::cout << "Encoded [U+0041, U+00E9, U+20AC, U+1F680] into " << encoded.size() << " UTF-8 bytes:\n  ";
    for (unsigned char b : encoded)
        std::cout << "0x" << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
                  << static_cast<int>(b) << " ";
    std::cout << std::dec << std::setfill(' ') << "\n";

    // Exhaustive round-trip check across ALL 1,112,064 valid Unicode scalar values!
    std::string all_utf8;
    std::vector<uint32_t> expected;
    expected.reserve(1112064);
    for (uint32_t cp = 0; cp <= 0x10FFFFu; ++cp) {
        if (cp >= 0xD800u && cp <= 0xDFFFu) continue;
        expected.push_back(cp);
        encode_codepoint(cp, all_utf8);
    }

    std::vector<uint32_t> decoded;
    bool ok = decode_utf8(all_utf8, decoded) && (decoded == expected);

    // Reject malformed sequences: overlong '/', surrogate U+D800, > U+10FFFF, lone continuation
    std::vector<std::string> invalid_inputs = {
        std::string("\xC0\xAF", 2),         // overlong 2-byte '/'
        std::string("\xE0\x80\xAF", 3),     // overlong 3-byte '/'
        std::string("\xED\xA0\x80", 3),     // UTF-16 surrogate U+D800
        std::string("\xF4\x90\x80\x80", 4), // U+110000 (> U+10FFFF)
        std::string("\x80", 1),             // stray continuation byte
        std::string("\xE2\x82", 2)          // truncated 3-byte sequence
    };
    for (const auto& bad : invalid_inputs) {
        std::vector<uint32_t> dummy;
        if (decode_utf8(bad, dummy)) ok = false;
    }

    std::cout << "Round-tripped all " << expected.size() << " valid Unicode scalar values ("
              << all_utf8.size() << " bytes) & rejected 6 malformed/overlong vectors.\n";
    std::cout << "Full Unicode scalar range & RFC 3629 security check: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
