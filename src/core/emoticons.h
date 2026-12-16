#pragma once

#include <string>
#include <vector>

namespace msn::core {

struct EmoticonToken {
    size_t offset = 0;
    size_t length = 0;
    std::string shortcut;
    std::string canonicalName;
};

// Reconstructed from msnmsgr.exe 5.0.0540 UTF-16LE CEmoticons table @ 0x0040D3F0.
// Contains shortcut strings and canonical labels only (no copyrighted bitmap assets).
class CEmoticons {
public:
    static std::vector<EmoticonToken> scan(const std::string &text);
    static size_t table_size();
};

} // namespace msn::core
