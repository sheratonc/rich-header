// products.hpp — names and toolset families of Rich header product ids.
//
// Microsoft does not document the product ids. The names below are the
// ones in the prodids.py table of https://github.com/kirschju/richheader
// (without its "prodid" prefix), and the ones the test fixtures produce
// with MSVC 14.44 agree with it: Utc1900_C, Utc1900_CPP, Masm1400,
// Cvtres1400, Implib1400, Export1400, Linker1400 and Import0 (see the
// README). Two ids that table does not settle are left out: 0x0000, and
// 0x00e3, whose name it assigns to 0x00d3 by mistake. An id that is not
// here is printed as unknown rather than guessed.

#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace products {

struct Product {
    std::uint16_t id;
    const char* name;
};

inline constexpr Product kProducts[] = {
    {0x0001, "Import0"},            {0x0002, "Linker510"},          {0x0003, "Cvtomf510"},
    {0x0004, "Linker600"},          {0x0005, "Cvtomf600"},          {0x0006, "Cvtres500"},
    {0x0007, "Utc11_Basic"},        {0x0008, "Utc11_C"},            {0x0009, "Utc12_Basic"},
    {0x000a, "Utc12_C"},            {0x000b, "Utc12_CPP"},          {0x000c, "AliasObj60"},
    {0x000d, "VisualBasic60"},      {0x000e, "Masm613"},            {0x000f, "Masm710"},
    {0x0010, "Linker511"},          {0x0011, "Cvtomf511"},          {0x0012, "Masm614"},
    {0x0013, "Linker512"},          {0x0014, "Cvtomf512"},          {0x0015, "Utc12_C_Std"},
    {0x0016, "Utc12_CPP_Std"},      {0x0017, "Utc12_C_Book"},       {0x0018, "Utc12_CPP_Book"},
    {0x0019, "Implib700"},          {0x001a, "Cvtomf700"},          {0x001b, "Utc13_Basic"},
    {0x001c, "Utc13_C"},            {0x001d, "Utc13_CPP"},          {0x001e, "Linker610"},
    {0x001f, "Cvtomf610"},          {0x0020, "Linker601"},          {0x0021, "Cvtomf601"},
    {0x0022, "Utc12_1_Basic"},      {0x0023, "Utc12_1_C"},          {0x0024, "Utc12_1_CPP"},
    {0x0025, "Linker620"},          {0x0026, "Cvtomf620"},          {0x0027, "AliasObj70"},
    {0x0028, "Linker621"},          {0x0029, "Cvtomf621"},          {0x002a, "Masm615"},
    {0x002b, "Utc13_LTCG_C"},       {0x002c, "Utc13_LTCG_CPP"},     {0x002d, "Masm620"},
    {0x002e, "ILAsm100"},           {0x002f, "Utc12_2_Basic"},      {0x0030, "Utc12_2_C"},
    {0x0031, "Utc12_2_CPP"},        {0x0032, "Utc12_2_C_Std"},      {0x0033, "Utc12_2_CPP_Std"},
    {0x0034, "Utc12_2_C_Book"},     {0x0035, "Utc12_2_CPP_Book"},   {0x0036, "Implib622"},
    {0x0037, "Cvtomf622"},          {0x0038, "Cvtres501"},          {0x0039, "Utc13_C_Std"},
    {0x003a, "Utc13_CPP_Std"},      {0x003b, "Cvtpgd1300"},         {0x003c, "Linker622"},
    {0x003d, "Linker700"},          {0x003e, "Export622"},          {0x003f, "Export700"},
    {0x0040, "Masm700"},            {0x0041, "Utc13_POGO_I_C"},     {0x0042, "Utc13_POGO_I_CPP"},
    {0x0043, "Utc13_POGO_O_C"},     {0x0044, "Utc13_POGO_O_CPP"},   {0x0045, "Cvtres700"},
    {0x0046, "Cvtres710p"},         {0x0047, "Linker710p"},         {0x0048, "Cvtomf710p"},
    {0x0049, "Export710p"},         {0x004a, "Implib710p"},         {0x004b, "Masm710p"},
    {0x004c, "Utc1310p_C"},         {0x004d, "Utc1310p_CPP"},       {0x004e, "Utc1310p_C_Std"},
    {0x004f, "Utc1310p_CPP_Std"},   {0x0050, "Utc1310p_LTCG_C"},    {0x0051, "Utc1310p_LTCG_CPP"},
    {0x0052, "Utc1310p_POGO_I_C"},  {0x0053, "Utc1310p_POGO_I_CPP"}, {0x0054, "Utc1310p_POGO_O_C"},
    {0x0055, "Utc1310p_POGO_O_CPP"}, {0x0056, "Linker624"},         {0x0057, "Cvtomf624"},
    {0x0058, "Export624"},          {0x0059, "Implib624"},          {0x005a, "Linker710"},
    {0x005b, "Cvtomf710"},          {0x005c, "Export710"},          {0x005d, "Implib710"},
    {0x005e, "Cvtres710"},          {0x005f, "Utc1310_C"},          {0x0060, "Utc1310_CPP"},
    {0x0061, "Utc1310_C_Std"},      {0x0062, "Utc1310_CPP_Std"},    {0x0063, "Utc1310_LTCG_C"},
    {0x0064, "Utc1310_LTCG_CPP"},   {0x0065, "Utc1310_POGO_I_C"},   {0x0066, "Utc1310_POGO_I_CPP"},
    {0x0067, "Utc1310_POGO_O_C"},   {0x0068, "Utc1310_POGO_O_CPP"}, {0x0069, "AliasObj710"},
    {0x006a, "AliasObj710p"},       {0x006b, "Cvtpgd1310"},         {0x006c, "Cvtpgd1310p"},
    {0x006d, "Utc1400_C"},          {0x006e, "Utc1400_CPP"},        {0x006f, "Utc1400_C_Std"},
    {0x0070, "Utc1400_CPP_Std"},    {0x0071, "Utc1400_LTCG_C"},     {0x0072, "Utc1400_LTCG_CPP"},
    {0x0073, "Utc1400_POGO_I_C"},   {0x0074, "Utc1400_POGO_I_CPP"}, {0x0075, "Utc1400_POGO_O_C"},
    {0x0076, "Utc1400_POGO_O_CPP"}, {0x0077, "Cvtpgd1400"},         {0x0078, "Linker800"},
    {0x0079, "Cvtomf800"},          {0x007a, "Export800"},          {0x007b, "Implib800"},
    {0x007c, "Cvtres800"},          {0x007d, "Masm800"},            {0x007e, "AliasObj800"},
    {0x007f, "PhoenixPrerelease"},  {0x0080, "Utc1400_CVTCIL_C"},   {0x0081, "Utc1400_CVTCIL_CPP"},
    {0x0082, "Utc1400_LTCG_MSIL"},  {0x0083, "Utc1500_C"},          {0x0084, "Utc1500_CPP"},
    {0x0085, "Utc1500_C_Std"},      {0x0086, "Utc1500_CPP_Std"},    {0x0087, "Utc1500_CVTCIL_C"},
    {0x0088, "Utc1500_CVTCIL_CPP"}, {0x0089, "Utc1500_LTCG_C"},     {0x008a, "Utc1500_LTCG_CPP"},
    {0x008b, "Utc1500_LTCG_MSIL"},  {0x008c, "Utc1500_POGO_I_C"},   {0x008d, "Utc1500_POGO_I_CPP"},
    {0x008e, "Utc1500_POGO_O_C"},   {0x008f, "Utc1500_POGO_O_CPP"}, {0x0090, "Cvtpgd1500"},
    {0x0091, "Linker900"},          {0x0092, "Export900"},          {0x0093, "Implib900"},
    {0x0094, "Cvtres900"},          {0x0095, "Masm900"},            {0x0096, "AliasObj900"},
    {0x0097, "Resource"},           {0x0098, "AliasObj1000"},       {0x0099, "Cvtpgd1600"},
    {0x009a, "Cvtres1000"},         {0x009b, "Export1000"},         {0x009c, "Implib1000"},
    {0x009d, "Linker1000"},         {0x009e, "Masm1000"},           {0x009f, "Phx1600_C"},
    {0x00a0, "Phx1600_CPP"},        {0x00a1, "Phx1600_CVTCIL_C"},   {0x00a2, "Phx1600_CVTCIL_CPP"},
    {0x00a3, "Phx1600_LTCG_C"},     {0x00a4, "Phx1600_LTCG_CPP"},   {0x00a5, "Phx1600_LTCG_MSIL"},
    {0x00a6, "Phx1600_POGO_I_C"},   {0x00a7, "Phx1600_POGO_I_CPP"}, {0x00a8, "Phx1600_POGO_O_C"},
    {0x00a9, "Phx1600_POGO_O_CPP"}, {0x00aa, "Utc1600_C"},          {0x00ab, "Utc1600_CPP"},
    {0x00ac, "Utc1600_CVTCIL_C"},   {0x00ad, "Utc1600_CVTCIL_CPP"}, {0x00ae, "Utc1600_LTCG_C"},
    {0x00af, "Utc1600_LTCG_CPP"},   {0x00b0, "Utc1600_LTCG_MSIL"},  {0x00b1, "Utc1600_POGO_I_C"},
    {0x00b2, "Utc1600_POGO_I_CPP"}, {0x00b3, "Utc1600_POGO_O_C"},   {0x00b4, "Utc1600_POGO_O_CPP"},
    {0x00b5, "AliasObj1010"},       {0x00b6, "Cvtpgd1610"},         {0x00b7, "Cvtres1010"},
    {0x00b8, "Export1010"},         {0x00b9, "Implib1010"},         {0x00ba, "Linker1010"},
    {0x00bb, "Masm1010"},           {0x00bc, "Utc1610_C"},          {0x00bd, "Utc1610_CPP"},
    {0x00be, "Utc1610_CVTCIL_C"},   {0x00bf, "Utc1610_CVTCIL_CPP"}, {0x00c0, "Utc1610_LTCG_C"},
    {0x00c1, "Utc1610_LTCG_CPP"},   {0x00c2, "Utc1610_LTCG_MSIL"},  {0x00c3, "Utc1610_POGO_I_C"},
    {0x00c4, "Utc1610_POGO_I_CPP"}, {0x00c5, "Utc1610_POGO_O_C"},   {0x00c6, "Utc1610_POGO_O_CPP"},
    {0x00c7, "AliasObj1100"},       {0x00c8, "Cvtpgd1700"},         {0x00c9, "Cvtres1100"},
    {0x00ca, "Export1100"},         {0x00cb, "Implib1100"},         {0x00cc, "Linker1100"},
    {0x00cd, "Masm1100"},           {0x00ce, "Utc1700_C"},          {0x00cf, "Utc1700_CPP"},
    {0x00d0, "Utc1700_CVTCIL_C"},   {0x00d1, "Utc1700_CVTCIL_CPP"}, {0x00d2, "Utc1700_LTCG_C"},
    {0x00d3, "Utc1700_LTCG_CPP"},   {0x00d4, "Utc1700_LTCG_MSIL"},  {0x00d5, "Utc1700_POGO_I_C"},
    {0x00d6, "Utc1700_POGO_I_CPP"}, {0x00d7, "Utc1700_POGO_O_C"},   {0x00d8, "Utc1700_POGO_O_CPP"},
    {0x00d9, "AliasObj1200"},       {0x00da, "Cvtpgd1800"},         {0x00db, "Cvtres1200"},
    {0x00dc, "Export1200"},         {0x00dd, "Implib1200"},         {0x00de, "Linker1200"},
    {0x00df, "Masm1200"},           {0x00e0, "Utc1800_C"},          {0x00e1, "Utc1800_CPP"},
    {0x00e2, "Utc1800_CVTCIL_C"},   {0x00e4, "Utc1800_LTCG_C"},     {0x00e5, "Utc1800_LTCG_CPP"},
    {0x00e6, "Utc1800_LTCG_MSIL"},  {0x00e7, "Utc1800_POGO_I_C"},   {0x00e8, "Utc1800_POGO_I_CPP"},
    {0x00e9, "Utc1800_POGO_O_C"},   {0x00ea, "Utc1800_POGO_O_CPP"}, {0x00eb, "AliasObj1210"},
    {0x00ec, "Cvtpgd1810"},         {0x00ed, "Cvtres1210"},         {0x00ee, "Export1210"},
    {0x00ef, "Implib1210"},         {0x00f0, "Linker1210"},         {0x00f1, "Masm1210"},
    {0x00f2, "Utc1810_C"},          {0x00f3, "Utc1810_CPP"},        {0x00f4, "Utc1810_CVTCIL_C"},
    {0x00f5, "Utc1810_CVTCIL_CPP"}, {0x00f6, "Utc1810_LTCG_C"},     {0x00f7, "Utc1810_LTCG_CPP"},
    {0x00f8, "Utc1810_LTCG_MSIL"},  {0x00f9, "Utc1810_POGO_I_C"},   {0x00fa, "Utc1810_POGO_I_CPP"},
    {0x00fb, "Utc1810_POGO_O_C"},   {0x00fc, "Utc1810_POGO_O_CPP"}, {0x00fd, "AliasObj1400"},
    {0x00fe, "Cvtpgd1900"},         {0x00ff, "Cvtres1400"},         {0x0100, "Export1400"},
    {0x0101, "Implib1400"},         {0x0102, "Linker1400"},         {0x0103, "Masm1400"},
    {0x0104, "Utc1900_C"},          {0x0105, "Utc1900_CPP"},        {0x0106, "Utc1900_CVTCIL_C"},
    {0x0107, "Utc1900_CVTCIL_CPP"}, {0x0108, "Utc1900_LTCG_C"},     {0x0109, "Utc1900_LTCG_CPP"},
    {0x010a, "Utc1900_LTCG_MSIL"},  {0x010b, "Utc1900_POGO_I_C"},   {0x010c, "Utc1900_POGO_I_CPP"},
    {0x010d, "Utc1900_POGO_O_C"},   {0x010e, "Utc1900_POGO_O_CPP"},
};

