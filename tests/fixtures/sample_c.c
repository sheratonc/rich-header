/* sample_c.c: the C part of the rich-header test fixture.
 *
 * Compiled as C, so the linker records it under the C compiler's product id
 * (Utc1900_C), separately from the C++ file. MessageBeep comes from an
 * import library that build.cmd makes with lib.exe, so the fixture also
 * shows what lib records. */

#include <stddef.h>

__declspec(dllimport) int __stdcall MessageBeep(unsigned type);

__declspec(dllexport) int sample_beep(void)
{
    return MessageBeep(0xFFFFFFFFu);
}

__declspec(dllexport) unsigned sample_sum(const unsigned char* bytes, size_t size)
{
    unsigned sum = 0;
    for (size_t i = 0; i < size; ++i) {
        sum = (sum << 5 | sum >> 27) ^ bytes[i];
    }
    return sum;
}
