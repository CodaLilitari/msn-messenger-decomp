#include "msnp_chl.h"
#include "md5.h"

#include <array>
#include <cstdint>
#include <cstring>

namespace msn::msnp {

namespace {

inline uint32_t load_le32(const uint8_t *p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline void store_le32(uint8_t *p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

std::string bytes_to_hex(const uint8_t *data, size_t len) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out.push_back(kHex[(data[i] >> 4) & 0x0Fu]);
        out.push_back(kHex[data[i] & 0x0Fu]);
    }
    return out;
}

} // namespace

std::string solve_chl_md5(const std::string &challenge, const std::string &productKey) {
    return msn::crypto::md5_hex(challenge + productKey);
}

// Exact reconstruction of retail 7.5.0324 msnmsgr.exe!0x007B221A + caller 0x0073BB14
std::string solve_chl_msnp11(const std::string &challenge,
                             const std::string &productId,
                             const std::string &productKey) {
    constexpr uint64_t kMod = 0x7FFFFFFFULL;
    constexpr uint64_t kMagic = 0x0E79A9C1ULL;

    // 1. Raw 16-byte MD5(challenge + productKey) -> 4 masked little-endian uint32_t words
    std::string keyInput = challenge + productKey;
    std::array<uint8_t, 16> md5Bytes = msn::crypto::md5_bytes(
        reinterpret_cast<const uint8_t *>(keyInput.data()), keyInput.size());
    uint64_t md5Int[4];
    for (int i = 0; i < 4; ++i) {
        md5Int[i] = static_cast<uint64_t>(load_le32(md5Bytes.data() + i * 4) & 0x7FFFFFFFu);
    }

    // 2. Concatenate challenge + productId and pad with ASCII '0' (0x30) to a multiple of 8 bytes
    std::string chl = challenge + productId;
    size_t rem = chl.size() % 8;
    if (rem != 0) {
        chl.append(8 - rem, '0');
    }
    const size_t numDwords = chl.size() / 4;
    if (numDwords < 2 || (numDwords & 1u) != 0) {
        return bytes_to_hex(md5Bytes.data(), 16);
    }

    // 3. 64-bit modular accumulator loop (matches 0x007B2258..0x007B239C)
    uint64_t high = 0;
    uint64_t low = 0;
    for (size_t i = 0; i < numDwords; i += 2) {
        uint64_t w0 = load_le32(reinterpret_cast<const uint8_t *>(chl.data()) + i * 4);
        uint64_t w1 = load_le32(reinterpret_cast<const uint8_t *>(chl.data()) + (i + 1) * 4);

        uint64_t temp = (w0 * kMagic) % kMod;
        temp = ((temp + high) * md5Int[0] + md5Int[1]) % kMod;
        low += temp;

        high = ((w1 + temp) * md5Int[2] + md5Int[3]) % kMod;
        low += high;
    }

    uint32_t keyHigh = static_cast<uint32_t>((high + md5Int[1]) % kMod);
    uint32_t keyLow  = static_cast<uint32_t>((low  + md5Int[3]) % kMod);

    // 4. XOR [keyHigh, keyLow, keyHigh, keyLow] into the 4 little-endian MD5 dwords (0x0073BC4B..0x0073BC5F)
    uint32_t outWords[4];
    for (int i = 0; i < 4; ++i) {
        outWords[i] = load_le32(md5Bytes.data() + i * 4) ^ ((i % 2 == 0) ? keyHigh : keyLow);
        store_le32(md5Bytes.data() + i * 4, outWords[i]);
    }
    return bytes_to_hex(md5Bytes.data(), 16);
}

std::string solve_chl_for_era(const msn::eras::EraProfile &era,
                              const std::string &challenge) {
    if (era.chlAlgo == msn::eras::ChlAlgo::ClassicMd5) {
        return solve_chl_md5(challenge, era.productKey);
    }
    return solve_chl_msnp11(challenge, era.productId, era.productKey);
}

std::string format_qry_for_era(uint32_t trid,
                               const msn::eras::EraProfile &era,
                               const std::string &challenge) {
    std::string digest = solve_chl_for_era(era, challenge);
    return "QRY " + std::to_string(trid) + " " + era.productId + " " +
           std::to_string(digest.size()) + "\r\n" + digest;
}

} // namespace msn::msnp
