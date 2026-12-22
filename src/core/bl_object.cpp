#include "bl_object.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

#include "../net/passport_twn.h"

namespace msn::core {

namespace {

std::vector<int> parse_group_ids(const std::string &csv) {
    std::vector<int> out;
    std::istringstream iss(csv);
    std::string tok;
    while (std::getline(iss, tok, ',')) {
        uint32_t id = 0;
        if (msn::msnp8::read_number(tok, id)) out.push_back(static_cast<int>(id));
    }
    return out;
}

} // namespace

std::string fold_address(const std::string &address) {
    std::string out = address;
    for (char &c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
    return out;
}

CBuddy &CBLObject::entry(const std::string &passport) {
    CBuddy &b = buddies_[fold_address(passport)];
    if (b.passport.empty()) b.passport = passport;
    return b;
}

bool CBLObject::apply_command(const msn::msnp8::MsnpCommand &cmd) {
    using namespace msn::msnp8;
    const auto &p = cmd.params;
    auto number = [&](size_t i) { return static_cast<uint32_t>(std::strtoul(p[i].c_str(), nullptr, 10)); };
    auto text = [&](size_t i) { return msn::passport::url_decode(p[i]); };
    // Changes to the list carry the request number, or 0 for a notice, and the new list version.
    auto mask = [&](size_t i) -> uint32_t {
        if (p[i] == "FL") return LIST_FL;
        if (p[i] == "AL") return LIST_AL;
        if (p[i] == "BL") return LIST_BL;
        return p[i] == "RL" ? static_cast<uint32_t>(LIST_RL) : 0;
    };

    switch (cmd.fourcc) {
        case cmd::kSYN:
            // SYN <trid> <newVer> [<contactCount> <groupCount>]
            if (p.size() < 2) return false;
            listVersion = number(1);
            return true;

        case cmd::kGTC:
            if (p.empty()) return false;
            gtcSetting = p.back();
            return true;

        case cmd::kBLP:
            if (p.empty()) return false;
            blpSetting = p.back();
            return true;

        case cmd::kLSG:
            // LSG <id> <name> 0
            if (p.size() < 2) return false;
            groups_[static_cast<int>(number(0))] = CGroup{static_cast<int>(number(0)), text(1)};
            return true;

        case cmd::kLST: {
            // MSNP8: LST <passport> <friendlyName> <listMask> [groupCsv]
            if (p.size() < 3) return false;
            CBuddy &b = entry(p[0]);
            b.friendlyName = text(1);
            b.lists = number(2);
            b.groupIds = p.size() >= 4 ? parse_group_ids(p[3]) : std::vector<int>{};
            return true;
        }

        case cmd::kILN:
        case cmd::kNLN: {
            // ILN <trid> <status> <passport> <friendlyName> [clientId]. NLN has no request number.
            const size_t at = cmd.fourcc == cmd::kILN ? 1 : 0;
            if (p.size() < at + 3) return false;
            CBuddy &b = entry(p[at + 1]);
            b.status = p[at];
            b.friendlyName = text(at + 2);
            if (p.size() >= at + 4) b.clientId = p[at + 3];
            return true;
        }

        case cmd::kFLN: {
            // FLN <passport>
            if (p.empty()) return false;
            auto it = buddies_.find(fold_address(p[0]));
            if (it != buddies_.end()) it->second.status = "FLN";
            return true;
        }

        case cmd::kADD: {
            // ADD <trid> <list> <version> <passport> <friendlyName> [group]
            if (p.size() < 5 || !mask(1)) return false;
            listVersion = number(2);
            CBuddy &b = entry(p[3]);
            // Adding somebody sends a placeholder name back. Keep the one that person chose.
            if (b.friendlyName.empty() || (b.status == "FLN" && !(b.lists & LIST_FL))) b.friendlyName = text(4);
            b.lists |= mask(1);
            if (mask(1) == LIST_FL) {
                const int group = p.size() >= 6 ? static_cast<int>(number(5)) : 0;
                if (std::find(b.groupIds.begin(), b.groupIds.end(), group) == b.groupIds.end()) b.groupIds.push_back(group);
            }
            return true;
        }

        case cmd::kREM: {
            // REM <trid> <list> <version> <passport> [group]. With a group only that copy goes away.
            if (p.size() < 4 || !mask(1)) return false;
            listVersion = number(2);
            auto it = buddies_.find(fold_address(p[3]));
            if (it == buddies_.end()) return true;
            CBuddy &b = it->second;
            if (mask(1) == LIST_FL && p.size() >= 5) {
                b.groupIds.erase(std::remove(b.groupIds.begin(), b.groupIds.end(), static_cast<int>(number(4))), b.groupIds.end());
                if (!b.groupIds.empty()) return true;
            }
            b.lists &= ~mask(1);
            if (mask(1) == LIST_FL) {
                b.groupIds.clear();
                b.status = "FLN"; // The server no longer reports this person
            }
            if (!b.lists) buddies_.erase(it);
            return true;
        }

        case cmd::kREA: {
            // REA <trid> <version> <passport> <friendlyName>
            if (p.size() < 4) return false;
            listVersion = number(1);
            auto it = buddies_.find(fold_address(p[2]));
            if (it != buddies_.end()) it->second.friendlyName = text(3);
            return true;
        }

        case cmd::kADG:
            // ADG <trid> <version> <name> <id> 0
            if (p.size() < 4) return false;
            listVersion = number(1);
            groups_[static_cast<int>(number(3))] = CGroup{static_cast<int>(number(3)), text(2)};
            return true;

        case cmd::kREG:
            // REG <trid> <version> <id> <name> 0
            if (p.size() < 4) return false;
            listVersion = number(1);
            groups_[static_cast<int>(number(2))] = CGroup{static_cast<int>(number(2)), text(3)};
            return true;

        case cmd::kRMG: {
            // RMG <trid> <version> <id>
            if (p.size() < 3) return false;
            listVersion = number(1);
            const int id = static_cast<int>(number(2));
            groups_.erase(id);
            for (auto &item : buddies_) {
                auto &ids = item.second.groupIds;
                ids.erase(std::remove(ids.begin(), ids.end(), id), ids.end());
                if (ids.empty() && (item.second.lists & LIST_FL)) ids.push_back(0);
            }
            return true;
        }

        default:
            return false;
    }
}

const CBuddy *CBLObject::find_buddy(const std::string &passport) const {
    auto it = buddies_.find(fold_address(passport));
    return (it == buddies_.end()) ? nullptr : &it->second;
}

std::vector<CBuddy> CBLObject::forward_list_online() const {
    std::vector<CBuddy> out;
    for (const auto &kv : buddies_) {
        if ((kv.second.lists & LIST_FL) && kv.second.status != "FLN") {
            out.push_back(kv.second);
        }
    }
    return out;
}

std::vector<CBuddy> CBLObject::forward_list_offline() const {
    std::vector<CBuddy> out;
    for (const auto &kv : buddies_) {
        if ((kv.second.lists & LIST_FL) && kv.second.status == "FLN") {
            out.push_back(kv.second);
        }
    }
    return out;
}

} // namespace msn::core
