#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "tcp_stream.h"

#include <algorithm>
#include <thread>

namespace msn::net {

namespace {

constexpr int kSlice = 100; // Longest single wait before looking at the cancel flag again

int remaining_ms(std::chrono::steady_clock::time_point deadline) {
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
        deadline - std::chrono::steady_clock::now()).count();
    return left > 0 ? static_cast<int>(left) : 0;
}

#ifdef _WIN32
// A program that uses only this library has nobody else to start WinSock.
void start_native() {
    [[maybe_unused]] static const int once = [] { WSADATA wsa{}; return WSAStartup(MAKEWORD(2, 2), &wsa); }();
}
void close_native(intptr_t s) { closesocket(static_cast<SOCKET>(s)); }
int send_native(intptr_t s, const char *p, size_t n) { return ::send(static_cast<SOCKET>(s), p, static_cast<int>(n), 0); }
int recv_native(intptr_t s, char *p, size_t n) { return ::recv(static_cast<SOCKET>(s), p, static_cast<int>(n), 0); }
bool would_block() {
    const int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS;
}
void prepare_native(intptr_t s) {
    u_long on = 1;
    ioctlsocket(static_cast<SOCKET>(s), FIONBIO, &on);
    BOOL now = TRUE;
    setsockopt(static_cast<SOCKET>(s), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char *>(&now), sizeof(now));
}
int problem_native(intptr_t s) {
    int problem = 0, size = sizeof(problem);
    getsockopt(static_cast<SOCKET>(s), SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&problem), &size);
    return problem;
}
#else
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
void start_native() {}
void close_native(intptr_t s) { ::close(static_cast<int>(s)); }
// Writing to a connection the other side closed must fail, not end the program with a signal.
int send_native(intptr_t s, const char *p, size_t n) {
    return static_cast<int>(::send(static_cast<int>(s), p, n, MSG_NOSIGNAL));
}
int recv_native(intptr_t s, char *p, size_t n) { return static_cast<int>(::recv(static_cast<int>(s), p, n, 0)); }
bool would_block() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS || errno == EINTR; }
void prepare_native(intptr_t s) {
    const int fd = static_cast<int>(s), on = 1;
    ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    ::fcntl(fd, F_SETFD, FD_CLOEXEC);
    ::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
#ifdef SO_NOSIGPIPE
    ::setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
#endif
}
int problem_native(intptr_t s) {
    int problem = 0;
    socklen_t size = sizeof(problem);
    ::getsockopt(static_cast<int>(s), SOL_SOCKET, SO_ERROR, &problem, &size);
    return problem;
}
#endif

struct Watch {
    intptr_t sock;
    bool writing;
};

// Above zero when a socket is ready or has failed, zero when the time is up, below zero on an error.
int wait_native(const std::vector<Watch> &watched, int milliseconds) {
    if (watched.empty()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
        return 0;
    }
#ifdef _WIN32
    fd_set reading, writing, failed;
    FD_ZERO(&reading);
    FD_ZERO(&writing);
    FD_ZERO(&failed);
    bool reads = false, writes = false;
    for (const auto &w : watched) { // FD_SET ignores anything past its limit of 64
        const auto s = static_cast<SOCKET>(w.sock);
        if (w.writing) FD_SET(s, &writing);
        else FD_SET(s, &reading);
        FD_SET(s, &failed);
        (w.writing ? writes : reads) = true;
    }
    timeval tv{milliseconds / 1000, (milliseconds % 1000) * 1000};
    return ::select(0, reads ? &reading : nullptr, writes ? &writing : nullptr, &failed, &tv);
#else
    std::vector<pollfd> list;
    for (const auto &w : watched)
        list.push_back({static_cast<int>(w.sock), static_cast<short>(w.writing ? POLLOUT : POLLIN), 0});
    const int n = ::poll(list.data(), static_cast<nfds_t>(list.size()), milliseconds);
    return n < 0 && errno == EINTR ? 0 : n;
#endif
}

} // namespace

void TcpStream::close_socket() {
    if (sock_ >= 0) close_native(sock_);
    sock_ = -1;
    state_ = State::Closed;
}

void TcpStream::close() {
    close_socket();
    addresses_.clear();
    rxBuf_.clear();
}

bool TcpStream::try_next_address() {
    close_socket();
    while (!addresses_.empty()) {
        const Address a = std::move(addresses_.back());
        addresses_.pop_back();
        const auto fd = static_cast<intptr_t>(::socket(a.family, a.type, a.protocol));
        if (fd < 0) continue;
        prepare_native(fd);
        const auto *where = reinterpret_cast<const sockaddr *>(a.bytes.data());
#ifdef _WIN32
        const int n = ::connect(static_cast<SOCKET>(fd), where, static_cast<int>(a.bytes.size()));
#else
        const int n = ::connect(static_cast<int>(fd), where, static_cast<socklen_t>(a.bytes.size()));
#endif
        if (n != 0 && !would_block()) {
            close_native(fd);
            continue;
        }
        sock_ = fd;
        state_ = n == 0 ? State::Open : State::Connecting;
        tryUntil_ = Clock::now() + share_;
        return true;
    }
    return false;
}

