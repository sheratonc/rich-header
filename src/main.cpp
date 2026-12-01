// rich-header — decode and verify the Rich header of MSVC-linked PE files.
//
// The Rich header is an undocumented block that Microsoft's linker writes
// between the DOS stub and the PE header. It lists every tool (compiler,
// assembler, resource converter, import library, linker) that produced an
// object in the image, with its build number and how many objects it made.
// This tool finds the header, decodes it, recomputes its checksum, names
// the tools, and prints the MD5 that malware analysts use to cluster files
// built with the same toolchain set-up.
//
// Build: see CMakeLists.txt (C++17; MSVC, MinGW-w64, GCC or Clang).

#include "md5.hpp"
#include "pe_format.hpp"
#include "products.hpp"
#include "rich.hpp"
#include "term.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr const char* kUsage =
    "usage: rich-header [--json | --hash] [--color auto|always|never] <file>...\n";

constexpr std::uint32_t kMaxHeaderOffset = 256u << 20;

struct Analysis {
    std::string path;
    std::string error;  // why the file could not be analysed; empty if it was
    rich::Result rich;
};

// Reads only what the header needs: the bytes up to the end of the PE
// signature. Fills `error` if the file cannot be read or is not a PE file.
Analysis analyse(const std::string& path) {
    Analysis a;
    a.path = path;
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        a.error = "cannot open the file";
        return a;
    }
    in.seekg(0, std::ios::end);
    const auto end = in.tellg();
    if (end < 0) {
        a.error = "cannot read the file";
        return a;
    }
    const auto file_size = static_cast<std::uint64_t>(end);
    in.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(std::min<std::uint64_t>(file_size, 64)));
    in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!in) {
        a.error = "cannot read the file";
        return a;
    }
    std::uint16_t magic = 0;
    std::uint32_t lfanew = 0;
    if (!rich::read_u16(bytes.data(), bytes.size(), 0, magic) || magic != IMAGE_DOS_SIGNATURE) {
        a.error = "not a PE file (no MZ header)";
        return a;
    }
    if (!rich::read_u32(bytes.data(), bytes.size(), offsetof(IMAGE_DOS_HEADER, e_lfanew), lfanew)) {
        a.error = "not a PE file (the DOS header is truncated)";
        return a;
    }
    if (std::uint64_t{lfanew} + 4 > file_size) {
        a.error = "not a PE file (e_lfanew points past the end of the file)";
        return a;
    }
    // Everything up to e_lfanew is read into memory, so a hostile value
    // must not make that unbounded.
    if (lfanew > kMaxHeaderOffset) {
        a.error = "e_lfanew is over 256 MiB into the file, which rich-header does not read";
        return a;
    }
    const auto needed = static_cast<std::size_t>(lfanew) + 4;
    const auto have = bytes.size();
    if (needed > have) {
        bytes.resize(needed);
        in.read(reinterpret_cast<char*>(bytes.data() + have), static_cast<std::streamsize>(needed - have));
        if (!in) {
            a.error = "cannot read the file";
            return a;
        }
    }
    std::uint32_t signature = 0;
    if (!rich::read_u32(bytes.data(), bytes.size(), lfanew, signature) || signature != IMAGE_NT_SIGNATURE) {
        a.error = "not a PE file (no PE signature at e_lfanew)";
        return a;
    }
    a.rich = rich::parse(bytes.data(), bytes.size(), lfanew);
    if (a.rich.status == rich::Status::Malformed) {
        a.error = "malformed Rich header: " + a.rich.problem;
    }
    return a;
}

std::string md5_of(const rich::Header& h) { return md5::hex(h.clear.data(), h.clear.size()); }

std::uint64_t total_count(const rich::Header& h) {
    std::uint64_t total = 0;
    for (const auto& e : h.entries) total += e.count;
    return total;
}

// ---- text ---------------------------------------------------------------

void heading(const char* text) { std::printf("%s%s%s\n", term::bold(), text, term::reset()); }

