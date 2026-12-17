#pragma once
// Clean-room MSNP8–MSNP21 CHL/QRY challenge solver.
//
// - ClassicMd5 (MSNP8/10): MD5(challenge + productKey)
// - Msnp11Hash64 (MSNP11–21): Instruction-verified against retail MSN 7.5.0324
//   msnmsgr.exe @ 0x007B221A & caller @ 0x0073BB14 (and identical in 8.5 @ 0x004DFC3F,
//   14.0 presim.dll @ 0x5F14A03F, and 16.4 presim.dll @ 0x10032440).

#include <string>
#include "msn_eras.h"

namespace msn::msnp {

// Compute classic MSNP8/10 MD5 challenge response
std::string solve_chl_md5(const std::string &challenge, const std::string &productKey);

// Compute MSNP11–MSNP21 64-bit modular hash XOR MD5 challenge response
std::string solve_chl_msnp11(const std::string &challenge,
                             const std::string &productId,
                             const std::string &productKey);

// Dispatch automatically according to EraProfile
std::string solve_chl_for_era(const msn::eras::EraProfile &era,
                              const std::string &challenge);

// Format complete QRY wire frame ("QRY <trid> <prodId> 32\r\n<digest>")
std::string format_qry_for_era(uint32_t trid,
                               const msn::eras::EraProfile &era,
                               const std::string &challenge);

} // namespace msn::msnp
