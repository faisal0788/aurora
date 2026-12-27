// Civilian drivers. Each crosses one street cell at a time along a curve that
// enters and leaves in the right-hand lane, so opposing cars pass each other
// and corners are rounded. Integers only: every peer and replay must agree.
// Headings are 0 east, 1 south, 2 west and 3 north.
namespace streets {
constexpr int Span = 4096, Lane = 56, StopAt = Span * 5 / 8, Commit = Span * 3 / 8;
constexpr int hx[] = {1, 0, -1, 0}, hy[] = {0, 1, 0, -1};
inline int root(int64_t v) {
    if (v <= 0)
        return 0;
    int64_t r = v < 1 << 16 ? 1 << 8 : 1 << 16;
    for (int64_t next = (r + v / r) / 2; next < r; next = (r + v / r) / 2)
        r = next;
    return int(r);
}
inline int beside(int c, int h, int n = 1) {
    return cell(cx(c) + hx[h] * n, cy(c) + hy[h] * n);
}
struct Bend {
    int x[4], y[4];
};
inline Bend bend(const Local &a) {
    Bend b;
    int in = a.in, out = a.out, mx = wx(a.at), my = wy(a.at);
    b.x[0] = a.fromX;
    b.y[0] = a.fromY;
    // Right of a heading is the next heading clockwise.
    b.x[3] = mx + hx[out] * U / 2 + hx[(out + 1) & 3] * Lane;
    b.y[3] = my + hy[out] * U / 2 + hy[(out + 1) & 3] * Lane;
    int dx = b.x[3] - b.x[0], dy = b.y[3] - b.y[0];
    int near = abs(dx * hx[in] + dy * hy[in]), far = abs(dx * hx[out] + dy * hy[out]);
    int lead = near / 3, tail = far / 3;
    if (((in + 2) & 3) == out) {
        // Sweep around inside the cell, however far along it the turn began.
        int room = (mx - b.x[0]) * hx[in] + (my - b.y[0]) * hy[in] + U / 2;
        lead = room * 6 / 5;
        tail = near + lead;
    } else if (in != out) {
        lead = near * 9 / 16;
        tail = far * 9 / 16;
    }
    b.x[1] = b.x[0] + hx[in] * lead;
    b.y[1] = b.y[0] + hy[in] * lead;
    b.x[2] = b.x[3] - hx[out] * tail;
    b.y[2] = b.y[3] - hy[out] * tail;
    return b;
}
inline int point(const int *p, int64_t t) {
    int64_t s = Span - t;
    return int((s * s * s * p[0] + 3 * s * s * t * p[1] + 3 * s * t * t * p[2] + t * t * t * p[3]) /
               (int64_t(Span) * Span * Span));
}
inline int slope(const int *p, int64_t t) {
    int64_t s = Span - t;
    return int(3 * (s * s * (p[1] - p[0]) + 2 * s * t * (p[2] - p[1]) + t * t * (p[3] - p[2])) /
               (int64_t(Span) * Span));
}
inline void settle(Local &a) {
    auto b = bend(a);
    a.x = point(b.x, a.part);
    a.y = point(b.y, a.part);
    int dx = slope(b.x, a.part), dy = slope(b.y, a.part);
    if (dx || dy) {
        a.dx = dx;
        a.dy = dy;
    }
}
inline void enter(Local &a, int c, int in, int out) {
    a.at = c;
    a.in = in;
    a.out = out;
    a.part = 0;
    a.then = -1;
    a.fromX = wx(c) - hx[in] * U / 2 + hx[(in + 1) & 3] * Lane;
    a.fromY = wy(c) - hy[in] * U / 2 + hy[(in + 1) & 3] * Lane;
}
// Count who holds each lane of a cell. Anyone turning needs all of it.
struct Claims {
    std::array<std::array<unsigned char, 5>, Cells> held{};
    unsigned char &lane(int c, int in, int out) { return held[unsigned(c) % Cells][in == out ? in : 4]; }
    bool clear(int c, int in, int out) const {
        auto &h = held[c];
        for (int k = 0; k < 5; ++k)
            if (h[k] && (in != out || k != ((in + 2) & 3)))
                return false;
        return true;
    }
    int cars(int c) const {
        int n = 0;
        for (int k : held[c])
            n += k;
        return n;
    }
};
} // namespace streets

