// One authoritative arena. A private host keeps its seats for rematches.
// A matchmaking host accepts the next FIFO group while a game is running.
// Tickets never enter broadcasts, saved games or the observer feed.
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

// Observers may arrive mid-match. Keep a bounded nonblocking outbox per
// observer so a stalled viewer can never pause the simulation or occupy a seat.
struct Observer {
    std::unique_ptr<Connection> link;
    Clock::time_point lastSeen;
    std::string pending;
    size_t head = 0;
    bool pump(Clock::time_point now) {
        if (now - lastSeen >= 12s || pending.size() - head > 8200000)
            return false;
        try {
            std::string line;
            for (int i = 0; i < 4 && link->line(line); ++i) {
                if (line != "H")
                    return false;
                lastSeen = now;
            }
        } catch (const std::runtime_error &) {
            return false;
        }
        if (head == pending.size())
            return true;
        auto fd = link->fd;
        auto length = int(std::min<size_t>(pending.size() - head, 131072));
#ifdef _WIN32
        blocking(fd, false);
        int sent = ::send(fd, pending.data() + head, length, 0);
        bool busy = sent < 0 && WSAGetLastError() == WSAEWOULDBLOCK;
        blocking(fd, true);
#else
        int sent = ::send(fd, pending.data() + head, length, MSG_NOSIGNAL | MSG_DONTWAIT);
        bool busy = sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR);
#endif
        if (sent <= 0)
            return busy;
        head += size_t(sent);
        if (head == pending.size() || head >= 524288) {
            pending.erase(0, head);
            head = 0;
        }
        return true;
    }
};
std::string checkpoint(const World &world, int side, int round, bool matchmaking) {
    if (world.tick > 360000 || world.journal.size() > 120000)
        throw std::runtime_error("Round outside snapshot limits");
    auto saved = world.save();
    if (saved.size() > 8000000)
        throw std::runtime_error("Round outside snapshot limits");
    std::replace(saved.begin(), saved.end(), '\n', ';');
    std::string out;
    for (size_t pos = 0; pos < saved.size(); pos += 8192)
        out += "D " + saved.substr(pos, 8192) + "\n";
    return out + "S " + std::to_string(side) + " " + std::to_string(round) + " " +
           std::to_string(matchmaking) + " " + std::to_string(world.hash()) + "\n";
}

