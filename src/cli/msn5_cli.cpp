// Portable MSNP8 command-line client for Escargot / LAN MSN Messenger 5.0 servers
// Signs in, prints the contact list and leaves. Linux and macOS only.
#include <cstdlib>
#include <iostream>
#include <string>

#include <unistd.h>

#include "msnp8.h"
#include "mns_session.h"
#include "bl_object.h"
#include "passport_http.h"

int main(int argc, char **argv) {
    const bool ask = argc == 5 && std::string(argv[3]) == "--passport";
    if (argc != 4 && !ask) {
        std::cout << "MSN Messenger 5.0 (5.0.0540 Decomp) MSNP8 CLI\n"
                     "Usage: msn5_cli <host[:port]> <e-mail address> --passport <http address>\n"
                     "       msn5_cli <host[:port]> <e-mail address> <ticket>\n"
                     "The first form asks for the password, or takes it from MSN_PASSWORD, and has it checked at\n"
                     "the given address, such as http://127.0.0.1:8081/rdr/pprdr.asp for a private server.\n"
                     "This program has no TLS. Use the second form when the Passport address needs https.\n";
        return argc == 1 ? 0 : 2;
    }

    msn::msnp8::Endpoint ep{};
    if (!msn::msnp8::parse_endpoint(argv[1], ep)) {
        std::cerr << "Invalid server: " << argv[1] << "\n";
        return 1;
    }

    const std::string email = argv[2];
    msn::passport::TwnAuthResult answer;
    auto ticket = [&](const std::string &challenge) -> std::string {
        if (!ask) return argv[3];
        const char *typed = std::getenv("MSN_PASSWORD");
        if (!typed) typed = getpass("Password: ");
        answer = msn::passport::request_ticket({argv[4], email, typed ? typed : "", challenge});
        return answer.ticket;
    };

    msn::net::CMNSNet mns;
    std::string err;
    if (!mns.login(ep, email, ticket, err)) {
        std::cerr << "Sign-in failed: " << (answer.errorDetail.empty() ? err : answer.errorDetail) << "\n";
        return 2;
    }
    std::cout << "Signed in as " << mns.friendly_name() << " <" << mns.email() << ">\n";

    msn::core::CBLObject bl;
    if (!mns.sync_and_go_online(bl, "NLN", &err)) {
        std::cerr << "The contact list did not arrive: " << err << "\n";
        mns.sign_out();
        return 3;
    }

    // The server reports who is online just after this client's own status.
    msn::msnp8::MsnpCommand command{};
    while (mns.poll_server_command(bl, command, 500) == msn::net::PollResult::Command) {}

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