bool TcpStream::start(const std::string &host, uint16_t port) {
    close();
    start_native();
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo *found = nullptr;
    if (::getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &found) != 0 || !found) return false;
    for (const auto *a = found; a; a = a->ai_next)
        addresses_.push_back({a->ai_family, a->ai_socktype, a->ai_protocol,
                              std::string(reinterpret_cast<const char *>(a->ai_addr), static_cast<size_t>(a->ai_addrlen))});
    ::freeaddrinfo(found);
    std::reverse(addresses_.begin(), addresses_.end());
    // One dead address must not use up the time of the others.
    share_ = std::chrono::milliseconds(timeoutMs_ / static_cast<int>(addresses_.size()));
    return try_next_address();
}

TcpStream::State TcpStream::advance() {
    if (state_ != State::Connecting) return state_;
    const bool ready = wait_native({{sock_, true}}, 0) != 0;
    if (ready && problem_native(sock_) == 0) state_ = State::Open;
    else if (ready || Clock::now() >= tryUntil_) try_next_address();
    return state_;
}

bool TcpStream::connect(const std::string &host, uint16_t port) {
    if (!start(host, port)) return false;
    while (advance() == State::Connecting && !cancelled())
        wait_native({{sock_, true}}, std::min(kSlice, remaining_ms(tryUntil_)));
    if (cancelled()) close();
    return is_open();
}

bool TcpStream::send_all(const std::string &bytes) {
    if (!is_open()) return false;
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs_);
    size_t sent = 0;
    while (sent < bytes.size()) {
        const int n = send_native(sock_, bytes.data() + sent, bytes.size() - sent);
        if (n > 0) {
            sent += static_cast<size_t>(n);
            continue;
        }
        if (n == 0 || !would_block() || !remaining_ms(deadline) || cancelled()) {
            close(); // Half a command cannot be taken back.
            return false;
        }
        wait_native({{sock_, true}}, kSlice);
    }
    return true;
}

bool TcpStream::fill(int milliseconds) {
    const int ready = wait_native({{sock_, false}}, milliseconds);
    if (!ready) return true;
    char tmp[4096];
    const int n = ready > 0 ? recv_native(sock_, tmp, sizeof(tmp)) : -1;
    if (n > 0) rxBuf_.append(tmp, static_cast<size_t>(n));
    return n > 0 || (n < 0 && ready > 0 && would_block());
}

PollResult TcpStream::poll_command(msn::msnp8::MsnpCommand &out, int milliseconds) {
    using msn::msnp8::ReadResult;
    const auto deadline = Clock::now() + std::chrono::milliseconds(milliseconds);
    while (true) {
        size_t used = 0;
        const auto result = msn::msnp8::read_command(rxBuf_, out, used);
        if (result == ReadResult::Command) {
            rxBuf_.erase(0, used);
            return PollResult::Command;
        }
        if (result == ReadResult::Invalid || !is_open()) {
            close();
            return PollResult::Closed;
        }
        if (cancelled()) return PollResult::Idle;
        const int left = remaining_ms(deadline);
        const size_t before = rxBuf_.size();
        if (!fill(std::min(left, kSlice))) {
            close();
            return PollResult::Closed;
        }
        if (!left && rxBuf_.size() == before) return PollResult::Idle;
    }
}

bool TcpStream::recv_command(msn::msnp8::MsnpCommand &out) {
    while (!cancelled()) {
        const auto result = poll_command(out, 1000);
        if (result != PollResult::Idle) return result == PollResult::Command;
    }
    return false;
}

bool TcpStream::read_until(const std::string &mark, size_t limit, std::string &out) {
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs_);
    while (true) {
        const size_t at = rxBuf_.find(mark);
        if (at != std::string::npos && at + mark.size() <= limit) {
            out = rxBuf_.substr(0, at + mark.size());
            rxBuf_.erase(0, out.size());
            return true;
        }
        if (!is_open() || rxBuf_.size() > limit || cancelled() || !remaining_ms(deadline) ||
            !fill(std::min(kSlice, remaining_ms(deadline))))
            return false;
    }
}

void TcpStream::wait_any(const std::vector<const TcpStream *> &streams, int milliseconds) {
    std::vector<Watch> watched;
    for (const auto *s : streams)
        if (s->sock_ >= 0) watched.push_back({s->sock_, s->state_ == State::Connecting});
    wait_native(watched, milliseconds);
}

} // namespace msn::net