bool World::street(int c) const {
    return valid(c) && map.tile[c] == Road && !walls[c] && !bridges[c];
}
// Keep going unless a real side street or the end of the road says otherwise.
// The neighbouring lane of a wide road is not a side street.
int World::chooseExit(const Local &a, int index, int c, int heading) const {
    using namespace streets;
    auto run = [&](int h) {
        int n = 0;
        while (n < 4 && street(beside(c, h, n + 1)))
            ++n;
        return n;
    };
    const int right = (heading + 1) & 3, left = (heading + 3) & 3;
    const int r = run(right), l = run(left);
    const unsigned roll = (unsigned(c * 31 + index * 131 + a.leg * 17) * 2654435761u) >> 20;
    if (street(beside(c, heading))) {
        if (roll % 8 < 2 && r >= 3)
            return right;
        if (roll % 8 == 2 && l >= 3)
            return left;
        return heading;
    }
    auto worth = [&](int h, int n) {
        int next = beside(c, h);
        return n >= 2 ? n + 1 : n && street(beside(next, heading)) ? 2 : 0;
    };
    const int wr = worth(right, r), wl = worth(left, l);
    if (!wr && !wl)
        return (heading + 2) & 3;
    return wr == wl ? (roll & 1 ? right : left) : wr > wl ? right : left;
}
void World::moveTraffic() {
    using namespace streets;
    Claims claims;
    for (int i = 0; i < mobileLocals; ++i)
        if (auto &a = locals[i]; a.hp && a.vehicle()) {
            ++claims.lane(a.at, a.in, a.out);
            if (a.then >= 0)
                ++claims.lane(beside(a.at, a.out), a.out, a.then);
        }
    for (int i = 0; i < mobileLocals; ++i) {
        auto &a = locals[i];
        if (!a.hp || !a.vehicle())
            continue;
        a.oldX = a.x;
        a.oldY = a.y;
        auto forgo = [&] {
            if (a.then >= 0)
                --claims.lane(beside(a.at, a.out), a.out, a.then);
            a.then = -1;
        };
        if (walls[a.at]) {
            // A new foundation has priority. Restart on the nearest free street.
            int escape = -1;
            disk(a.at, 4, [&](int p) {
                if (street(p) && !busy[p] && !claims.cars(p) && (escape < 0 || dist2(p, a.at) < dist2(escape, a.at)))
                    escape = p;
            });
            if (escape < 0)
                continue;
            forgo();
            --claims.lane(a.at, a.in, a.out);
            int in = 0;
            while (in < 3 && !street(beside(escape, in)))
                ++in;
            enter(a, escape, in, in);
            a.part = Span / 2;
            a.speed = a.rest = 0;
            settle(a);
            a.oldX = a.x;
            a.oldY = a.y;
            ++claims.lane(escape, in, in);
            continue;
        }
        const int next = beside(a.at, a.out);
        if (a.then >= 0 && (!street(next) || (busy[next] && a.part < StopAt)))
            forgo();
        int exit = a.then;
        if (exit < 0) {
            exit = street(next) ? chooseExit(a, i, next, a.out) : a.out;
            if (a.rest > 20 && street(beside(next, a.out)))
                exit = a.out; // Give up the turn to clear a jam.
        }
        const bool straight = exit == a.out;
        const bool open = a.then >= 0 || (street(next) && !busy[next] && claims.clear(next, a.out, exit));
        if (open && a.then < 0 && a.part >= Commit) {
            a.then = exit;
            ++claims.lane(next, a.out, exit);
        }
        const int cruise = 16 + i % 5;
        int target = cruise;
        if (a.in != a.out)
            target = a.out == ((a.in + 2) & 3) ? 7 : a.out == ((a.in + 1) & 3) ? 9 : 12;
        if (!open)
            target = std::min(target, std::max(0, StopAt - a.part) * U / Span / 4);
        else if (!straight && a.part > Span / 4)
            target = std::min(target, 12);
        a.speed += std::clamp(target - a.speed, -3, 1);
        if (!open && a.part >= StopAt)
            a.speed = 0;
        if (a.speed) {
            a.rest = 0;
        } else if (++a.rest > 50 + i * 7 % 30 && a.in == a.out && claims.cars(a.at) == 1 && a.part <= StopAt + Span / 16) {
            // Nobody waits forever behind a parked column. Turn around.
            int back = (a.in + 2) & 3;
            if (street(beside(a.at, back))) {
                --claims.lane(a.at, a.in, a.out);
                a.fromX = a.x;
                a.fromY = a.y;
                a.out = back;
                a.part = a.rest = 0;
                ++claims.lane(a.at, a.in, a.out);
            }
            continue;
        }
        if (!a.speed)
            continue;
        auto b = bend(a);
        // The curve does not run at an even rate. Short steps keep the speed true.
        for (int n = 0; n < 4 && a.part < Span; ++n) {
            int64_t sx = slope(b.x, a.part), sy = slope(b.y, a.part);
            a.part += std::max(1, a.speed * Span / 4 / std::max(48, root(sx * sx + sy * sy)));
        }
        if (a.part >= Span) {
            if (open) {
                int over = a.part - Span;
                forgo();
                --claims.lane(a.at, a.in, a.out);
                enter(a, next, a.out, exit);
                a.part = std::min(over, Span / 4);
                ++a.leg;
                ++claims.lane(next, a.in, a.out);
            } else {
                a.part = Span - 1;
                a.speed = 0;
            }
        }
        settle(a);
    }
}
