// pe_format.hpp — portable definitions of the PE/COFF structures used here.
//
// The Rich header sits between the DOS header and the PE signature, so the
// DOS header is the only structure rich-header needs.
//
// Field names and layouts match <winnt.h>, so code written against the
// Windows SDK reads the same, but nothing here depends on Windows: the tool
// builds with MSVC, GCC and Clang and analyses PE files on any OS. The
// structures document the layout; rich-header reads every field through
// the bounds-checked little-endian helpers in rich.hpp, so it does not
// depend on the host's byte order or alignment rules either.

#pragma once

#include <cstddef>
#include <cstdint>

using BYTE  = std::uint8_t;
using WORD  = std::uint16_t;
using DWORD = std::uint32_t;
using LONG  = std::int32_t;

constexpr WORD  IMAGE_DOS_SIGNATURE = 0x5A4D;      // "MZ"
constexpr DWORD IMAGE_NT_SIGNATURE  = 0x00004550;  // "PE\0\0"

struct IMAGE_DOS_HEADER {
    WORD e_magic;
    WORD e_cblp;
    WORD e_cp;
    WORD e_crlc;
    WORD e_cparhdr;
    WORD e_minalloc;
    WORD e_maxalloc;
    WORD e_ss;
    WORD e_sp;
    WORD e_csum;
    WORD e_ip;
    WORD e_cs;
    WORD e_lfarlc;
    WORD e_ovno;
    WORD e_res[4];
    WORD e_oemid;
    WORD e_oeminfo;
    WORD e_res2[10];
    LONG e_lfanew;
};

// On-disk sizes and offsets from the PE/COFF specification.
static_assert(sizeof(IMAGE_DOS_HEADER) == 64, "IMAGE_DOS_HEADER");
static_assert(offsetof(IMAGE_DOS_HEADER, e_lfanew) == 0x3c, "e_lfanew");
