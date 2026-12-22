#pragma once
// One TCP connection to a notification server, a switchboard or a plain HTTP server, through WinSock2
// or POSIX sockets. No wait lasts longer than its time limit, and another thread can cut every wait
// short through the cancel flag.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "msnp8.h"

namespace msn::net {

enum class PollResult { Command, Idle, Closed };

class TcpStream {
public:
    enum class State { Closed, Connecting, Open };

    TcpStream() = default;
    ~TcpStream() { close(); }
    TcpStream(const TcpStream &) = delete;
    TcpStream &operator=(const TcpStream &) = delete;

    // How long connect(), send_all() and read_until() may take.
    void set_timeout(int milliseconds) { timeoutMs_ = milliseconds; }
    void set_cancel(const std::atomic<bool> *flag) { cancel_ = flag; }

    // Look up the name and begin to connect. False when that already failed.
    bool start(const std::string &host, uint16_t port);
    // Carry a started connection forward without waiting.
    State advance();
    // start(), then wait for the result.
    bool connect(const std::string &host, uint16_t port);
    void close();
    State state() const { return state_; }
    bool is_open() const { return state_ == State::Open; }

    bool send_all(const std::string &bytes);
    // Wait up to the given time for one command.
    PollResult poll_command(msn::msnp8::MsnpCommand &out, int milliseconds);
    // Wait for one command with no time limit. False when the connection ends.
    bool recv_command(msn::msnp8::MsnpCommand &out);
    // Read up to and including `mark`. For HTTP headers.
    bool read_until(const std::string &mark, size_t limit, std::string &out);

    // Sleep until one of the connections needs attention or the time is up.
    static void wait_any(const std::vector<const TcpStream *> &streams, int milliseconds);

private:
    using Clock = std::chrono::steady_clock;
    struct Address {
        int family, type, protocol;
        std::string bytes; // A sockaddr
    };

    bool cancelled() const { return cancel_ && cancel_->load(); }
    void close_socket();
    bool try_next_address();
    bool fill(int milliseconds); // Read what has arrived. False when the connection ended.

    intptr_t sock_ = -1;
    State state_ = State::Closed;
    int timeoutMs_ = 20000;
    const std::atomic<bool> *cancel_ = nullptr;
    std::vector<Address> addresses_; // Still to be tried, last one first
    Clock::time_point tryUntil_{};
    std::chrono::milliseconds share_{0};
    std::string rxBuf_;
};

} // namespace msn::net