int hostLobby(Connection &listener, const Map &map, int humans, int maxTicks, int watchLimit,
              bool matchmaking) {
    std::array<Seat, MaxPlayers> seats;
    std::deque<Seat> waiting;
    std::vector<Observer> viewers;
    std::deque<HistoryFrame> history;
    World world(map, 0);
    int round = 0, connected = 0;
    bool playing = false, changed = false, queueChanged = false;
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
    auto broadcast = [&](const std::string &message) {
        for (auto &seat : seats)
            write(seat, message);
        for (auto &watch : viewers)
            watch.pending += message;
    };
    auto resetArena = [&] {
        for (auto &seat : seats)
            seat = Seat{};
        round = connected = 0;
        playing = false;
        changed = queueChanged = true;
        expires = Clock::time_point::max();
        history.clear();
    };
    auto welcome = [&](Seat &seat, int slot) {
        seat.ticket = issueTicket();
        seat.link->write("P " + std::to_string(slot) + " " + seat.ticket + "\nB " + data + "\n");
    };
    // Discard partial or incompatible greetings independently. Other peers
    // must still be able to join, cancel, spectate or reclaim a seat.
    std::vector<Seat> arrivals;
    while (true) {
        auto now = Clock::now();
        if (now >= expires) {
            broadcast("E\n");
            std::cout << "Rejoin window expired at tick " << world.tick << std::endl;
            if (!matchmaking)
                return 0;
            for (auto &v : viewers)
                v.pump(now);
            viewers.clear();
            resetArena();
        }
        for (int k = 0; k < 8 && arrivals.size() < 16 && socketReady(listener.fd, false, 0); k++) {
            auto guest = std::make_unique<Connection>();
            guest->fd = accept(listener.fd, nullptr, nullptr);
            if (guest->fd == bad)
                break;
            guest->configure();
            arrivals.push_back({std::move(guest), {}, false, now});
        }
        for (auto it = arrivals.begin(); it != arrivals.end();) {
            auto &guest = it->link;
            try {
                std::string line;
                if (now - it->lastSeen >= 3s)
                    throw Disconnected("Greeting expired");
                if (!guest->line(line)) {
                    ++it;
                    continue;
                }
                std::istringstream in(line);
                std::string protocol, mode, extra;
                in >> protocol >> mode;
                int slot = -1;
                bool current = accepts(map, protocol), resume = accepts(map, protocol, true);
                if (current && mode == "WATCH" && !(in >> extra)) {
                    if (!watchLimit)
                        guest->write("X Spectators disabled on this host.\n");
                    else if (int(viewers.size()) >= watchLimit)
                        guest->write("X All observer places are taken.\n");
                    else {
                        auto out = "W " + std::to_string(playing) + " " + std::to_string(matchmaking) +
                                   "\nB " + data + "\n";
                        if (playing)
                            out += checkpoint(world, 0, round, matchmaking);
                        viewers.push_back({std::move(guest), now, std::move(out)});
                        changed = true;
                    }
                } else if (current && mode == "QUICK" && !(in >> extra)) {
                    if (!matchmaking)
                        guest->write("X This host uses Join server. Quick Match requires --matchmaking.\n");
                    else if (waiting.size() >= 64)
                        guest->write("X The match queue is full.\n");
                    else {
                        waiting.push_back({std::move(guest), {}, false, now});
                        queueChanged = true;
                    }
                } else if (current && line == protocol) {
                    if (matchmaking)
                        guest->write("X Choose Quick Match on this host.\n");
                    else {
                        for (int i = 0; i < map.count && !round; ++i)
                            if (!map.bots[i] && !seats[i].link) {
                                slot = i;
                                break;
                            }
                        if (slot < 0)
                            guest->write("X No open seats. Try Watch if the host allows spectators.\n");
                        else
                            welcome(*it, slot);
                    }
                } else if (playing && connected < humans && line.size() < 128 && (current || resume) &&
                           mode.size() == 32) {
                    for (int i = 0; i < map.count; ++i)
                        if (!seats[i].link && seats[i].ticket == mode)
                            slot = i;
                    if (slot < 0)
                        throw Disconnected("No seat");
                    if (resume && !(in >> extra)) {
                        guest->write(checkpoint(world, slot, round, matchmaking));
                    } else {
                        int game, tick;
                        uint64_t hash;
                        if (!current || !(in >> game >> tick >> hash) || in >> extra ||
                            game != round || history.empty() || tick < history.front().tick ||
                            tick > world.tick || history[tick - history.front().tick].hash != hash)
                            throw Disconnected("No matching frame");
                        for (auto &f : history)
                            if (f.tick > tick)
                                guest->write(f.frame);
                        guest->write("R " + std::to_string(world.tick) + " " +
                                     std::to_string(history.back().hash) + "\n");
                    }
                } else
                    guest->write("X Incompatible protocol or expired seat. Use the same build.\n");
                if (slot >= 0) {
                    auto &seat = seats[slot];
                    if (!it->ticket.empty())
                        seat.ticket = it->ticket;
                    seat.link = std::move(guest);
                    seat.lastSeen = now;
                    changed = true;
                    if (++connected == humans)
                        expires = Clock::time_point::max();
                }
            } catch (const std::runtime_error &) {
            }
            it = arrivals.erase(it);
        }
        bool heartbeat = now >= ping;
        if (heartbeat) {
            broadcast("H\n");
            ping = now + 2s;
        }
        for (auto it = waiting.begin(); it != waiting.end();) {
            try {
                if (now - it->lastSeen >= 8s)
                    throw Disconnected("Queue timeout");
                std::string line;
                for (int n = 0; n < 4 && it->link->line(line); n++) {
                    if (line != "H")
                        throw Disconnected("Unexpected queue input");
                    it->lastSeen = now;
                }
                if (heartbeat)
                    it->link->write("H\n");
                ++it;
            } catch (const std::runtime_error &) {
                it = waiting.erase(it);
                queueChanged = true;
            }
        }
        if (matchmaking && !playing && int(waiting.size()) >= humans) {
            for (int i = 0; i < map.count; ++i) {
                if (map.bots[i])
                    continue;
                auto &seat = seats[i];
                seat = std::move(waiting.front());
                waiting.pop_front();
                try {
                    welcome(seat, i);
                    seat.voted = true;
                    ++connected;
                } catch (const Disconnected &) {
                    seat = Seat{};
                }
            }
            if (connected != humans) {
                broadcast("X Match cancelled before launch. Queue again.\n");
                resetArena();
            }
            changed = queueChanged = true;
        }
        if (queueChanged) {
            queueChanged = false;
            int rank = 0;
            for (auto it = waiting.begin(); it != waiting.end();) {
                try {
                    it->link->write("Q " + std::to_string(++rank) + " " + std::to_string(waiting.size()) +
                                    " " + std::to_string(humans) + " " +
                                    std::to_string(playing || connected == humans) + "\n");
                    if (it->ticket.empty()) {
                        it->link->write("B " + data + "\n");
                        it->ticket = "preview";
                    }
                    ++it;
                } catch (const Disconnected &) {
                    it = waiting.erase(it);
                    queueChanged = true;
                    --rank;
                }
            }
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
                        if (!playing && !matchmaking) {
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
        if (matchmaking && !playing && connected && connected < humans) {
            for (auto &seat : seats)
                write(seat, "X Match cancelled before launch. Queue again.\n");
            resetArena();
        }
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
                for (auto &seat : seats)
                    seat.voted = false;
                broadcast("M " + data + "\n");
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
            auto counts = std::to_string(occupancy) + " " + std::to_string(voted) + " " +
                          std::to_string(viewers.size()) + "\n";
            for (auto &seat : seats)
                write(seat, status + (seat.voted ? " 1 " : " 0 ") + counts);
            for (auto &watch : viewers)
                watch.pending += status + " 0 " + counts;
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
            broadcast(frame);
            if (world.winner >= 0 || (maxTicks && world.tick >= maxTicks)) {
                playing = false;
                changed = true;
                std::cout << "FINAL " << world.tick << " " << hash << " " << world.journal.size()
                          << std::endl;
                if (matchmaking)
                    resetArena();
            }
        }
        // Flush the newly accepted frame in this tick, after all welcome,
        // status and order packets have been queued.
        for (auto it = viewers.begin(); it != viewers.end();)
            if (!it->pump(now)) {
                it = viewers.erase(it);
                changed = true;
            } else
                ++it;
        next = std::max(next + 1000ms / Hz, Clock::now());
        std::this_thread::sleep_until(next);
    }
}
} // namespace
