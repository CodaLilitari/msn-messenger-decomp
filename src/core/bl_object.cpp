#include "bl_object.h"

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
        if (!tok.empty()) {
            out.push_back(std::atoi(tok.c_str()));
        }
    }
    return out;
}

} // namespace

bool CBLObject::apply_command(const msn::msnp8::MsnpCommand &cmd) {
    using namespace msn::msnp8;
    switch (cmd.fourcc) {
        case cmd::kSYN:
            // SYN <trid> <newVer> [<contactCount> <groupCount>]
            if (cmd.params.size() >= 2) {
                listVersion = static_cast<uint32_t>(std::strtoul(cmd.params[1].c_str(), nullptr, 10));
                return true;
            }
            return false;

        case cmd::kGTC:
            if (!cmd.params.empty()) {
                gtcSetting = cmd.params.back();
                return true;
            }
            return false;

        case cmd::kBLP:
            if (!cmd.params.empty()) {
                blpSetting = cmd.params.back();
                return true;
            }
            return false;

        case cmd::kLST:
            // MSNP8: LST <passport> <friendlyName> <listMask> [groupCsv]
            if (cmd.params.size() >= 3) {
                CBuddy &b = buddies_[cmd.params[0]];
                b.passport = cmd.params[0];
                b.friendlyName = msn::passport::url_decode(cmd.params[1]);
                b.lists = static_cast<uint32_t>(std::strtoul(cmd.params[2].c_str(), nullptr, 10));
                if (cmd.params.size() >= 4) {
                    b.groupIds = parse_group_ids(cmd.params[3]);
                }
                return true;
            }
            return false;

        case cmd::kILN:
            // ILN <trid> <status> <passport> <friendlyName> [clientId]
            if (cmd.params.size() >= 4) {
                CBuddy &b = buddies_[cmd.params[2]];
                b.passport = cmd.params[2];
                b.status = cmd.params[1];
                b.friendlyName = msn::passport::url_decode(cmd.params[3]);
                if (cmd.params.size() >= 5) b.clientId = cmd.params[4];
                return true;
            }
            return false;

        case cmd::kNLN:
            // NLN <status> <passport> <friendlyName> [clientId]
            if (cmd.params.size() >= 3) {
                CBuddy &b = buddies_[cmd.params[1]];
                b.passport = cmd.params[1];
                b.status = cmd.params[0];
                b.friendlyName = msn::passport::url_decode(cmd.params[2]);
                if (cmd.params.size() >= 4) b.clientId = cmd.params[3];
                return true;
            }
            return false;

        case cmd::kFLN:
            // FLN <passport>
            if (!cmd.params.empty()) {
                auto it = buddies_.find(cmd.params[0]);
                if (it != buddies_.end()) {
                    it->second.status = "FLN";
                }
                return true;
            }
            return false;

        default:
            // Handle LSG (not in initial 38 FourCC list? Check verb directly!)
            if (cmd.verb == "LSG" && cmd.params.size() >= 2) {
                int gid = std::atoi(cmd.params[0].c_str());
                groups_[gid] = CGroup{gid, msn::passport::url_decode(cmd.params[1])};
                return true;
            }
            return false;
    }
}

const CBuddy *CBLObject::find_buddy(const std::string &passport) const {
    auto it = buddies_.find(passport);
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
