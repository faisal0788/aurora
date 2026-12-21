#pragma once
#include "sim.hpp"
#include <chrono>
#include <memory>
namespace tide {
struct Connection;
class Client {
    std::unique_ptr<Connection> channel;
    std::string address, ticket, snapshot;
    bool restarting = false;
    int port = 0;
    using Clock = std::chrono::steady_clock;
    Clock::time_point expires{}, retry{}, lastPacket{};
    void receive(World &world);

  public:
    int side = -1, round = 0, connected = 0, humans = 0, votes = 0;
    bool started = false, lobby = false, ready = false, reconnecting = false;
    int seats = 0, votesBySeat = 0;
    Map preview{};
    bool hasPreview = false;
    std::string resumeCode() const;
    void resume(const std::string &code);
    Client();
    ~Client();
    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;
    void join(std::string ipv4, int port);
    bool send(Order o);
    void setReady(bool value);
    void reconnect();
    void poll(World &world);
};
int serve(const std::string &address, int port, Map map, int maxTicks, bool lobby = false);
} // namespace tide
