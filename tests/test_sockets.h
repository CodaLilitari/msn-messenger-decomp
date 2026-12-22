#pragma once
// Sockets for the small servers that the tests run. The same calls on every system.
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <cstddef>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

#ifdef _WIN32
inline const int winsock_started = [] { WSADATA wsa{}; return WSAStartup(MAKEWORD(2, 2), &wsa); }();
inline void close_socket(int fd) { ::closesocket(static_cast<SOCKET>(fd)); }
#else
inline void close_socket(int fd) { ::close(fd); }
#endif
// Windows numbers its sockets low enough for an int.
inline int tcp_socket() { return static_cast<int>(::socket(AF_INET, SOCK_STREAM, 0)); }
inline int accept_one(int listener) { return static_cast<int>(::accept(listener, nullptr, nullptr)); }
inline int send_some(int fd, const void *data, size_t size) {
    return static_cast<int>(::send(fd, static_cast<const char *>(data), static_cast<int>(size), MSG_NOSIGNAL));
}
inline int receive_some(int fd, void *data, size_t size) {
    return static_cast<int>(::recv(fd, static_cast<char *>(data), static_cast<int>(size), 0));
}
