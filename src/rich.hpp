// rich.hpp — find, decode and verify the MSVC "Rich" header.
//
// link.exe writes the header between the DOS stub and the PE header:
//
//   "DanS" ^ key, key, key, key                 start marker and 3 padding dwords
//   comp.id ^ key, count ^ key                  one pair per (tool, build)
//   ...
//   "Rich", key                                 end marker, then the key in clear
//
// Every dword before "Rich" is XORed with the key, and the key is a checksum
// of the DOS header, the DOS stub and the decoded entries, so it can be
// recomputed to tell whether the header was edited after linking. Nothing
// here trusts the file: every read is checked against the buffer size.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace rich {

constexpr std::uint32_t kDans = 0x536E6144;  // "DanS" as a little-endian dword
constexpr std::uint32_t kRich = 0x68636952;  // "Rich"

// The header cannot start inside the 64-byte DOS header.
constexpr std::size_t kMinOffset = 0x40;

// Little-endian reads that fail instead of reading past the end.
inline bool read_u16(const std::uint8_t* data, std::size_t size, std::size_t off, std::uint16_t& out) {
    if (off > size || size - off < 2) return false;
    out = static_cast<std::uint16_t>(data[off] | data[off + 1] << 8);
    return true;
}

inline bool read_u32(const std::uint8_t* data, std::size_t size, std::size_t off, std::uint32_t& out) {
    if (off > size || size - off < 4) return false;
    out = std::uint32_t{data[off]} | std::uint32_t{data[off + 1]} << 8 |
          std::uint32_t{data[off + 2]} << 16 | std::uint32_t{data[off + 3]} << 24;
    return true;
}

inline std::uint32_t rotl32(std::uint32_t value, std::uint32_t shift) {
    shift &= 31;
    return shift ? (value << shift) | (value >> (32 - shift)) : value;
}

struct Entry {
    std::uint32_t comp_id = 0;  // (product id << 16) | build number
    std::uint32_t count = 0;    // objects the tool contributed (for Import0: imports)

    std::uint16_t product() const { return static_cast<std::uint16_t>(comp_id >> 16); }
    std::uint16_t build() const { return static_cast<std::uint16_t>(comp_id & 0xffff); }
};

struct Header {
    std::size_t offset = 0;        // file offset of "DanS"
    std::size_t rich_offset = 0;   // file offset of "Rich"
    std::uint32_t key = 0;         // the dword after "Rich": XOR mask and stored checksum
    std::uint32_t checksum = 0;    // the checksum recomputed from the file
    std::array<std::uint32_t, 3> padding{};  // decoded; all zero in an untouched header
    std::vector<Entry> entries;    // in file order
    std::vector<std::uint8_t> clear;  // decoded bytes from "DanS" up to, not including, "Rich"

    std::size_t size() const { return rich_offset + 8 - offset; }  // "DanS" through the key
    bool checksum_ok() const { return checksum == key; }
    bool padding_ok() const { return padding[0] == 0 && padding[1] == 0 && padding[2] == 0; }
};

enum class Status { Found, Absent, Malformed };

struct Result {
    Status status = Status::Absent;
    std::string problem;  // what is wrong, for Status::Malformed
    Header header;
};

// The checksum link.exe stores as the key. It starts at the header's file
// offset, adds every byte before the header rotated left by its offset,
// skipping e_lfanew (0x3c-0x3f) so the field can be fixed up after the
// header is written, then adds every comp.id rotated left by its count.
// Arithmetic is mod 2^32. `offset` must not exceed the buffer size.
inline std::uint32_t checksum(const std::uint8_t* data, std::size_t offset,
                              const std::vector<Entry>& entries) {
    auto sum = static_cast<std::uint32_t>(offset);
    for (std::size_t i = 0; i < offset; ++i) {
        if (i >= 0x3c && i < 0x40) continue;
        sum += rotl32(data[i], static_cast<std::uint32_t>(i));
    }
    for (const auto& e : entries) sum += rotl32(e.comp_id, e.count);
    return sum;
}

// Finds and decodes the Rich header in data[0, size). `pe_offset` is
// e_lfanew: the header must end before the PE signature. Scans backwards
// from there for a dword-aligned "Rich", then backwards from "Rich" for the
// dword that decodes to "DanS".
inline Result parse(const std::uint8_t* data, std::size_t size, std::size_t pe_offset) {
    Result result;
    const std::size_t limit = pe_offset < size ? pe_offset : size;
    if (limit < kMinOffset + 8) return result;  // no room between the DOS header and the PE header

    // "Rich" and the key must both end before `limit`.
    std::size_t rich = 0;
    bool found = false;
    for (std::size_t off = (limit - 8) & ~std::size_t{3};; off -= 4) {
        std::uint32_t value = 0;
        if (read_u32(data, size, off, value) && value == kRich) {
            rich = off;
            found = true;
            break;
        }
        if (off < kMinOffset + 4) break;
    }
    if (!found) return result;

    Header& h = result.header;
    h.rich_offset = rich;
    read_u32(data, size, rich + 4, h.key);  // in bounds: rich + 8 <= limit

    bool have_dans = false;
    for (std::size_t off = rich; off >= kMinOffset + 4;) {
        off -= 4;
        std::uint32_t value = 0;
        if (read_u32(data, size, off, value) && (value ^ h.key) == kDans) {
            h.offset = off;
            have_dans = true;
            break;
        }
    }
    result.status = Status::Malformed;
    if (!have_dans) {
        char where[32];
        std::snprintf(where, sizeof where, "0x%zx", rich);
        result.problem = std::string("\"Rich\" at ") + where + " has no \"DanS\" start marker before it";
        return result;
    }
    const std::size_t body = rich - h.offset;
    if (body < 16 || (body - 16) % 8 != 0) {
        result.problem = "the space between \"DanS\" and \"Rich\" is not 3 padding dwords plus whole entries";
        return result;
    }

    for (int i = 0; i < 3; ++i) {
        std::uint32_t value = 0;
        read_u32(data, size, h.offset + 4 + 4 * static_cast<std::size_t>(i), value);
        h.padding[static_cast<std::size_t>(i)] = value ^ h.key;
    }
    for (std::size_t off = h.offset + 16; off < rich; off += 8) {
        Entry e;
        read_u32(data, size, off, e.comp_id);
        read_u32(data, size, off + 4, e.count);
        e.comp_id ^= h.key;
        e.count ^= h.key;
        h.entries.push_back(e);
    }
    h.clear.reserve(body);
    for (std::size_t i = 0; i < body; ++i) {
        const auto key_byte = static_cast<std::uint8_t>(h.key >> (8 * (i % 4)));
        h.clear.push_back(static_cast<std::uint8_t>(data[h.offset + i] ^ key_byte));
    }
    h.checksum = checksum(data, h.offset, h.entries);
    result.status = Status::Found;
    return result;
}

}  // namespace rich
