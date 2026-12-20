#include "net.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int socklen_t;
static bool WouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
static bool InProgress() { int e = WSAGetLastError(); return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS; }
static void CloseFd(intptr_t fd) { closesocket((SOCKET)fd); }
static void SetNonBlocking(intptr_t fd) { u_long on = 1; ioctlsocket((SOCKET)fd, FIONBIO, &on); }
static void StartSockets() {
    static bool started = false;
    if (!started) { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); started = true; }
}
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
static bool WouldBlock() { return errno == EWOULDBLOCK || errno == EAGAIN; }
static bool InProgress() { return errno == EINPROGRESS; }
static void CloseFd(intptr_t fd) { close((int)fd); }
static void SetNonBlocking(intptr_t fd) { fcntl((int)fd, F_SETFL, fcntl((int)fd, F_GETFL, 0) | O_NONBLOCK); }
static void StartSockets() {}
#endif

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0  // macOS: SO_NOSIGPIPE below instead
#endif

static void Tune(intptr_t fd) {
    int one = 1;
    // Send small messages right away instead of bundling them (input lag).
    setsockopt((int)fd, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof(one));
#ifdef SO_NOSIGPIPE
    setsockopt((int)fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));  // a closed peer mustn't kill the game
#endif
    SetNonBlocking(fd);
}

bool NetListen(NetSocket& listener, int port) {
    StartSockets();
    intptr_t fd = (intptr_t)socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return false;
    int one = 1;
    setsockopt((int)fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);  // localhost and the local network
    addr.sin_port = htons((uint16_t)port);
    if (bind((int)fd, (sockaddr*)&addr, sizeof(addr)) != 0 || listen((int)fd, 1) != 0) {
        CloseFd(fd);
        return false;
    }
    SetNonBlocking(fd);
    listener.fd = fd;
    return true;
}

bool NetAccept(NetSocket& listener, NetSocket& out) {
    if (!listener.Open()) return false;
    intptr_t fd = (intptr_t)accept((int)listener.fd, nullptr, nullptr);
    if (fd < 0) return false;
    Tune(fd);
    out.fd = fd;
    return true;
}

bool NetConnect(NetSocket& s, const char* host, int port, int timeoutMs) {
    StartSockets();
    addrinfo hints = {}, *found = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    char portText[16];
    snprintf(portText, sizeof(portText), "%d", port);
    if (getaddrinfo(host, portText, &hints, &found) != 0 || !found) return false;

    intptr_t fd = (intptr_t)socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { freeaddrinfo(found); return false; }
    Tune(fd);
    int r = connect((int)fd, found->ai_addr, (socklen_t)found->ai_addrlen);
    freeaddrinfo(found);
    if (r != 0) {
        if (!InProgress()) { CloseFd(fd); return false; }
        // Wait for the connection, but not forever.
        fd_set w;
        FD_ZERO(&w);
        FD_SET(fd, &w);
        timeval tv = { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
        if (select((int)fd + 1, nullptr, &w, nullptr, &tv) <= 0) { CloseFd(fd); return false; }
        int err = 0;
        socklen_t len = sizeof(err);
        getsockopt((int)fd, SOL_SOCKET, SO_ERROR, (char*)&err, &len);
        if (err != 0) { CloseFd(fd); return false; }
    }
    s.fd = fd;
    return true;
}

void NetClose(NetSocket& s) {
    if (s.Open()) CloseFd(s.fd);
    s.fd = -1;
}

// Sends all of it. Waits a little if the send buffer is full (a slow peer).
static bool SendAll(NetSocket& s, const uint8_t* data, size_t len) {
    while (len > 0) {
        long n = (long)send((int)s.fd, (const char*)data, (int)len, MSG_NOSIGNAL);
        if (n > 0) { data += n; len -= (size_t)n; continue; }
        if (n < 0 && WouldBlock()) {
            fd_set w;
            FD_ZERO(&w);
            FD_SET(s.fd, &w);
            timeval tv = { 0, 200000 };
            if (select((int)s.fd + 1, nullptr, &w, nullptr, &tv) <= 0) return false;
            continue;
        }
        return false;
    }
    return true;
}

bool NetSendMessage(NetSocket& s, uint8_t type, const void* data, uint32_t len) {
    if (!s.Open()) return false;
    uint8_t header[5];
    uint32_t total = len + 1;  // type byte + payload
    header[0] = (uint8_t)(total >> 24);
    header[1] = (uint8_t)(total >> 16);
    header[2] = (uint8_t)(total >> 8);
    header[3] = (uint8_t)total;
    header[4] = type;
    return SendAll(s, header, 5) && (len == 0 || SendAll(s, (const uint8_t*)data, len));
}

bool NetReceive(NetSocket& s, std::vector<uint8_t>& inbox) {
    if (!s.Open()) return false;
    uint8_t buf[16384];
    for (;;) {
        long n = (long)recv((int)s.fd, (char*)buf, sizeof(buf), 0);
        if (n > 0) { inbox.insert(inbox.end(), buf, buf + n); continue; }
        if (n == 0) return false;          // the other side closed
        return WouldBlock();               // nothing more right now, or an error
    }
}

bool NetNextMessage(std::vector<uint8_t>& inbox, uint8_t& type, std::vector<uint8_t>& payload) {
    if (inbox.size() < 4) return false;
    uint32_t total = ((uint32_t)inbox[0] << 24) | ((uint32_t)inbox[1] << 16) | ((uint32_t)inbox[2] << 8) | inbox[3];
    if (total == 0 || inbox.size() < 4 + (size_t)total) return false;
    type = inbox[4];
    payload.assign(inbox.begin() + 5, inbox.begin() + 4 + total);
    inbox.erase(inbox.begin(), inbox.begin() + 4 + total);
    return true;
}

void NetSplitAddress(const std::string& address, std::string& host, int& port) {
    size_t colon = address.rfind(':');
    if (colon == std::string::npos) { host = address; return; }
    host = address.substr(0, colon);
    port = atoi(address.c_str() + colon + 1);
}

// --- UDP: finding games ---

bool NetUdpOpen(NetSocket& s, int bindPort) {
    StartSockets();
    intptr_t fd = (intptr_t)socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return false;
    int one = 1;
    setsockopt((int)fd, SOL_SOCKET, SO_BROADCAST, (const char*)&one, sizeof(one));
    setsockopt((int)fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));
#ifdef SO_REUSEPORT
    setsockopt((int)fd, SOL_SOCKET, SO_REUSEPORT, (const char*)&one, sizeof(one));  // more windows on one computer
#endif
    if (bindPort > 0) {
        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons((uint16_t)bindPort);
        if (bind((int)fd, (sockaddr*)&addr, sizeof(addr)) != 0) { CloseFd(fd); return false; }
    }
    SetNonBlocking(fd);
    s.fd = fd;
    return true;
}