void print_text(const Analysis& a) {
    const auto *C = term::cyan(), *G = term::green(), *Y = term::yellow(), *D = term::dim(),
               *Rd = term::red(), *R = term::reset();
    if (a.rich.status == rich::Status::Absent) {
        std::printf("no Rich header %s(other linkers, .NET compilers and old versions of link.exe do not write one)%s\n",
                    D, R);
        return;
    }
    const auto& h = a.rich.header;
    heading("Rich header");
    std::printf("  offset   : %s0x%08zx%s (%zu bytes)\n", C, h.offset, R, h.size());
    std::printf("  key      : %s0x%08x%s\n", C, static_cast<unsigned>(h.key), R);
    if (h.checksum_ok()) {
        std::printf("  checksum : %s0x%08x%s (%smatches the key%s)\n", C,
                    static_cast<unsigned>(h.checksum), R, G, R);
    } else {
        std::printf("  checksum : %s0x%08x%s (%s%sMISMATCH%s%s: edited after linking%s)\n",
                    C, static_cast<unsigned>(h.checksum), R, term::bold(), Rd, R, Rd, R);
    }
    if (!h.padding_ok()) {
        std::printf("  padding  : %s0x%08x 0x%08x 0x%08x%s (%sshould be zero%s)\n", Y,
                    static_cast<unsigned>(h.padding[0]), static_cast<unsigned>(h.padding[1]),
                    static_cast<unsigned>(h.padding[2]), R, Rd, R);
    }
    std::printf("  md5      : %s%s%s\n", C, md5_of(h).c_str(), R);

    std::printf("%sEntries (%zu)%s\n", term::bold(), h.entries.size(), R);
    std::printf("    %s%-10s  %-20s %5s %8s%s\n", D, "comp.id", "product", "build", "count", R);
    std::vector<rich::Entry> sorted = h.entries;
    std::stable_sort(sorted.begin(), sorted.end(), [](const rich::Entry& x, const rich::Entry& y) {
        const auto fx = products::family(x.product()), fy = products::family(y.product());
        return fx != fy ? fx < fy : x.comp_id < y.comp_id;
    });
    bool first = true;
    products::Family current{};
    for (const auto& e : sorted) {
        const auto f = products::family(e.product());
        if (first || f != current) {
            std::printf("  %s%s%s\n", term::magenta(), products::label(f), R);
            current = f;
            first = false;
        }
        char name[32];
        const char* known = products::name(e.product());
        if (known) {
            std::snprintf(name, sizeof name, "%s", known);
        } else {
            std::snprintf(name, sizeof name, "unknown (0x%04x)", static_cast<unsigned>(e.product()));
        }
        std::printf("    %s0x%08x%s  %s%-20s%s %5u %8u\n", D, static_cast<unsigned>(e.comp_id), R,
                    known ? G : Y, name, R, static_cast<unsigned>(e.build()),
                    static_cast<unsigned>(e.count));
    }
    std::printf("Total: %zu entries, count %llu\n", h.entries.size(),
                static_cast<unsigned long long>(total_count(h)));
}

// ---- --hash -------------------------------------------------------------

void print_hash(const Analysis& a) {
    if (a.rich.status == rich::Status::Found) {
        std::printf("%s%s%s  %s\n", term::cyan(), md5_of(a.rich.header).c_str(), term::reset(), a.path.c_str());
    } else {
        std::printf("%s%-32s%s  %s\n", term::dim(), "-", term::reset(), a.path.c_str());
    }
}

// ---- --json -------------------------------------------------------------

