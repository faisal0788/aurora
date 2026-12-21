// Private lobbies use the same authoritative frames as one-shot matches.
// Rejoin tickets are private per-seat bearer credentials for trusted LANs.
// They never enter logs, saved games, simulation state or other peers' frames.
namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
struct Seat {
    std::unique_ptr<Connection> link;
    std::string ticket;
    bool voted = false;
    Clock::time_point lastSeen{};
};
struct HistoryFrame {
    int tick;
    uint64_t hash;
    std::string frame;
};
std::string issueTicket() {
    std::random_device entropy;
    std::ostringstream out;
    for (int i = 0; i < 4; ++i)
        out << std::hex << std::setw(8) << std::setfill('0') << uint32_t(entropy());
    return out.str();
}

int hostLobby(Connection &listener, const Map &map, int humans, int maxTicks) {
    std::array<Seat, MaxPlayers> seats;
    std::deque<HistoryFrame> history;
    World world(map, 0);
    int round = 0, connected = 0;
    bool playing = false, changed = false;
    auto next = Clock::now(), ping = next, expires = Clock::time_point::max();
    auto data = map.encode();
    std::replace(data.begin(), data.end(), '\n', ';');
    auto drop = [&](Seat &seat) {
        seat.link.reset();
        seat.voted = false;
        changed = true;
        --connected;
        if (playing)
            expires = std::min(expires, Clock::now() + 60s);
    };
    auto write = [&](Seat &seat, const std::string &message) {
        if (!seat.link)
            return;
        try {
            seat.link->write(message);
        } catch (const Disconnected &) {
            drop(seat);
        }
    };
    // A partial greeting must never block simulation ticks or other joins.
    std::unique_ptr<Connection> guest;
    auto greetBy = next;
    while (true) {
        auto now = Clock::now();
        if (now >= expires) {
            for (auto &seat : seats)
                write(seat, "E\n");
            std::cout << "Rejoin window expired at tick " << world.tick << std::endl;
            return 0;
        }
        if (!guest && socketReady(listener.fd, false, 0)) {
            guest = std::make_unique<Connection>();
            guest->fd = accept(listener.fd, nullptr, nullptr);
            if (guest->fd == bad)
                throw std::runtime_error("Accept failed");
            guest->configure();
            greetBy = now + 2s;
        }
        if (guest) {
            try {
                std::string line;
                if (now >= greetBy)
                    guest.reset();
                else if (guest->line(line)) {
                    int slot = -1;
                    if (!round && line == "TIDELINE-8") {
                        for (int i = 0; i < map.count; ++i)
                            if (!map.bots[i] && !seats[i].link) {
                                slot = i;
                                break;
                            }
                        if (slot >= 0) {
                            seats[slot].ticket = issueTicket();
                            guest->write("P " + std::to_string(slot) + " " + seats[slot].ticket + "\n");
                            guest->write("B " + data + "\n");
                        }
                    } else if (playing && connected < humans && line.size() == 40 &&
                               line.compare(0, 8, "RESUME8 ") == 0) {
                        for (int i = 0; i < map.count; i++)
                            if (!seats[i].link && seats[i].ticket == line.substr(8))
                                slot = i;
                        if (slot >= 0) {
                            // Cold return uses the authoritative journal. A live client only needs missed
                            // frames.
                            auto saved = world.save();
                            if (saved.size() > 8000000 || world.tick > 360000 ||
                                world.journal.size() > 120000)
                                throw std::runtime_error("Round outside snapshot limits");
                            std::replace(saved.begin(), saved.end(), '\n', ';');
                            for (size_t pos = 0; pos < saved.size(); pos += 8192)
                                guest->write("D " + saved.substr(pos, 8192) + "\n");
                            guest->write("S " + std::to_string(slot) + " " + std::to_string(round) + "\n");
                        }
                    } else if (playing && connected < humans && line.size() < 100) {
                        std::istringstream in(line);
                        std::string protocol, ticket, extra;
                        int game, tick;
                        uint64_t hash;
                        if (in >> protocol >> ticket >> game >> tick >> hash && !(in >> extra) &&
                            protocol == "TIDELINE-8" && game == round && tick >= history.front().tick &&
                            tick <= world.tick && history[tick - history.front().tick].hash == hash) {
                            for (int i = 0; i < map.count; ++i)
                                if (!seats[i].link && seats[i].ticket == ticket)
                                    slot = i;
                            if (slot >= 0) {
                                for (auto &f : history)
                                    if (f.tick > tick)
                                        guest->write(f.frame);
                                guest->write("R " + std::to_string(world.tick) + " " +
                                             std::to_string(history.back().hash) + "\n");
                            }
                        }
                    }
                    if (slot >= 0) {
                        auto &seat = seats[slot];
                        seat.link = std::move(guest);
                        seat.lastSeen = now;
                        changed = true;
                        if (++connected == humans)
                            expires = Clock::time_point::max();
                    }
                    guest.reset();
                }
            } catch (const std::runtime_error &) {
                guest.reset();
            }
        }
        if (now >= ping) {
            for (auto &seat : seats)
                write(seat, "H\n");
            ping = now + 2s;
        }
        // Stage input before advancing the world. A disconnect cannot leave
        // accepted commands outside the last frame available for rejoin.
        std::vector<std::pair<int, Order>> input;
        for (int i = 0; i < map.count; ++i) {
            auto &seat = seats[i];
            if (!seat.link)
                continue;
            try {
                if (now - seat.lastSeen >= 8s)
                    throw Disconnected("No heartbeat");
                std::string line;
                for (int n = 0; n < std::min(512, 1024 / humans) && seat.link->line(line); ++n) {
                    seat.lastSeen = now;
                    if (line == "H")
                        continue;
                    if (line == "V 1" || line == "V 0") {
                        if (!playing) {
                            seat.voted = line == "V 1";
                            changed = true;
                        }
                        continue;
                    }
                    if (line.size() > 80)
                        throw std::runtime_error("Order too long");
                    std::istringstream in(line);
                    auto o = unpack(in);
                    if (playing && connected == humans)
                        input.emplace_back(i, o);
                }
            } catch (const std::runtime_error &) {
                drop(seat);
            }
        }
        if (round && !playing && connected < humans)
            return 0;
        if (changed) {
            changed = false;
            int votes = 0;
            for (auto &seat : seats)
                votes += seat.voted;
            if (votes == humans && !playing) {
                ++round;
                playing = true;
                votes = 0;
                world = World(map, 0);
                history.clear();
                history.push_back({0, world.hash(), {}});
                for (auto &seat : seats) {
                    seat.voted = false;
                    write(seat, "M " + data + "\n");
                }
            }
            auto status =
                "L " + std::to_string(connected) + " " + std::to_string(humans) + " " + std::to_string(votes);
            int occupancy = 0, voted = 0;
            for (int i = 0; i < map.count; i++) {
                if (seats[i].link)
                    occupancy |= 1 << i;
                if (seats[i].voted)
                    voted |= 1 << i;
            }
            for (auto &seat : seats)
                write(seat, status + (seat.voted ? " 1 " : " 0 ") + std::to_string(occupancy) + " " +
                                std::to_string(voted) + "\n");
        }
        if (playing && connected == humans) {
            int count = 0;
            std::string orders;
            for (auto &[side, order] : input)
                if (world.command(side, order)) {
                    ++count;
                    orders += " " + std::to_string(side) + " " + pack(order);
                }
            world.step();
            auto hash = world.hash();
            auto frame = "F " + std::to_string(world.tick) + " " + std::to_string(hash) + " " +
                         std::to_string(count) + orders + "\n";
            history.push_back({world.tick, hash, frame});
            if (history.size() > 60 * Hz + 1)
                history.pop_front();
            for (auto &seat : seats)
                write(seat, frame);
            if (world.winner >= 0 || (maxTicks && world.tick >= maxTicks)) {
                playing = false;
                changed = true;
                std::cout << "FINAL " << world.tick << " " << hash << " " << world.journal.size()
                          << std::endl;
            }
        }
        next = std::max(next + 1000ms / Hz, Clock::now());
        std::this_thread::sleep_until(next);
    }
}
} // namespace
