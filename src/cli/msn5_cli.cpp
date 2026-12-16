// Portable MSNP8 command-line client for Escargot / LAN MSN Messenger 5.0 servers
#include <iostream>
#include <string>

#include "msnp8.h"
#include "mns_session.h"
#include "bl_object.h"
#include "emoticons.h"

int main(int argc, char **argv) {
    if (argc < 4) {
        std::cout << "MSN Messenger 5.0 (5.0.0540 Decomp) MSNP8 CLI\n"
                  << "Usage: msn5_cli <host[:port]> <email> <passport_ticket>\n"
                  << "Example: msn5_cli m1.escargot.chat:1863 user@escargot.chat 't=...'\n";
        return 0;
    }

    msn::msnp8::Endpoint ep{};
    if (!msn::msnp8::parse_endpoint(argv[1], ep)) {
        std::cerr << "Invalid endpoint: " << argv[1] << "\n";
        return 1;
    }

    const std::string email  = argv[2];
    const std::string ticket = argv[3];

    msn::net::CMNSNet mns;
    std::string err;
    if (!mns.login(ep, email, [&](const std::string &) { return ticket; }, err)) {
        std::cerr << "Login failed: " << err << "\n";
        return 2;
    }
    std::cout << "Signed in as " << mns.friendly_name() << " <" << mns.email() << ">\n";

    msn::core::CBLObject bl;
    if (!mns.sync_and_go_online(bl, "NLN")) {
        std::cerr << "Contact list sync failed.\n";
        mns.sign_out();
        return 3;
    }

    std::cout << "List version " << bl.listVersion << " | " << bl.buddy_count() << " contacts synced.\n";
    for (const auto &b : bl.forward_list_online()) {
        std::cout << "  [ONLINE:" << b.status << "] " << b.friendlyName << " <" << b.passport << ">\n";
    }
    for (const auto &b : bl.forward_list_offline()) {
        std::cout << "  [OFFLINE] " << b.friendlyName << " <" << b.passport << ">\n";
    }

    mns.sign_out();
    return 0;
}
