#include "net.hpp"
#include <chrono>
#include <thread>
#include <fstream>
#include <cerrno>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <random>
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
constexpr const char *Protocol = "TIDELINE-11";
constexpr const char *ResumeProtocol = "RESUME11";
// Match the peer to the rules before allocating a seat. v10 cannot run
// TIDE6 orders, and v9 cannot parse a TIDE5 map even for cosmetic weather.
bool accepts(const Map &map, const std::string &version, bool resume = false) {
    if (version == (resume ? ResumeProtocol : Protocol))
        return true;
    return !map.beta && (version == (resume ? "RESUME10" : "TIDELINE-10") ||
                         (map.environment == Environment{} && version == (resume ? "RESUME9" : "TIDELINE-9")));
}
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
bool socketReady(Handle fd, bool write, int ms) {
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
struct Disconnected : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct Connection {
    std::unique_ptr<ClientStream> stream;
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
        if (stream) {
            if (!stream->write(text))
                throw Disconnected("Online connection closed");
            return;
        }
        size_t pos = 0;
        while (pos < text.size()) {
#ifdef _WIN32
            int flags = 0;
#else
            int flags = MSG_NOSIGNAL;
#endif
            int n = ::send(fd, text.data() + pos, int(text.size() - pos), flags);
            if (n <= 0)
                throw Disconnected("Peer left the match");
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
            if (stream) {
                char block[8192];
                int n = stream->read(block, sizeof block);
                if (n < 0)
                    throw Disconnected("Online connection closed");
                if (!n)
                    return false;
                buffer.append(block, n);
                continue;
            }
            if (!socketReady(fd, false, 0))
                return false;
            char block[8192];
            int n = recv(fd, block, sizeof block, 0);
            if (n <= 0)
                throw Disconnected("Connection closed");
            buffer.append(block, n);
        }
    }
};
Client::Client() = default;
Client::~Client() = default;
static std::unique_ptr<Connection> connectTo(const StreamFactory &factory, const std::string &host,
                                             int port, int timeout = 2100) {
    if (!host.empty() && host.front() == '@') {
        if (!factory || !port || host.size() > 11 || host.size() < 2 ||
            host.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ234567", 1) !=
                std::string::npos)
            throw std::runtime_error("Invalid online room");
        auto online = std::make_unique<Connection>();
        online->stream = factory(host.substr(1));
        return online;
    }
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
        if (!socketReady(c->fd, true, timeout) ||
            getsockopt(c->fd, SOL_SOCKET, SO_ERROR, (char *)&err, &len) || err)
            throw std::runtime_error("Server unreachable");
    }
    blocking(c->fd, true);
    c->configure();
    return c;
}
PlayerStats Client::readStats(const std::filesystem::path &path) {
    std::ifstream file(path);
    std::string version, extra;
    PlayerStats s;
    if (!(file >> version >> s.matches >> s.wins >> s.draws >> s.losses >> s.kills >> s.deployed >>
          s.credits >> s.ticks) ||
        version != "STATS1" || file >> extra || s.matches > 1000000000 || s.wins > s.matches ||
        s.draws > s.matches || s.losses > s.matches || s.matches != s.wins + s.draws + s.losses ||
        s.kills > INT64_MAX || s.deployed > INT64_MAX || s.credits > INT64_MAX || s.ticks > INT64_MAX)
        return {};
    return s;
}

// Personal records are local, never used as credentials or simulation input.
// Count only the final validated frame of a real result. Truncated tests,
// observers, abandoned games and resumed snapshots do not add matches.
void Client::record(const World &world) {
    if (spectator || statsPath.empty() || !world.active(side) || world.winner < 0)
        return;
    auto totals = readStats(statsPath);
    auto &p = world.players[side];
    ++totals.matches;
    if (world.won(side))
        ++totals.wins;
    else if (world.winner == Draw)
        ++totals.draws;
    else
        ++totals.losses;
    totals.kills += p.kills;
    totals.deployed += p.deployed;
    totals.credits += p.banked;
    totals.ticks += world.tick;
    auto temp = statsPath;
    temp += ".new";
    std::ofstream file(temp, std::ios::trunc);
    file << "STATS1 " << totals.matches << ' ' << totals.wins << ' ' << totals.draws << ' ' << totals.losses
         << ' ' << totals.kills << ' ' << totals.deployed << ' ' << totals.credits << ' ' << totals.ticks
         << '\n';
    file.close();
    std::error_code ec;
    if (file)
        std::filesystem::rename(temp, statsPath, ec);
    if (!file || ec) {
        std::filesystem::remove(temp, ec);
        std::cerr << "Could not save multiplayer statistics\n";
    }
}