// Name of a product id, or nullptr if it is not in the table.
inline const char* name(std::uint16_t id) {
    const auto it = std::lower_bound(std::begin(kProducts), std::end(kProducts), id,
                                     [](const Product& p, std::uint16_t v) { return p.id < v; });
    return it != std::end(kProducts) && it->id == id ? it->name : nullptr;
}

// Toolset families, newest first. A family is the major version of the
// build tools (MSVC 14.x has shipped with every Visual Studio since 2015);
// the Visual Studio names are Microsoft's for each major version.
enum class Family { V14, V12, V11, V10, V9, V8, V7, V6, V5, Other, Unknown };

inline const char* label(Family f) {
    switch (f) {
        case Family::V14:     return "VS 2015 and later (14.x)";
        case Family::V12:     return "VS 2013 (12.x)";
        case Family::V11:     return "VS 2012 (11.x)";
        case Family::V10:     return "VS 2010 (10.x)";
        case Family::V9:      return "VS 2008 (9.x)";
        case Family::V8:      return "VS 2005 (8.x)";
        case Family::V7:      return "VS .NET 2002 and 2003 (7.x)";
        case Family::V6:      return "Visual Studio 6.0 (6.x)";
        case Family::V5:      return "5.x";
        case Family::Other:   return "No toolset version";
        case Family::Unknown: return "Unknown product ids";
    }
    return "";
}

