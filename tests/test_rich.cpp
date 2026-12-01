// test_rich.cpp — unit tests for the MD5, Rich header and product code.
//
//   test_rich <tests/fixtures directory>
//
// Covers the RFC 1321 MD5 test suite, the checksum on a hand-built header,
// every way parse() can reject a header, the product table, and a seeded
// mutation run over the x64 fixture that checks parse() keeps its
// invariants (and stays in bounds) on damaged input.

#include "../src/md5.hpp"
#include "../src/products.hpp"
#include "../src/rich.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what, int line) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAILED line %d: %s\n", line, what);
    }
}
#define CHECK(x) check((x), #x, __LINE__)

void put32(std::vector<std::uint8_t>& b, std::size_t off, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b[off + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(v >> (8 * i));
}

// A DOS header plus a Rich header at 0x80 with the given entries, keyed
// with the correct checksum, and e_lfanew just after it.
std::vector<std::uint8_t> make_image(const std::vector<rich::Entry>& entries) {
    const std::size_t rich_at = 0x80 + 16 + 8 * entries.size();
    const std::size_t pe_at = rich_at + 8;
    std::vector<std::uint8_t> b(pe_at + 4, 0);
    b[0] = 'M';
    b[1] = 'Z';
    for (std::size_t i = 0x40; i < 0x80; ++i) b[i] = static_cast<std::uint8_t>(i * 7);  // a "stub"
    put32(b, 0x3c, static_cast<std::uint32_t>(pe_at));
    const std::uint32_t key = rich::checksum(b.data(), 0x80, entries);
    put32(b, 0x80, rich::kDans ^ key);
    for (int i = 1; i <= 3; ++i) put32(b, 0x80 + 4 * static_cast<std::size_t>(i), key);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        put32(b, 0x90 + 8 * i, entries[i].comp_id ^ key);
        put32(b, 0x94 + 8 * i, entries[i].count ^ key);
    }
    put32(b, rich_at, rich::kRich);
    put32(b, rich_at + 4, key);
    put32(b, pe_at, 0x00004550);
    return b;
}

rich::Result parse(const std::vector<std::uint8_t>& b, std::size_t pe_offset) {
    return rich::parse(b.data(), b.size(), pe_offset);
}

void test_md5() {
    // RFC 1321, appendix A.5.
    const struct { const char* in; const char* out; } vectors[] = {
        {"", "d41d8cd98f00b204e9800998ecf8427e"},
        {"a", "0cc175b9c0f1b6a831c399e269772661"},
        {"abc", "900150983cd24fb0d6963f7d28e17f72"},
        {"message digest", "f96b697d7cb7938d525a2f31aaf161d0"},
        {"abcdefghijklmnopqrstuvwxyz", "c3fcd3d76192e4007dfb496cca67e13b"},
        {"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789",
         "d174ab98d277d9f5a5611c2c9f419d9f"},
        {"12345678901234567890123456789012345678901234567890123456789012345678901234567890",
         "57edf4a22be3c955ac49da2e2107b67a"},
    };
    for (const auto& v : vectors) {
        CHECK(md5::hex(v.in, std::strlen(v.in)) == v.out);
    }
    // The same digest when the input arrives in pieces that straddle blocks.
    const char* long_in = vectors[6].in;
    for (std::size_t split = 0; split <= 80; ++split) {
        md5::Hasher h;
        h.update(long_in, split);
        h.update(long_in + split, 80 - split);
        const auto d = h.finish();
        char hex[33];
        for (int i = 0; i < 16; ++i) std::snprintf(hex + 2 * i, 3, "%02x", d[static_cast<std::size_t>(i)]);
        CHECK(std::string(hex) == vectors[6].out);
    }
}

