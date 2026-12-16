#pragma once

// Numeric resource identifiers cataloged from unmodified msgslang.dll (5.0.0540).
// Contains numeric IDs only (no copyrighted localized strings or bitmaps).

namespace msn::res {

// 16 RT_MENU resource IDs present in msgslang.dll 5.0.0540
static constexpr unsigned int kMenuIds[] = {
    109, 110, 200, 208, 210, 211, 223, 224,
    242, 252, 253, 273, 297, 299, 300, 30011,
};

// 38 RT_DIALOG resource IDs present in msgslang.dll 5.0.0540
static constexpr unsigned int kDialogIds[] = {
    144, 152, 154, 200, 201, 202, 205, 207, 212, 213,
    221, 225, 226, 229, 232, 233, 237, 238, 239, 240,
    247, 254, 258, 260, 261, 262, 263, 264, 270, 281,
    282, 285, 289, 290, 298, 300, 301, 302,
};

} // namespace msn::res
