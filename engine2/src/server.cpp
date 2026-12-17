#include "net.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace tide;
int main(int argc, char **argv) {
    try {
        int port = 48900, ticks = 0;
        Map map = Map::coast();
        std::string addr = "127.0.0.1";
        for (int i = 1; i < argc; i++) {
            std::string v = argv[i];
            if (v == "--help") {
                std::cout << "tideline-server [--bind IPv4] [--port 48900] [--map file.tide | --bay] "
                             "[--ticks count] "
                             "[--expedition] [--crews 0,1]\n";
                return 0;
            }
            if (v == "--bay") {
                map = Map::breakwater();
                continue;
            }
            if (v == "--expedition") {
                map.landing = 1;
                continue;
            }
            if (i + 1 == argc)
                throw std::runtime_error("Missing argument");
            std::string value = argv[++i];
            if (v == "--crews") {
                if (value.size() != 3 || value[1] != ',' || value[0] < '0' || value[0] > '2' ||
                    value[2] < '0' || value[2] > '2' || value[0] == value[2])
                    throw std::runtime_error("Use two distinct crew indices in the range 0 to 2");
                map.crews[0] = value[0] - '0';
                map.crews[1] = value[2] - '0';
            } else if (v == "--port")
                port = std::stoi(value);
            else if (v == "--bind")
                addr = value;
            else if (v == "--ticks")
                ticks = std::stoi(value);
            else if (v == "--map") {
                std::ifstream f(value);
                std::ostringstream t;
                t << f.rdbuf();
                if (!map.decode(t.str()))
                    throw std::runtime_error("Invalid map");
            } else
                throw std::runtime_error("Unknown option");
        }
        return serve(addr, port, map, ticks);
    } catch (std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