void test_checksum_and_parse() {
    const std::vector<rich::Entry> entries = {{0x0104899e, 1}, {0x0105899e, 33}, {0x00010000, 42}};
    auto b = make_image(entries);
    const std::size_t pe_at = b.size() - 4;

    // rotl32 is a 32-bit rotation, also for shifts of 32 or more.
    CHECK(rich::rotl32(0x80000001u, 1) == 0x00000003u);
    CHECK(rich::rotl32(0x12345678u, 32) == 0x12345678u);
    CHECK(rich::rotl32(0x12345678u, 36) == 0x23456781u);

    auto r = parse(b, pe_at);
    CHECK(r.status == rich::Status::Found);
    CHECK(r.header.offset == 0x80);
    CHECK(r.header.rich_offset == 0x80 + 16 + 24);
    CHECK(r.header.size() == 16 + 24 + 8);
    CHECK(r.header.checksum_ok());
    CHECK(r.header.padding_ok());
    CHECK(r.header.entries.size() == 3);
    CHECK(r.header.entries[1].comp_id == 0x0105899e && r.header.entries[1].count == 33);
    CHECK(r.header.entries[1].product() == 0x0105 && r.header.entries[1].build() == 0x899e);
    // The decoded data starts with "DanS" and 12 zero bytes.
    CHECK(r.header.clear.size() == 16 + 24);
    CHECK(std::memcmp(r.header.clear.data(), "DanS\0\0\0\0\0\0\0\0\0\0\0\0", 16) == 0);

    // e_lfanew is not part of the checksum, everything else before the header is.
    auto moved = b;
    put32(moved, 0x3c, 0x12345678);
    CHECK(parse(moved, pe_at).header.checksum_ok());
    auto stub = b;
    stub[0x50] ^= 1;
    CHECK(!parse(stub, pe_at).header.checksum_ok());

    // An edited count decodes but no longer matches the checksum.
    auto edited = b;
    edited[0x94 + 8] ^= 1;
    r = parse(edited, pe_at);
    CHECK(r.status == rich::Status::Found && !r.header.checksum_ok());
    CHECK(r.header.entries[1].count == 32);

    // Non-zero padding is reported.
    auto padded = b;
    padded[0x88] ^= 0x10;
    r = parse(padded, pe_at);
    CHECK(r.status == rich::Status::Found && !r.header.padding_ok());
    CHECK(r.header.padding[1] == 0x10);

    // No marker at all, or no room for one: not an error.
    auto plain = b;
    for (std::size_t i = 0x40; i < pe_at; ++i) plain[i] = 0;
    CHECK(parse(plain, pe_at).status == rich::Status::Absent);
    CHECK(parse(b, 0x40).status == rich::Status::Absent);
    CHECK(parse(b, 0).status == rich::Status::Absent);
    // A header after e_lfanew does not count.
    CHECK(parse(b, 0x84).status == rich::Status::Absent);

    // "Rich" without "DanS".
    auto no_dans = b;
    put32(no_dans, 0x80, 0);
    r = parse(no_dans, pe_at);
    CHECK(r.status == rich::Status::Malformed && !r.problem.empty());

    // An odd number of dwords between the padding and "Rich".
    auto odd = b;
    put32(odd, 0x84, rich::kDans ^ r.header.key);
    CHECK(parse(odd, pe_at).status == rich::Status::Malformed);

    // An empty header (no entries) is still a header.
    auto empty = make_image({});
    r = parse(empty, empty.size() - 4);
    CHECK(r.status == rich::Status::Found && r.header.entries.empty() && r.header.checksum_ok());
}

