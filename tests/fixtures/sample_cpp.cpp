// sample_cpp.cpp: the C++ part of the rich-header test fixture.
//
// Compiled as C++, so the linker records it under Utc1900_CPP. It uses the
// standard library so that the C++ runtime's import library is linked in
// too. Built by build.cmd.

#include <string>
#include <vector>

extern "C" __declspec(dllexport) int sample_words(const char* text)
{
    std::vector<std::string> words(1);
    for (const char* p = text; *p; ++p) {
        if (*p == ' ') {
            if (!words.back().empty()) words.emplace_back();
        } else {
            words.back().push_back(*p);
        }
    }
    if (words.back().empty()) words.pop_back();
    return static_cast<int>(words.size());
}
