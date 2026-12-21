#pragma once
#include "sim.hpp"
#include <chrono>
#include <filesystem>
#include <memory>
#include <functional>
namespace tide {
struct Connection;
struct ClientStream {
    virtual ~ClientStream() = default;
    virtual int read(char *data, int size) = 0;
    virtual bool write(const std::string &text) = 0;
};
using StreamFactory = std::function<std::unique_ptr<ClientStream>(const std::string &)>;
enum class JoinMode { Play, Watch, Quick };
struct PlayerStats {
    uint64_t matches = 0, wins = 0, draws = 0, losses = 0;
    uint64_t kills = 0, deployed = 0, credits = 0, ticks = 0;
};
class Client {
    std::unique_ptr<Connection> channel;
    StreamFactory transport;
    std::string address, ticket, snapshot;
    std::filesystem::path statsPath;
    bool restarting = false;
    int port = 0;
    using Clock = std::chrono::steady_clock;
    Clock::time_point expires{}, retry{}, lastPacket{};
    void receive(World &world);
    void record(const World &world);

  public:
    int side = -1, round = 0, connected = 0, humans = 0, votes = 0;
    bool started = false, lobby = false, ready = false, reconnecting = false;
    bool spectator = false, matchmaking = false, advanced = false;
    int spectators = 0, queuePosition = 0, queueSize = 0;
    bool arenaBusy = false;
    int seats = 0, votesBySeat = 0;
    Map preview{};
    bool hasPreview = false;
    std::string resumeCode() const;
    void resume(const std::string &code);
    Client();
    void setTransport(StreamFactory factory) { transport = std::move(factory); }
    std::string room() const { return !address.empty() && address.front() == '@' ? address.substr(1) : ""; }
    ~Client();
    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;
    void join(std::string ipv4, int port, JoinMode mode = JoinMode::Play);
    void setStatsPath(const std::filesystem::path &path) { statsPath = path; }
    static PlayerStats readStats(const std::filesystem::path &path);
    bool send(Order o);
    void setReady(bool value);
    void reconnect();
    void poll(World &world);
};
int serve(const std::string &address, int port, Map map, int maxTicks, bool lobby = false, int spectators = 0,
          bool matchmaking = false);
} // namespace tide
