// The simulation runs at 20 Hz. Keep guidance integer-only so a replay and
// both network peers follow the same path, including during close passes.
static int flightLength(int x, int y) {
    unsigned n = x * x + y * y, r = 0;
    for (unsigned bit = 1u << 30; bit; bit >>= 2) {
        if (n >= r + bit) {
            n -= r + bit;
            r = (r >> 1) + bit;
        } else
            r >>= 1;
    }
    return std::max(1u, r);
}

int World::parking(const Entity &plane, const Entity &pad) const {
    int spot = -1, best = 99999;
    disk(pad.pos(), 4, [&](int c) {
        int d = dist2(c, pad.pos());
        if (!pass(Tank, c) || d >= best)
            return;
        for (auto &[id, other] : units)
            if (id != plane.id && !other.carrier &&
                (other.pos() == c || (other.kind == Jet && other.moveTo == c)))
                return;
        best = d;
        spot = c;
    });
    return spot;
}

void World::fly(Entity &e) {
    if (e.shooting)
        e.shooting = std::max(0, e.shooting - (players[e.side].rush ? 2 : 1));
    if (!e.air && (e.disabled || e.mode == Stop))
        return;
    int c = e.pos();
    if (!e.air && busy[c] == e.id)
        busy[c] = 0;

    if (e.extend)
        --e.extend;
    auto *target = focusTarget(e.focus);
    if (target && (!canHit(e, *target) || !visible(e.side, *target) || !targetInSector(e, *target)))
        target = nullptr;
    if (!target) {
        e.focus = 0;
        if (e.mode == Attack) {
            e.mode = Stop;
            e.orbit = -1;
            e.extend = 0;
        }
    }

    // An explicit stop or the end of an attack recalls the aircraft. If
    // there is no usable strip, hold a circuit until a new order arrives.
    if (e.mode == ReturnToBase) {
        auto *pad = find(e.strip);
        if (!pad || !pad->ready() || pad->side != e.side) {
            e.mode = Stop;
            e.moveTo = -1;
            e.orbit = -1;
            e.strip = 0;
        } else if (!pass(Tank, e.moveTo) || busy[e.moveTo] ||
                   (airspace[e.moveTo] && airspace[e.moveTo] != e.id)) {
            e.moveTo = parking(e, *pad);
            if (e.moveTo < 0) {
                e.mode = Stop;
                e.orbit = pad->pos();
                e.strip = 0;
            }
        }
    }
    if (e.mode == Stop && e.orbit < 0) {
        auto *pad = find(closest(e.side, Pad, c));
        if (pad && (e.moveTo = parking(e, *pad)) >= 0) {
            e.strip = pad->id;
            e.mode = ReturnToBase;
        } else
            e.orbit = c;
    }
    if (!target && !e.disabled && e.stats().damage && (e.mode == Sweep || e.mode == Stop) &&
        (e.id + tick) % 5 == 0) {
        e.focus = query(e);
        target = find(e.focus);
    }

    int speed = e.stats().speed;
    if (e.veteranTicks)
        speed += speed / 5;
    if (e.slow)
        speed /= 2;
    int dx = e.dx, dy = e.dy;
    bool approach = false;
    if (target) {
        dx = target->x - e.x;
        dy = target->y - e.y;
        int distance = flightLength(dx, dy);
        int forward = e.dx * dx + e.dy * dy;
        if (!e.disabled && e.air == Hz && !e.extend && forward > distance * 221 &&
            sq(dx) + sq(dy) <= sq(e.reach() * U))
            strike(e, *target);
        // Fly through the pass. Forcing a turn right over the target
        // traps the nose behind it in a perpetual, unfireable circle.
        if (!e.extend && distance < std::max(2 * U, speed * 10) && forward < distance * 160)
            e.extend = 14;
        if (e.mode != Attack && distance > (e.reach() + (e.duty == Intercept ? 6 : 3)) * U)
            e.focus = 0;
    } else if (valid(e.moveTo)) {
        dx = wx(e.moveTo) - e.x;
        dy = wy(e.moveTo) - e.y;
        int distance = flightLength(dx, dy);
        bool boundary =
            cx(e.moveTo) < 3 || cy(e.moveTo) < 3 || cx(e.moveTo) >= Width - 3 || cy(e.moveTo) >= Height - 3;
        int edgeArrival = std::max(3 * U, speed * 11);
        if (e.mode == ReturnToBase && !e.disabled) {
            if (distance <= speed && e.air <= 3 && !busy[e.moveTo] &&
                (!airspace[e.moveTo] || airspace[e.moveTo] == e.id)) {
                airspace[c] = 0;
                e.x = wx(e.moveTo);
                e.y = wy(e.moveTo);
                airspace[e.moveTo] = busy[e.moveTo] = e.id;
                e.mode = Stop;
                e.moveTo = e.orbit = -1;
                e.strip = e.extend = e.air = 0;
                return;
            }
            int forward = e.dx * dx + e.dy * dy;
            approach = distance <= 4 * U && forward > distance * 213 && !e.extend;
            if (approach) {
                speed = std::min(speed, 20 + distance / 20);
                int slope = std::clamp(distance * Hz / (4 * U), 1, Hz);
                e.air = std::clamp(slope, std::max(1, e.air - 2), e.air + 1);
            } else if (!e.extend && distance < 2 * U && forward <= distance * 180)
                e.extend = 16;
        } else if (!e.disabled && distance < (boundary ? edgeArrival : U)) {
            e.orbit = e.moveTo;
            e.moveTo = -1;
            e.mode = Stop;
        } else if (!e.extend && distance < 3 * U && dx * e.dx + dy * e.dy < distance * 100) {
            e.extend = 16;
        }
    } else {
        // A tangent plus radial correction converges on a holding pattern.
        if (!valid(e.orbit))
            e.orbit = c;
        int r = (3 * U) + (e.id % 4) * 44;
        int ox = std::clamp(wx(e.orbit), r + U, Width * U - r - U) - e.x;
        int oy = std::clamp(wy(e.orbit), r + U, Height * U - r - U) - e.y;
        int error = std::clamp(flightLength(ox, oy) - r, -2 * U, 2 * U);
        dx = ox * error / U + oy;
        dy = oy * error / U - ox;
    }

    if (!approach && e.air < Hz) {
        ++e.air;
        speed = speed * (Hz + 2 * e.air) / (3 * Hz);
    }
    if (e.extend || e.disabled) {
        dx = e.dx;
        dy = e.dy;
    }
    // Reserve enough space to turn before crossing a map boundary.
    int edge = approach ? 0 : speed * 9 + U / 2;
    if ((e.x < edge && dx <= 0) || (Width * U - e.x < edge && dx >= 0))
        dx = e.x < edge ? 3 * U : -3 * U;
    if ((e.y < edge && dy <= 0) || (Height * U - e.y < edge && dy >= 0))
        dy = e.y < edge ? 3 * U : -3 * U;
    if (!dx && !dy) {
        dx = e.dx;
        dy = e.dy;
    }
    int len = flightLength(dx, dy);
    dx = dx * U / len;
    dy = dy * U / len;
    // Bound yaw rate. A rudder correction is only overridden for immediate
    // collision avoidance. Score a short look-ahead to separate formations.
    int limit = approach ? 76 : 36;
    int cross = e.dx * dy - e.dy * dx;
    if (e.dx * dx + e.dy * dy < 0 || abs(cross) > limit * U) {
        int k = cross < 0 ? -limit : limit;
        dx = e.dx - e.dy * k / U;
        dy = e.dy + e.dx * k / U;
    }
    len = flightLength(dx, dy);
    dx = dx * U / len;
    dy = dy * U / len;
    int best = 100000;
    int vx = 0, vy = 0;
    for (int k : {0, 26, -26, 65, -65, 135, -135, 256, -256, 512, -512, 1024, -1024}) {
        if (best <= abs(k))
            break;
        int x = dx - dy * k / U, y = dy + dx * k / U;
        int d = flightLength(x, y);
        x = x * speed / d;
        y = y * speed / d;
        int cost = abs(k);
        for (int i = 1; i <= 3; ++i) {
            int px = e.x + x * i, py = e.y + y * i;
            int nextCell = cell(px / U, py / U);
            if (px < 0 || py < 0 || !valid(nextCell) || (airspace[nextCell] && airspace[nextCell] != e.id)) {
                cost += i == 1 ? 100000 : i == 2 ? 180 : 64;
                break;
            }
        }
        if (cost < best) {
            vx = x;
            vy = y;
            best = cost;
        }
    }
    // In dense traffic turn back into the cell we came from.
    if (best == 100000) {
        vx = e.x >= wx(c) ? -speed : speed;
        vy = 0;
    }
    airspace[c] = 0;
    e.x += vx;
    e.y += vy;
    airspace[e.pos()] = e.id;
    len = flightLength(vx, vy);
    e.dx = vx * U / len;
    e.dy = vy * U / len;
}
