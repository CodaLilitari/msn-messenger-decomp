#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace msn::crypto {

// Exact MSNP8 CHL ProductID and ProductKey decoded from msnmsgr.exe 5.0.0540
// XOR-0xB7 tables at 0x00465080 (ProductID) and 0x004079A8 (ProductKey).
static constexpr const char *kMsnp8ProductId  = "PROD0038W!61ZTF9";
static constexpr const char *kMsnp8ProductKey = "VT6PX?UQTM4WM%YR";

std::array<uint8_t, 16> md5_bytes(const uint8_t *data, size_t len);
std::string md5_hex(const std::string &input);

// Exact msnmsgr.exe 0x004FC5CD CHL solver: MD5Hex(challenge + kMsnp8ProductKey)
std::string solve_msnp8_chl(const std::string &challenge,
                            const std::string &productKey = kMsnp8ProductKey);

} // namespace msn::crypto