void test_products() {
    CHECK(std::strcmp(products::name(0x0104), "Utc1900_C") == 0);
    CHECK(std::strcmp(products::name(0x0105), "Utc1900_CPP") == 0);
    CHECK(std::strcmp(products::name(0x0102), "Linker1400") == 0);
    CHECK(std::strcmp(products::name(0x0103), "Masm1400") == 0);
    CHECK(std::strcmp(products::name(0x00ff), "Cvtres1400") == 0);
    CHECK(std::strcmp(products::name(0x0101), "Implib1400") == 0);
    CHECK(std::strcmp(products::name(0x0001), "Import0") == 0);
    CHECK(products::name(0x0000) == nullptr);
    CHECK(products::name(0x00e3) == nullptr);
    CHECK(products::name(0x010f) == nullptr);
    CHECK(products::name(0xffff) == nullptr);

    // The table is sorted and has no duplicates (name() relies on it).
    for (std::size_t i = 1; i < std::size(products::kProducts); ++i) {
        CHECK(products::kProducts[i - 1].id < products::kProducts[i].id);
    }

    using F = products::Family;
    CHECK(products::family(0x0104) == F::V14);  // Utc1900_C
    CHECK(products::family(0x00fe) == F::V14);  // Cvtpgd1900
    CHECK(products::family(0x00e1) == F::V12);  // Utc1800_CPP
    CHECK(products::family(0x00f0) == F::V12);  // Linker1210
    CHECK(products::family(0x00cc) == F::V11);  // Linker1100
    CHECK(products::family(0x00aa) == F::V10);  // Utc1600_C
    CHECK(products::family(0x009f) == F::V10);  // Phx1600_C
    CHECK(products::family(0x0093) == F::V9);   // Implib900
    CHECK(products::family(0x006d) == F::V8);   // Utc1400_C (the VS 2005 compiler)
    CHECK(products::family(0x005f) == F::V7);   // Utc1310_C
    CHECK(products::family(0x004c) == F::V7);   // Utc1310p_C
    CHECK(products::family(0x001c) == F::V7);   // Utc13_C
    CHECK(products::family(0x000e) == F::V6);   // Masm613
    CHECK(products::family(0x000d) == F::V6);   // VisualBasic60
    CHECK(products::family(0x000a) == F::V6);   // Utc12_C
    CHECK(products::family(0x0008) == F::V5);   // Utc11_C
    CHECK(products::family(0x0002) == F::V5);   // Linker510
    CHECK(products::family(0x0001) == F::Other);    // Import0
    CHECK(products::family(0x002e) == F::Other);    // ILAsm100
    CHECK(products::family(0x0097) == F::Other);    // Resource
    CHECK(products::family(0x007f) == F::Other);    // PhoenixPrerelease
    CHECK(products::family(0x0000) == F::Unknown);
    CHECK(products::family(0x0200) == F::Unknown);
}

// Seeded random damage to the real fixture: whatever comes back must be
// consistent with the buffer it was parsed from.
void test_mutations(const std::string& fixtures) {
    std::ifstream in(fixtures + "/sample64.dll", std::ios::binary);
    CHECK(static_cast<bool>(in));
    if (!in) return;
    const std::vector<std::uint8_t> original((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(original.size() > 0x400);
    if (original.size() <= 0x400) return;

    std::uint32_t lfanew = 0;
    CHECK(rich::read_u32(original.data(), original.size(), 0x3c, lfanew) && lfanew < 0x200);
    const auto base = rich::parse(original.data(), original.size(), lfanew);
    CHECK(base.status == rich::Status::Found && base.header.checksum_ok());
    CHECK(base.header.offset == 0x80 && base.header.entries.size() == 14);

    std::uint64_t state = 0x9e3779b97f4a7c15ull;
    const auto next = [&state] {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    };
    int found = 0, absent = 0, malformed = 0;
    for (int round = 0; round < 50000; ++round) {
        std::vector<std::uint8_t> b(original.begin(), original.begin() + 0x200);
        const int edits = 1 + static_cast<int>(next() % 8);
        for (int k = 0; k < edits; ++k) {
            const std::size_t at = 0x40 + next() % 0xd0;  // the stub, the header and the PE signature
            b[at] = static_cast<std::uint8_t>(next());
        }
        if (next() % 4 == 0) b.resize(static_cast<std::size_t>(next() % b.size()));  // truncated
        const std::size_t pe_offset = next() % 3 == 0 ? static_cast<std::size_t>(next() % 0x400) : lfanew;
        const auto r = rich::parse(b.data(), b.size(), pe_offset);
        const std::size_t limit = pe_offset < b.size() ? pe_offset : b.size();
        switch (r.status) {
            case rich::Status::Found: {
                ++found;
                const auto& h = r.header;
                CHECK(h.offset >= rich::kMinOffset);
                CHECK(h.rich_offset + 8 <= limit);
                CHECK(h.rich_offset >= h.offset + 16);
                CHECK(h.clear.size() == h.rich_offset - h.offset);
                CHECK(h.entries.size() == (h.rich_offset - h.offset - 16) / 8);
                CHECK(h.checksum == rich::checksum(b.data(), h.offset, h.entries));
                break;
            }
            case rich::Status::Absent: ++absent; break;
            case rich::Status::Malformed:
                ++malformed;
                CHECK(!r.problem.empty());
                break;
        }
    }
    std::printf("mutations: 50000 rounds, %d found, %d absent, %d malformed\n", found, absent, malformed);
    CHECK(found > 0 && absent > 0 && malformed > 0);
}

}  // namespace

int main(int argc, char** argv) {
    test_md5();
    test_checksum_and_parse();
    test_products();
    test_mutations(argc > 1 ? argv[1] : "tests/fixtures");
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
