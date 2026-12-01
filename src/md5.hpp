// md5.hpp — MD5 (RFC 1321), for the Rich header hash.
//
// MD5 is long broken as a cryptographic hash. It is here because it is the
// hash malware analysts already use for Rich headers (pefile's
// get_rich_header_hash and VirusTotal's rich_pe_header_hash), so the values
// rich-header prints can be searched for and compared with those tools.
// tests/test_rich.cpp checks this implementation against the test suite in
// RFC 1321, appendix A.5.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace md5 {

class Hasher {
public:
    void update(const void* data, std::size_t size) {
        const auto* p = static_cast<const std::uint8_t*>(data);
        length_ += size;
        while (size > 0) {
            const std::size_t take = size < 64 - used_ ? size : 64 - used_;
            for (std::size_t i = 0; i < take; ++i) buffer_[used_ + i] = p[i];
            used_ += take;
            p += take;
            size -= take;
            if (used_ == 64) {
                block(buffer_.data());
                used_ = 0;
            }
        }
    }

    // Pads the message (RFC 1321 section 3.1-3.2) and returns the digest.
    std::array<std::uint8_t, 16> finish() {
        const std::uint64_t bits = length_ * 8;
        const std::uint8_t one = 0x80;
        update(&one, 1);
        const std::uint8_t zero = 0;
        while (used_ != 56) update(&zero, 1);
        std::uint8_t tail[8];
        for (int i = 0; i < 8; ++i) tail[i] = static_cast<std::uint8_t>(bits >> (8 * i));
        update(tail, 8);

        std::array<std::uint8_t, 16> digest{};
        const std::uint32_t words[4] = {a_, b_, c_, d_};
        for (int i = 0; i < 16; ++i) {
            digest[i] = static_cast<std::uint8_t>(words[i / 4] >> (8 * (i % 4)));
        }
        return digest;
    }

private:
    static std::uint32_t rotl(std::uint32_t x, unsigned n) { return (x << n) | (x >> (32 - n)); }

    // One 64-byte block (RFC 1321 section 3.4).
    void block(const std::uint8_t* p) {
        static constexpr std::uint32_t K[64] = {
            0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
            0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
            0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
            0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
            0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
            0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
            0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
            0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
        };
        static constexpr unsigned S[64] = {
            7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
            5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
            4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
            6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
        };
        std::uint32_t m[16];
        for (int i = 0; i < 16; ++i) {
            m[i] = std::uint32_t{p[4 * i]} | std::uint32_t{p[4 * i + 1]} << 8 |
                   std::uint32_t{p[4 * i + 2]} << 16 | std::uint32_t{p[4 * i + 3]} << 24;
        }
        std::uint32_t a = a_, b = b_, c = c_, d = d_;
        for (unsigned i = 0; i < 64; ++i) {
            std::uint32_t f;
            unsigned g;
            if (i < 16) {
                f = (b & c) | (~b & d);
                g = i;
            } else if (i < 32) {
                f = (d & b) | (~d & c);
                g = (5 * i + 1) % 16;
            } else if (i < 48) {
                f = b ^ c ^ d;
                g = (3 * i + 5) % 16;
            } else {
                f = c ^ (b | ~d);
                g = (7 * i) % 16;
            }
            const std::uint32_t next = b + rotl(a + f + K[i] + m[g], S[i]);
            a = d;
            d = c;
            c = b;
            b = next;
        }
        a_ += a;
        b_ += b;
        c_ += c;
        d_ += d;
    }

    std::uint32_t a_ = 0x67452301, b_ = 0xefcdab89, c_ = 0x98badcfe, d_ = 0x10325476;
    std::array<std::uint8_t, 64> buffer_{};
    std::size_t used_ = 0;
    std::uint64_t length_ = 0;
};

// Lowercase hex digest of `size` bytes at `data`.
inline std::string hex(const void* data, std::size_t size) {
    Hasher h;
    h.update(data, size);
    const auto digest = h.finish();
    static const char digits[] = "0123456789abcdef";
    std::string out;
    for (const auto byte : digest) {
        out += digits[byte >> 4];
        out += digits[byte & 15];
    }
    return out;
}

}  // namespace md5