std::string json_string(const std::string& s) {
    std::string out = "\"";
    for (const unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out + "\"";
}

void print_json(const Analysis& a, const char* indent) {
    const std::string in1 = std::string(indent) + "  ", in2 = in1 + "  ", in3 = in2 + "  ";
    std::printf("%s{\n%s\"file\": %s,\n", indent, in1.c_str(), json_string(a.path).c_str());
    if (!a.error.empty()) {
        std::printf("%s\"error\": %s\n%s}", in1.c_str(), json_string(a.error).c_str(), indent);
        return;
    }
    if (a.rich.status != rich::Status::Found) {
        std::printf("%s\"rich_header\": null\n%s}", in1.c_str(), indent);
        return;
    }
    const auto& h = a.rich.header;
    std::printf("%s\"rich_header\": {\n", in1.c_str());
    std::printf("%s\"offset\": %zu,\n", in2.c_str(), h.offset);
    std::printf("%s\"size\": %zu,\n", in2.c_str(), h.size());
    std::printf("%s\"key\": \"0x%08x\",\n", in2.c_str(), static_cast<unsigned>(h.key));
    std::printf("%s\"checksum\": \"0x%08x\",\n", in2.c_str(), static_cast<unsigned>(h.checksum));
    std::printf("%s\"checksum_valid\": %s,\n", in2.c_str(), h.checksum_ok() ? "true" : "false");
    std::printf("%s\"padding_valid\": %s,\n", in2.c_str(), h.padding_ok() ? "true" : "false");
    std::printf("%s\"md5\": \"%s\",\n", in2.c_str(), md5_of(h).c_str());
    std::printf("%s\"total_count\": %llu,\n", in2.c_str(), static_cast<unsigned long long>(total_count(h)));
    std::printf("%s\"entries\": [", in2.c_str());
    for (std::size_t i = 0; i < h.entries.size(); ++i) {
        const auto& e = h.entries[i];
        const char* known = products::name(e.product());
        std::printf("%s\n%s{\"comp_id\": \"0x%08x\", \"product_id\": %u, \"product\": %s, "
                    "\"toolset\": \"%s\", \"build\": %u, \"count\": %u}",
                    i ? "," : "", in3.c_str(), static_cast<unsigned>(e.comp_id),
                    static_cast<unsigned>(e.product()), known ? json_string(known).c_str() : "null",
                    products::short_label(products::family(e.product())),
                    static_cast<unsigned>(e.build()), static_cast<unsigned>(e.count));
    }
    std::printf("%s]\n%s}\n%s}", h.entries.empty() ? "" : ("\n" + in2).c_str(), in1.c_str(), indent);
}

}  // namespace

int main(int argc, char** argv) {
    enum class Mode { Text, Json, Hash };
    Mode mode = Mode::Text;
    bool json = false, hash = false, bad_flag = false;
    term::Mode color = term::Mode::Auto;
    std::vector<std::string> files;

    for (int i = 1; i < argc; ++i) {
        const int c = term::parse_flag(argc, argv, i, color);
        if (c != 0) {
            bad_flag |= c < 0;
        } else if (std::strcmp(argv[i], "--json") == 0) {
            json = true;
        } else if (std::strcmp(argv[i], "--hash") == 0) {
            hash = true;
        } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            std::fputs(kUsage, stdout);
            return 0;
        } else if (argv[i][0] == '-' && argv[i][1] != 0) {
            std::fprintf(stderr, "error: unknown option '%s'\n", argv[i]);
            bad_flag = true;
        } else {
            files.emplace_back(argv[i]);
        }
    }
    if (files.empty() || bad_flag || (json && hash)) {
        std::fputs(kUsage, stderr);
        return 2;
    }
    mode = json ? Mode::Json : hash ? Mode::Hash : Mode::Text;
    // JSON is for other programs, so it is never colored.
    term::init(mode == Mode::Json ? term::Mode::Never : color);

    int status = 0;
    const bool many = files.size() > 1;
    if (mode == Mode::Json && many) std::printf("[\n");
    for (std::size_t i = 0; i < files.size(); ++i) {
        const auto a = analyse(files[i]);
        if (!a.error.empty()) {
            std::fprintf(stderr, "error: %s: %s\n", a.path.c_str(), a.error.c_str());
            status = 1;
        }
        switch (mode) {
            case Mode::Json:
                print_json(a, many ? "  " : "");
                std::printf("%s\n", many && i + 1 < files.size() ? "," : "");
                break;
            case Mode::Hash:
                if (a.error.empty()) print_hash(a);
                break;
            case Mode::Text:
                if (many) std::printf("%s==> %s <==%s\n", term::bold(), a.path.c_str(), term::reset());
                if (a.error.empty()) print_text(a);
                if (many && i + 1 < files.size()) std::printf("\n");
                break;
        }
    }
    if (mode == Mode::Json && many) std::printf("]\n");
    return status;
}