static bool SendDatagram(NetSocket& s, uint32_t ip, int port, const void* data, int len) {
    if (!s.Open()) return false;
    sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_addr.s_addr = ip;
    to.sin_port = htons((uint16_t)port);
    return sendto((int)s.fd, (const char*)data, len, 0, (sockaddr*)&to, sizeof(to)) == len;
}

bool NetUdpSendTo(NetSocket& s, const char* ip, int port, const void* data, int len) {
    in_addr a;
    if (inet_pton(AF_INET, ip, &a) != 1) return false;
    return SendDatagram(s, a.s_addr, port, data, len);
}

bool NetUdpBroadcast(NetSocket& s, int port, const void* data, int len) {
    bool any = SendDatagram(s, htonl(INADDR_BROADCAST), port, data, len);
#ifndef _WIN32
    // Also each network's own broadcast address (some routers drop 255.255.255.255).
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) == 0) {
        for (ifaddrs* i = list; i; i = i->ifa_next) {
            if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
            if (!(i->ifa_flags & IFF_BROADCAST) || !i->ifa_broadaddr || (i->ifa_flags & IFF_LOOPBACK)) continue;
            any |= SendDatagram(s, ((sockaddr_in*)i->ifa_broadaddr)->sin_addr.s_addr, port, data, len);
        }
        freeifaddrs(list);
    }
#endif
    return any;
}

int NetUdpReceive(NetSocket& s, void* buf, int cap, std::string& fromIp) {
    if (!s.Open()) return 0;
    sockaddr_in from = {};
    socklen_t len = sizeof(from);
    long n = (long)recvfrom((int)s.fd, (char*)buf, cap, 0, (sockaddr*)&from, &len);
    if (n <= 0) return 0;
    char text[INET_ADDRSTRLEN] = "";
    inet_ntop(AF_INET, &from.sin_addr, text, sizeof(text));
    fromIp = text;
    return (int)n;
}

std::string NetLocalAddress() {
    StartSockets();
    // Ask the system which address it would use to reach the outside (nothing is sent).
    intptr_t fd = (intptr_t)socket(AF_INET, SOCK_DGRAM, 0);
    std::string result = "127.0.0.1";
    if (fd < 0) return result;
    sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_port = htons(53);
    inet_pton(AF_INET, "8.8.8.8", &to.sin_addr);
    if (connect((int)fd, (sockaddr*)&to, sizeof(to)) == 0) {
        sockaddr_in me = {};
        socklen_t len = sizeof(me);
        if (getsockname((int)fd, (sockaddr*)&me, &len) == 0 && me.sin_addr.s_addr != 0) {
            char text[INET_ADDRSTRLEN] = "";
            inet_ntop(AF_INET, &me.sin_addr, text, sizeof(text));
            result = text;
        }
    }
    CloseFd(fd);
    return result;
}

std::string NetComputerName() {
    StartSockets();
    char name[256] = "";
    if (gethostname(name, sizeof(name) - 1) != 0 || !name[0]) return "Someone";
    std::string n = name;
    size_t dot = n.find('.');
    if (dot != std::string::npos) n = n.substr(0, dot);  // "Bastians-MacBook.local" -> "Bastians-MacBook"
    return n;
}
