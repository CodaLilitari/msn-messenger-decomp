#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "msnp8.h"

namespace msn::core {

// MSNP8 contact list membership bitmask (LST <passport> <friendly> <lists> [groups])
enum ListMask : uint32_t {
    LIST_FL = 1u << 0, // Forward List (1)
    LIST_AL = 1u << 1, // Allow List   (2)
    LIST_BL = 1u << 2, // Block List   (4)
    LIST_RL = 1u << 3, // Reverse List (8)
};

struct CBuddy {
    std::string passport;
    std::string friendlyName; // URL-decoded UTF-8 display name
    std::string status = "FLN";
    uint32_t    lists  = 0;
    std::vector<int> groupIds;
    std::string clientId; // optional capability flags
};

struct CGroup {
    int         id = 0;
    std::string name;
};

// Sign-in names are e-mail addresses, compared without regard to case.
std::string fold_address(const std::string &address);

// Reconstructed from msnmsgr.exe 5.0.0540 RTTI (`CBLObject` / `CBuddyList` / `CGroups`)
class CBLObject {
public:
    uint32_t listVersion = 0;
    std::string gtcSetting = "A"; // A=Alert, N=No alert
    std::string blpSetting = "AL"; // AL=Allow all except BL, BL=Block all except AL

    // Apply incoming MSNP8 commands: SYN, GTC, BLP, LSG, LST, ILN, NLN, FLN, ADD, REM, REA, ADG, REG and
    // RMG, whether they are part of the list, a reply to a change or a notice. False for anything else.
    bool apply_command(const msn::msnp8::MsnpCommand &cmd);

    const CBuddy *find_buddy(const std::string &passport) const;
    std::vector<CBuddy> forward_list_online() const;
    std::vector<CBuddy> forward_list_offline() const;
    const std::map<std::string, CBuddy> &buddies() const { return buddies_; } // By folded address
    const std::map<int, CGroup> &groups() const { return groups_; }
    size_t buddy_count() const { return buddies_.size(); }

private:
    CBuddy &entry(const std::string &passport);

    std::map<std::string, CBuddy> buddies_;
    std::map<int, CGroup> groups_;
};

} // namespace msn::core
