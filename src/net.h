#pragma once
// A tiny TCP wrapper for playing over the network (localhost or the local
// network). Everything is non-blocking: call these once per frame and they
// return straight away.
//
// No raylib in here on purpose: on Windows the socket headers pull in
// windows.h, whose names clash with raylib's (Rectangle, CloseWindow...).

#include <cstdint>
#include <string>
#include <vector>

constexpr int NET_DEFAULT_PORT = 7777;
constexpr int NET_DISCOVERY_PORT = 7778;  // hosts announce themselves here (UDP broadcast)

struct NetSocket {
    intptr_t fd = -1;
    bool Open() const { return fd >= 0; }
};

// Host: start listening for a player to join. False if the port is taken.
bool NetListen(NetSocket& listener, int port);
// Host: true (and `out` set) when someone has connected.
bool NetAccept(NetSocket& listener, NetSocket& out);
// Join: connect to a host (waits at most timeoutMs). False if nobody answers.
bool NetConnect(NetSocket& s, const char* host, int port, int timeoutMs = 2000);
void NetClose(NetSocket& s);

// Messages: a 4-byte length, a 1-byte type, then the payload.
// Send queues the whole message (false if the connection is gone).
bool NetSendMessage(NetSocket& s, uint8_t type, const void* data, uint32_t len);
// Reads what has arrived. False if the connection closed.
bool NetReceive(NetSocket& s, std::vector<uint8_t>& inbox);
// Takes one complete message out of the inbox, if there is one.
bool NetNextMessage(std::vector<uint8_t>& inbox, uint8_t& type, std::vector<uint8_t>& payload);

// --- Finding games on the local network (UDP) ---
// A UDP socket that can broadcast; bindPort > 0 also listens on that port
// (several windows on one computer can listen on the same port).
bool NetUdpOpen(NetSocket& s, int bindPort);
bool NetUdpSendTo(NetSocket& s, const char* ip, int port, const void* data, int len);
bool NetUdpBroadcast(NetSocket& s, int port, const void* data, int len);  // the whole local network
// One datagram if there is one (its length), 0 if none, and who sent it.
int  NetUdpReceive(NetSocket& s, void* buf, int cap, std::string& fromIp);

// This computer's address on the local network (e.g. "192.168.1.20"), or "127.0.0.1".
std::string NetLocalAddress();
// This computer's name, short ("Bastians-MacBook").
std::string NetComputerName();

// "192.168.1.20:7777" -> host and port (port stays as given if there's none).
void NetSplitAddress(const std::string& address, std::string& host, int& port);
