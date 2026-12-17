#pragma once
#include "sim.hpp"
#include <memory>
namespace tide {
struct Connection;
class Client {
    std::unique_ptr<Connection> channel;

  public:
    int side = -1;
    bool started = false;
    Client();
    ~Client();
    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;
    void join(std::string ipv4, int port);
    bool send(Order o);
    void poll(World &world);
};
int serve(const std::string &address, int port, Map map, int maxTicks);
} // namespace tide