// Short form for --json.
inline const char* short_label(Family f) {
    switch (f) {
        case Family::V14:     return "14.x";
        case Family::V12:     return "12.x";
        case Family::V11:     return "11.x";
        case Family::V10:     return "10.x";
        case Family::V9:      return "9.x";
        case Family::V8:      return "8.x";
        case Family::V7:      return "7.x";
        case Family::V6:      return "6.x";
        case Family::V5:      return "5.x";
        case Family::Other:   return "none";
        case Family::Unknown: return "unknown";
    }
    return "";
}

// The family follows from the version in the name. Compiler back ends
// (Utc, Phx) and the PGO converter (Cvtpgd) carry the compiler version,
// which runs 6 ahead of the tools version (Utc1800 is VS 2013's 12.0) and
// jumped from 18 to 19 when the tools went from 12 to 14. The other tools
// carry the tools version itself: Linker1400, Masm710, Cvtres500, AliasObj60.
inline Family family(std::uint16_t id) {
    const char* n = name(id);
    if (!n) return Family::Unknown;
    const bool compiler = std::strncmp(n, "Utc", 3) == 0 || std::strncmp(n, "Phx", 3) == 0 ||
                          std::strncmp(n, "Cvtpgd", 6) == 0;
    const char* digits = n;
    while (*digits && !std::isdigit(static_cast<unsigned char>(*digits))) ++digits;
    std::size_t len = 0;
    while (std::isdigit(static_cast<unsigned char>(digits[len]))) ++len;
    // Import0 (link's own entry for imports), ILAsm100 (the .NET IL
    // assembler), Resource and PhoenixPrerelease have no tools version.
    if (len < 2 || std::strncmp(n, "ILAsm", 5) == 0) return Family::Other;

    int major = 0;
    if (compiler) {
        const int c = (digits[0] - '0') * 10 + (digits[1] - '0');
        major = c >= 19 ? 14 : c - 6;
    } else {
        major = len >= 4 ? (digits[0] - '0') * 10 + (digits[1] - '0') : digits[0] - '0';
    }
    switch (major) {
        case 14: return Family::V14;
        case 12: return Family::V12;
        case 11: return Family::V11;
        case 10: return Family::V10;
        case 9:  return Family::V9;
        case 8:  return Family::V8;
        case 7:  return Family::V7;
        case 6:  return Family::V6;
        case 5:  return Family::V5;
        default: return Family::Other;
    }
}

}  // namespace products
