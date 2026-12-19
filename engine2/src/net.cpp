#include "net.hpp"
#include <chrono>
#include <thread>
#include <sstream>
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/select.h>
#include <netinet/tcp.h>
#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#endif
namespace tide {
namespace {
#ifdef _WIN32
using Handle = SOCKET;
const Handle bad = INVALID_SOCKET;
void closeFd(Handle s) {
    closesocket(s);
}
void startup() {
    static WSADATA data;
    static int status = WSAStartup(MAKEWORD(2, 2), &data);
    if (status)
        throw std::runtime_error("Network unavailable");
}
void blocking(Handle s, bool value) {
    u_long v = value ? 0 : 1;
    ioctlsocket(s, FIONBIO, &v);
}
using Size = int;
#else
using Handle = int;
const Handle bad = -1;
void closeFd(Handle s) {
    close(s);
}
void startup() {
}
void blocking(Handle s, bool value) {
    int f = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, value ? f & ~O_NONBLOCK : f | O_NONBLOCK);
}
using Size = socklen_t;
#endif
bool ready(Handle fd, bool write, int ms) {
    fd_set f;
    FD_ZERO(&f);
    FD_SET(fd, &f);
    timeval tv{ms / 1000, (ms % 1000) * 1000};
    return select(int(fd + 1), write ? nullptr : &f, write ? &f : nullptr, nullptr, &tv) > 0;
}
sockaddr_in addr(const std::string &host, int port) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    if (port < 1 || port > 65535 || inet_pton(AF_INET, host.c_str(), &a.sin_addr) != 1)
        throw std::runtime_error("Expected an IPv4 address and port");
    return a;
}
std::string pack(Order o) {
    return std::to_string(o.verb) + " " + std::to_string(o.who) + " " + std::to_string(o.at) + " " +
           std::to_string(o.arg);
}
Order unpack(std::istream &in) {
    Order o;
    if (!(in >> o.verb >> o.who >> o.at >> o.arg) || !o.sane())
        throw std::runtime_error("Invalid order");
    return o;
}
} // namespace
struct Connection {
    Handle fd = bad;
    std::string buffer;
    ~Connection() {
        if (fd != bad)
            closeFd(fd);
    }
    void configure() {
        int yes = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (char *)&yes, sizeof yes);
#ifdef _WIN32
        DWORD timeout = 2000;
#else
        timeval timeout{2, 0};
#endif
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout, sizeof timeout);
    }
    void write(const std::string &text) {
        size_t pos = 0;
        while (pos < text.size()) {
#ifdef _WIN32
            int flags = 0;
#else
            int flags = MSG_NOSIGNAL;
#endif
            int n = ::send(fd, text.data() + pos, int(text.size() - pos), flags);
            if (n <= 0)
                throw std::runtime_error("Peer left the match");
            pos += n;
        }
    }
    bool line(std::string &out) {
        while (true) {
            auto i = buffer.find('\n');
            if (i != std::string::npos) {
                if (i > 65536)
                    throw std::runtime_error("Oversize frame");
                out = buffer.substr(0, i);
                buffer.erase(0, i + 1);
                return true;
            }
            if (buffer.size() > 65536)
                throw std::runtime_error("Oversize frame");
            if (!ready(fd, false, 0))
                return false;
            char block[8192];
            int n = recv(fd, block, sizeof block, 0);
            if (n <= 0)
                throw std::runtime_error("Connection closed");
            buffer.append(block, n);
        }
    }
};
Client::Client() = default;
Client::~Client() = default;
void Client::join(std::string host, int port) {
    startup();
    auto a = addr(host, port);
    auto c = std::make_unique<Connection>();
    c->fd = socket(AF_INET, SOCK_STREAM, 0);
    if (c->fd == bad)
        throw std::runtime_error("No TCP socket");
    blocking(c->fd, false);
    if (connect(c->fd, (sockaddr *)&a, sizeof a) != 0) {
        int err = 0;
        Size len = sizeof err;
        if (!ready(c->fd, true, 2100) || getsockopt(c->fd, SOL_SOCKET, SO_ERROR, (char *)&err, &len) || err)
            throw std::runtime_error("Server unreachable");
    }
    blocking(c->fd, true);
    c->configure();
    channel = std::move(c);
    side = -1;
    started = false;
    channel->write("TIDELINE-6\n");
}
bool Client::send(Order o) {
    if (!started || !o.sane())
        return false;
    channel->write(pack(o) + "\n");
    return true;
}
void Client::poll(World &world) {
    std::string line;
    for (int packets = 0; packets < 12 && channel->line(line); packets++) {
        std::istringstream in(line);
        char op;
        if (!(in >> op))
            throw std::runtime_error("Missing header");
        if (op == 'P' && side == -1) {
            if (!(in >> side) || side < 0 || side >= MaxPlayers)
                throw std::runtime_error("Invalid player slot");
        } else if (op == 'M' && !started && side >= 0) {
            std::string mapData = line.substr(2);
            std::replace(mapData.begin(), mapData.end(), ';', '\n');
            Map m;
            if (!m.decode(mapData) || side >= m.count || m.bots[side] > 0)
                throw std::runtime_error("Incompatible battlefield");
            world = World(m, 0);
            started = true;
        } else if (op == 'F' && started) {
            int tick, num;
            uint64_t hash;
            if (!(in >> tick >> hash >> num) || tick != world.tick + 1 || num < 0 || num > 1024)
                throw std::runtime_error("Bad frame");
            for (int i = 0; i < num; i++) {
                int s = -1;
                in >> s;
                auto o = unpack(in);
                if (world.botLevel(s) || !world.command(s, o))
                    throw std::runtime_error("Order disagreement");
            }
            world.step();
            if (world.hash() != hash)
                throw std::runtime_error("Simulation diverged");
            if (world.winner >= 0)
                return;
        } else
            throw std::runtime_error("Protocol mismatch");
    }
}
// Server accepts one session with up to eight seats. Clients submit intent, never
// side IDs or state. Every client replays only accepted orders in server order.
int serve(const std::string &address, int port, Map m, int maxTicks) {
    if (!m.playable() || maxTicks < 0)
        throw std::runtime_error("Invalid match settings");
    int humans = 0;
    for (int i = 0; i < m.count; ++i) {
        if (m.bots[i] < 0)
            m.bots[i] = 0;
        humans += m.bots[i] == 0;
    }
    if (!humans)
        throw std::runtime_error("Choose at least one human player");
    startup();
    Connection listener;
    listener.fd = socket(AF_INET, SOCK_STREAM, 0);
    auto a = addr(address, port);
    if (listener.fd == bad)
        throw std::runtime_error("No TCP socket");
#ifndef _WIN32
    int opt = 1;
    setsockopt(listener.fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
    if (bind(listener.fd, (sockaddr *)&a, sizeof a) || listen(listener.fd, humans))
        throw std::runtime_error("Cannot listen");
    std::cout << "READY " << address << " " << port << std::endl;
    Connection peers[MaxPlayers];
    for (int i = 0; i < m.count; i++) {
        if (m.bots[i])
            continue;
        auto &p = peers[i];
        p.fd = accept(listener.fd, nullptr, nullptr);
        if (p.fd == bad)
            throw std::runtime_error("Accept failed");
        p.configure();
        std::string line;
        for (int k = 0; k < 250 && !p.line(line); k++)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        if (line != "TIDELINE-6")
            throw std::runtime_error("Expected Tideline peer");
        p.write("P " + std::to_string(i) + "\n");
    }
    auto str = m.encode();
    std::replace(str.begin(), str.end(), '\n', ';');
    for (auto &p : peers)
        if (p.fd != bad)
            p.write("M " + str + "\n");
    World world(m, 0);
    auto deadline = std::chrono::steady_clock::now();
    while (world.winner < 0 && (!maxTicks || world.tick < maxTicks)) {
        deadline += std::chrono::milliseconds(1000 / Hz);
        int count = 0;
        std::string orders;
        // Equal per-seat input budgets bound the accepted frame to 1024
        // orders, including bursts from large control groups.
        for (int i = 0; i < m.count; i++) {
            if (m.bots[i])
                continue;
            std::string line;
            for (int n = 0; n < std::min(512, 1024 / humans) && peers[i].line(line); n++) {
                if (line.size() > 80)
                    throw std::runtime_error("Order too long");
                std::istringstream in(line);
                auto o = unpack(in);
                if (world.command(i, o)) {
                    count++;
                    orders += " " + std::to_string(i) + " " + pack(o);
                }
            }
        }
        world.step();
        std::string frame = "F " + std::to_string(world.tick) + " " + std::to_string(world.hash()) + " " +
                            std::to_string(count) + orders + "\n";
        for (auto &p : peers)
            if (p.fd != bad)
                p.write(frame);
        std::this_thread::sleep_until(deadline);
    }
    std::cout << "FINAL " << world.tick << " " << world.hash() << " " << world.journal.size() << std::endl;
    return 0;
}
} // namespace tide
