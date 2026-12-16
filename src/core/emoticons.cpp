#include "emoticons.h"

#include <algorithm>
#include <cctype>

namespace msn::core {

namespace {

struct EmoticonDef {
    const char *shortcut;
    const char *name;
    bool caseSensitive;
};

// Verified directly against msnmsgr.exe 5.0.0540 UTF-16LE table @ 0x0040D3F0
static constexpr EmoticonDef kEmoticonTable[] = {
    {":-)", "smile", false},      {":)",  "smile", false},
    {":-D", "open_mouth", false}, {":D",  "open_mouth", false},
    {":-O", "surprised", false},  {":O",  "surprised", false},
    {":-P", "tongue", false},     {":P",  "tongue", false},
    {";-)", "wink", false},       {";)",  "wink", false},
    {":-(", "sad", false},        {":(",  "sad", false},
    {":-S", "confused", false},   {":S",  "confused", false},
    {":-|", "disappointed", false},{":|", "disappointed", false},
    {":'(", "crying", false},
    {":-$", "embarrassed", false},{":$",  "embarrassed", false},
    {":-@", "angry", false},      {":@",  "angry", false},
    {":-[", "vampire", false},    {":[",  "vampire", false},
    {"(H)", "cool", false},       {"(A)", "angel", false},
    {"(6)", "devil", false},      {"(L)", "heart", false},
    {"(U)", "broken_heart", false},{"(K)", "lips", false},
    {"(F)", "rose", false},       {"(W)", "wilted_rose", false},
    {"(G)", "gift", false},       {"(^)", "cake", false},
    {"(P)", "camera", false},     {"(~)", "film", false},
    {"(@)", "cat", false},        {"(&)", "dog", false},
    {"(T)", "phone", false},      {"(I)", "lightbulb", false},
    {"(8)", "music_note", false}, {"(S)", "moon", true},
    {"(*)", "star", false},       {"(E)", "envelope", false},
    {"(O)", "clock", false},      {"(M)", "msn_butterfly", false},
    {"(C)", "coffee", false},     {"(B)", "beer", false},
    {"(D)", "martini", false},    {"(Z)", "boy", false},
    {"(X)", "girl", false},       {"({)", "hug_left", false},
    {"(})", "hug_right", false},  {"(Y)", "thumbs_up", false},
    {"(N)", "thumbs_down", false},{"(?)", "question", false},
    {"(#)", "sun", false},        {"(R)", "rainbow", false},
    {"(%)", "handcuffs", false},
};

bool matches_at(const std::string &text, size_t pos, const EmoticonDef &def) {
    const char *s = def.shortcut;
    size_t i = 0;
    while (s[i] != '\0') {
        if (pos + i >= text.size()) return false;
        char a = text[pos + i];
        char b = s[i];
        if (!def.caseSensitive) {
            a = static_cast<char>(std::tolower(static_cast<unsigned char>(a)));
            b = static_cast<char>(std::tolower(static_cast<unsigned char>(b)));
        }
        if (a != b) return false;
        ++i;
    }
    return true;
}

} // namespace

size_t CEmoticons::table_size() {
    return sizeof(kEmoticonTable) / sizeof(kEmoticonTable[0]);
}

std::vector<EmoticonToken> CEmoticons::scan(const std::string &text) {
    std::vector<EmoticonToken> out;
    size_t pos = 0;
    while (pos < text.size()) {
        const EmoticonDef *best = nullptr;
        size_t bestLen = 0;
        for (const auto &def : kEmoticonTable) {
            if (matches_at(text, pos, def)) {
                size_t len = std::char_traits<char>::length(def.shortcut);
                if (len > bestLen) {
                    best = &def;
                    bestLen = len;
                }
            }
        }
        if (best) {
            out.push_back(EmoticonToken{pos, bestLen, text.substr(pos, bestLen), best->name});
            pos += bestLen;
        } else {
            ++pos;
        }
    }
    return out;
}

} // namespace msn::core