void Client::join(std::string host, int number, JoinMode mode) {
    channel = connectTo(transport, host, number);
    address = host;
    port = number;
    side = -1;
    round = votes = connected = humans = 0;
    started = ready = lobby = reconnecting = false;
    ticket.clear();
    restarting = hasPreview = false;
    snapshot.clear();
    spectator = mode == JoinMode::Watch;
    matchmaking = mode == JoinMode::Quick;
    advanced = arenaBusy = false;
    seats = votesBySeat = spectators = queuePosition = queueSize = 0;
    lastPacket = Clock::now();
    channel->write(std::string(Protocol) + (spectator ? " WATCH" : matchmaking ? " QUICK" : "") + "\n");
}
std::string Client::resumeCode() const {
    if (!started || !lobby || ticket.size() != 32)
        return {};
    return address + " " + std::to_string(port) + " " + ticket;
}
void Client::resume(const std::string &code) {
    std::istringstream in(code);
    std::string extra;
    if (started || channel || !(in >> address >> port >> ticket) || in >> extra || ticket.size() != 32 ||
        ticket.find_first_not_of("0123456789abcdef") != std::string::npos)
        throw std::runtime_error("No saved lobby seat");
    channel = connectTo(transport, address, port);
    restarting = true;
    lastPacket = Clock::now();
    channel->write(std::string(ResumeProtocol) + " " + ticket + "\n");
}
void Client::reconnect() {
    if (!lobby || !started || ticket.empty())
        throw std::runtime_error("Connection closed");
    channel.reset();
    retry = Clock::now() + std::chrono::milliseconds(350);
    if (!reconnecting)
        expires = Clock::now() + std::chrono::seconds(60);
    reconnecting = true;
}
void Client::setReady(bool value) {
    if (!lobby || spectator || matchmaking || reconnecting || ready == value)
        return;
    try {
        channel->write(value ? "V 1\n" : "V 0\n");
    } catch (const Disconnected &) {
        reconnect();
    }
}
bool Client::send(Order o) {
    if (!started || spectator || reconnecting || (lobby && connected < humans) || !o.sane())
        return false;
    try {
        channel->write(pack(o) + "\n");
        return true;
    } catch (const Disconnected &) {
        reconnect();
        return false;
    }
}
void Client::poll(World &world) {
    if (reconnecting) {
        if (Clock::now() >= expires)
            throw std::runtime_error("Rejoin timed out");
        if (!channel) {
            if (Clock::now() < retry)
                return;
            try {
                channel = connectTo(transport, address, port, 250);
                lastPacket = Clock::now();
                channel->write(std::string(Protocol) + " " + ticket + " " + std::to_string(round) + " " +
                               std::to_string(world.tick) + " " + std::to_string(world.hash()) + "\n");
            } catch (const std::runtime_error &) {
                reconnect();
                return;
            }
        }
    }
    try {
        receive(world);
        if ((lobby || restarting || spectator || matchmaking) &&
            Clock::now() - lastPacket >= std::chrono::seconds(8))
            throw Disconnected("Heartbeat timed out");
    } catch (const Disconnected &) {
        // Once the final frame was checked, a private host may close
        // when the first commander leaves. Preserve everyone's debrief.
        if (started && world.winner >= 0) {
            lobby = reconnecting = false;
            return;
        }
        if (spectator)
            throw std::runtime_error("Observer feed closed");
        if (restarting)
            throw std::runtime_error("Seat unavailable or expired");
        reconnect();
    }
}
void Client::receive(World &world) {
    std::string line;
    for (int packets = 0; packets < 12 && channel->line(line); packets++) {
        lastPacket = Clock::now();
        std::istringstream in(line);
        char op;
        if (!(in >> op))
            throw std::runtime_error("Missing header");
        if (op == 'I' && address == "@new" && !started && !lobby) {
            std::string code;
            if (!(in >> code) || code.size() != 10 ||
                code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ234567") != std::string::npos)
                throw std::runtime_error("Invalid invitation");
            address = "@" + code;
        } else if (op == 'X') {
            throw std::runtime_error(line.size() > 2 && line.size() < 128 ? line.substr(2)
                                                                          : "Server rejected join");
        } else if (op == 'W' && spectator && !started && !lobby) {
            if (!(in >> restarting >> matchmaking))
                throw std::runtime_error("Invalid observer welcome");
            side = 0; // A valid camera focus only. The server assigns no seat.
            lobby = true;
        } else if (op == 'Q' && matchmaking && !spectator && !started && side == -1) {
            if (!(in >> queuePosition >> queueSize >> humans >> arenaBusy) || queuePosition < 1 ||
                queueSize < queuePosition || queueSize > 64 || humans < 1 || humans > MaxPlayers)
                throw std::runtime_error("Invalid match queue");
            lobby = true;
        } else if (op == 'D' && restarting) {
            if (line.size() < 3 || snapshot.size() + line.size() > 8000002)
                throw std::runtime_error("Invalid lobby snapshot");
            snapshot += line.substr(2);
        } else if (op == 'S' && restarting) {
            uint64_t hash;
            if (!(in >> side >> round >> matchmaking >> hash) || round < 1)
                throw std::runtime_error("Invalid seat");
            std::replace(snapshot.begin(), snapshot.end(), ';', '\n');
            if (!world.restore(snapshot) || world.hash() != hash || !world.active(side) ||
                (!spectator && world.botLevel(side)))
                throw std::runtime_error("Seat restore failed");
            snapshot.clear();
            advanced = world.map.advanced;
            preview = world.start;
            hasPreview = true;
            lobby = started = true;
            restarting = false;
        } else if (op == 'P' && !spectator && side == -1 && !restarting) {
            if (!(in >> side) || side < 0 || side >= MaxPlayers)
                throw std::runtime_error("Invalid player slot");
            if (in >> ticket) {
                if (ticket.size() != 32)
                    throw std::runtime_error("Invalid session ticket");
                lobby = true;
            }
        } else if (op == 'B' && lobby && !started) {
            auto data = line.substr(2);
            std::replace(data.begin(), data.end(), ';', '\n');
            if (!preview.decode(data) || preview.mission || !preview.playable() || side >= preview.count)
                throw std::runtime_error("Bad lobby map");
            advanced = preview.advanced;
            hasPreview = true;
        } else if (op == 'L' && lobby) {
            if (!(in >> connected >> humans >> votes >> ready >> seats >> votesBySeat >> spectators) ||
                connected < (spectator ? 0 : 1) || spectators < 0 || spectators > MaxPlayers ||
                connected > humans || humans > MaxPlayers || votes < 0 || votes > connected)
                throw std::runtime_error("Invalid lobby status");
        } else if (op == 'H' && (lobby || matchmaking)) {
            channel->write("H\n");
        } else if (op == 'R' && reconnecting) {
            int tick;
            uint64_t hash;
            if (!(in >> tick >> hash) || tick != world.tick || hash != world.hash())
                throw std::runtime_error("Rejoin diverged");
            reconnecting = false;
        } else if (op == 'E' && lobby) {
            throw std::runtime_error("A commander did not reconnect in time");
        } else if (op == 'M' && (!started || (lobby && !reconnecting)) && side >= 0) {
            std::string mapData = line.substr(2);
            std::replace(mapData.begin(), mapData.end(), ';', '\n');
            Map m;
            if (!m.decode(mapData) || m.mission || !m.playable() || side >= m.count || (!spectator && m.bots[side] > 0))
                throw std::runtime_error("Incompatible battlefield");
            world = World(m, 0);
            advanced = m.advanced;
            arenaBusy = false;
            queuePosition = queueSize = 0;
            started = true;
            ready = false;
            ++round;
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
            if (world.winner >= 0) {
                record(world);
                if (matchmaking && !spectator)
                    lobby = false;
                return;
            }
            // A fixed-duration host can send the last tick and close while a
            // client is busy rendering. Deliver the validated batch before
            // polling the socket for EOF. The next poll still sees a disconnect.
            if (!lobby && !spectator && !matchmaking && channel->buffer.empty())
                return;
        } else
            throw std::runtime_error("Protocol mismatch");
    }
}
#include "lobby.inc"
// Server accepts one session with up to eight seats. Clients submit intent, never
// side IDs or state. Every client replays only accepted orders in server order.
int serve(const std::string &address, int port, Map m, int maxTicks, bool lobby, int spectators,
          bool matchmaking) {
    if (m.mission || !m.playable() || maxTicks < 0 || spectators < 0 || spectators > MaxPlayers)
        throw std::runtime_error("Invalid match settings");
    int humans = 0;
    for (int i = 0; i < m.count; ++i) {
        if (m.bots[i] < 0)
            m.bots[i] = 0;
        humans += m.bots[i] == 0;
    }
    if (!humans)
        throw std::runtime_error("Choose at least one human player");
    if (matchmaking && humans < 2)
        throw std::runtime_error("Matchmaking needs at least two human seats");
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
    if (bind(listener.fd, (sockaddr *)&a, sizeof a) || listen(listener.fd, humans + spectators + 8))
        throw std::runtime_error("Cannot listen");
    std::cout << "READY " << address << " " << port << std::endl;
    if (lobby || spectators || matchmaking)
        return hostLobby(listener, m, humans, maxTicks, spectators, matchmaking);
    Connection peers[MaxPlayers];
    for (int i = 0; i < m.count; i++) {
        if (m.bots[i])
            continue;
        auto &p = peers[i];
        for (;;) {
            p.fd = accept(listener.fd, nullptr, nullptr);
            if (p.fd == bad)
                throw std::runtime_error("Accept failed");
            p.configure();
            try {
                std::string line;
                for (int k = 0; k < 250 && !p.line(line); ++k)
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                if (accepts(m, line)) {
                    p.write("P " + std::to_string(i) + "\n");
                    break;
                }
                p.write("X Use Join server and the same game version as the host.\n");
            } catch (const std::runtime_error &) {
            }
            closeFd(p.fd);
            p.fd = bad;
            p.buffer.clear();
        }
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
