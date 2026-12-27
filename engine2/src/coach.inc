// The instructor. One short card at a time, driven by what the commander has
// already done. It reads the client and the world and never issues an order.
struct Lesson {
    const char *title = nullptr;
    string body;
    int action = 0, param = 0; // Button to outline, if any.
};
struct {
    float age = 0, x = 0, y = 0, zoom = 0;
    bool looked = false, seen = false, dismissed = false;
    int tip = 0, step = -1;
    float stepAge = 0;
} coach;
void resetCoach() {
    coach = {};
    known.clear();
}
int selectedOf(int kind) const {
    int n = 0;
    for (int id : scene.selected)
        if (auto e = g.find(id))
            n += e->kind == kind;
    return n;
}
void observeCoach(float dt) {
    if (!mission.active() || page != Game)
        return;
    auto &cam = scene.cam;
    if (!coach.age) {
        coach.x = cam.x;
        coach.y = cam.y;
        coach.zoom = cam.zoom;
    }
    coach.age += dt;
    coach.stepAge += dt;
    if (coach.step != mission.stage) {
        coach.step = mission.stage;
        coach.stepAge = 0;
    }
    coach.looked |= hypotf(cam.x - coach.x, cam.y - coach.y) > 2.5f || fabsf(cam.zoom - coach.zoom) > .12f ||
                    coach.age > 16;
}
Lesson lesson() const {
    const string advance = SDL_GetKeyName(keymap[4]), deploy = SDL_GetKeyName(keymap[0]);
    const int rifles = selectedOf(Scout), tanks = selectedOf(Tank), crew = selectedOf(Tech);
    auto &p = g.players[me()];
    if (!mission.active() || mission.result >= 0 || !guidance || coach.dismissed)
        return {};
    switch (mission.chapter) {
    case Campaign::LowWater:
        if (!mission.stage && !coach.looked && scene.selected.empty())
            return {"Look around", "Push the mouse to a screen edge, or use the arrow keys. Roll the wheel to zoom."};
        if (mission.stage < 2 && rifles < 3)
            return {"Select your squad", "Hold the left button and drag a box around your riflemen."};
        if (!mission.stage)
            return {"Move out", "Right-click near the gold marker by the pier."};
        if (mission.stage == 1)
            return {"Fight your way forward",
                    "Press " + advance + ", then click the road ahead. The squad stops to fight whoever it meets.",
                    OrderMode, Sweep};
        if (mission.stage == 2 && !tanks)
            return {"Bring up the tank",
                    "The Bastion is on the beach. Click it, or drag a box around everyone at once."};
        if (mission.stage == 2)
            return {"Lead with armor",
                    "Press " + advance + " and click the marker. Rifles barely scratch a tank.", OrderMode, Sweep};
        if (!g.closest(0, Tech, g.map.home[0]))
            return {"Plan B", "The engineer is down. Select your squad and right-click the relay to destroy it."};
        if (crew != 1 || scene.selected.size() != 1)
            return {"Find your engineer", "Click the engineer, who is still near the beach. Select only them."};
        return {"Capture the relay", "Right-click the relay. The engineer walks in and takes it over."};
    case Campaign::Foothold:
        if (!mission.stage) {
            if (!selectedOf(Rig))
                return {"Your headquarters", "Click the big command truck."};
            return {"Deploy it", mission.hint(g) + ". Press " + deploy + ".", OrderMode, Deploy};
        }
        if (mission.stage <= 5) {
            static constexpr const char *titles[] = {"", "Power first", "Earn credits", "Follow the money",
                                                     "Room for soldiers", "Raise a squad"};
            static constexpr int cards[] = {0, Reactor, Depot, 0, Camp, Scout};
            const int want = cards[mission.stage];
            Lesson card{titles[mission.stage], mission.hint(g) + "."};
            if (!want)
                return card;
            const int section = mission.stage == 5;
            if (p.plan >= 0 && !p.finished() && !section)
                return card;
            if (tab != section)
                return {card.title, card.body, SelectTab, section};
            if (category[tab])
                return {card.title, card.body, SelectCategory, 0};
            for (int key : currentCards())
                if (lookup(p.faction, key).role == want) {
                    card.action = Buy;
                    card.param = key;
                    break;
                }
            return card;
        }
        if (mission.stage == 6)
            return {"Stand your ground",
                    "Box-select the squad and move it onto the road east of the base. It fires by itself."};
        if (coach.stepAge < 45)
            return {"Save a group", "Select your army and press Ctrl + 1. From now on, 1 selects it again."};
        return {"Finish the job", mission.hint(g) + "."};
    default: break;
    }
    // Later missions teach one new idea each, then get out of the way.
    if (coach.age > 26)
        return {};
    switch (mission.chapter) {
    case Campaign::HarborWatch:
        return {"New: ships and capture", "Train Corsairs at the shipyard. An engineer can take the headland gun and turn it around."};
    case Campaign::CinderPass:
        return {"New: artillery", "Long fuses outrange every gun here but break easily. Keep Anvils in front of them."};
    case Campaign::DeadAir:
        return {"New: stealth", "Nightfangs hide while standing still. Your troops hold fire on the lab unless you order an attack."};
    case Campaign::CommonFrequency:
        return {"New: two fronts", "Make two groups with Ctrl + 1 and Ctrl + 2. Send armor by road and aircraft over the water."};
    default:
        return {"The last night", "Generators power the enemy guns. Each one you cut makes the next easier."};
    }
}
float sideTop = 76; // Bottom edge of the panels stacked down the left side.
void coachPanel() {
    auto card = lesson();
    if (!card.title || standings || ordersOpen || mapOpen)
        return;
    const float width = 372;
    auto rows = ui.wrap(card.body, 15, false, width - 42);
    float height = 48 + rows.size() * 21, t = sideTop + 10;
    float pulse = scene.reduceMotion ? 1.f : .72f + .28f * sinf(clock * 3.4f);
    bevel(18, t, width, height, 7, Color(0x15395c, .97f), Color(0x071628, .97f));
    ui.rect(18, t, 4, height, Color(Gold, pulse));
    text(card.title, 36, t + 10, 17, Gold, true);
    for (size_t n = 0; n < rows.size(); ++n)
        text(rows[n], 36, t + 37 + n * 21, 15, Light);
    btn(18 + width - 34, t + 6, 26, 24, "×", CoachClose);
    sideTop = t + height;
    if (!card.action)
        return;
    for (auto &b : buttons)
        if (b.action == card.action && b.param == card.param) {
            float grow = scene.reduceMotion ? 2 : 2 + 2 * sinf(clock * 3.4f);
            ui.outline(b.x - grow, b.y - grow, b.w + 2 * grow, b.h + 2 * grow, Color(Gold, pulse), 3);
            break;
        }
}
void objectivesPanel() {
    auto &b = Campaign::brief(mission.chapter);
    auto goals = mission.goals(g);
    float top = 76, height = 40 + goals.size() * 25;
    ui.rect(18, top, 372, height, Color(Shade, .90f));
    ui.rect(18, top, 4, height, Teal);
    text(b.title, 34, top + 9, 16, Light, true);
    if (int left = mission.clock(g); left >= 0) {
        bool late = left <= 60 && mission.chapter == Campaign::CommonFrequency;
        text(timeLabel(left * Hz), 376, top + 8, 18, late ? Red : Gold, true, 2);
    }
    for (size_t j = 0; j < goals.size(); ++j) {
        auto &goal = goals[j];
        float y = top + 35 + j * 25;
        if (over(24, y - 2, 360, 24))
            ui.rect(24, y - 2, 360, 24, Deck);
        text(goal.done ? "✓" : "›", 36, y, 15, goal.done ? Teal : Gold, true);
        ui.text(goal.label, 56, y, 15, goal.done ? Color(Dim) : Color(Light), !goal.done, 0, 322);
        if (valid(goal.at))
            buttons.push_back({24, y - 2, 360, 24, Jump, goal.at});
    }
    sideTop = top + height;
}
// Who is talking, and what they said.
void radioPanel() {
    if (onAir < 0 || standings || ordersOpen || mapOpen)
        return;
    auto &line = script::lines[onAir];
    auto &role = script::cast[line.who];
    Color tint(role.color);
    const int size = largeCaptions ? 19 : 16;
    auto rows = captions ? ui.wrap(line.text, size, false, 372 - 92) : std::vector<string>{};
    float t = sideTop + 10, step = size + 6, height = std::max(62.f, 36 + rows.size() * step + 8);
    float fade = std::min({1.f, airAge / .18f, (airTime - airAge) / .25f});
    if (fade <= 0)
        return;
    bevel(18, t, 372, height, 7, Color(0x0d2238, .95f * fade), Color(0x050d18, .95f * fade));
    ui.rect(18, t, 4, height, tint.alpha(fade));
    speakerMark(52, t + 32, 21, line.who, airAge, fade);
    text(role.name, 90, t + 9, 15, tint.alpha(fade), true);
    text(role.post, 376, t + 11, 12, Color(Dim, fade), false, 2);
    for (size_t n = 0; n < rows.size(); ++n)
        text(rows[n], 90, t + 33 + n * step, size, Color(Light, fade));
    sideTop = t + height;
}
// A round signal lamp with a moving level meter, tinted for the speaker.
void speakerMark(float x, float y, float r, int who, float age, float fade) {
    Color tint(script::cast[who].color);
    ui.circle(x, y, r, tint.lit(.30f).alpha(fade), 32);
    ui.circle(x, y, r - 2, Color(0x07121f, fade), 32);
    for (int i = -2; i <= 2; ++i) {
        // The machine keeps perfect time. People don't.
        float beat = who == script::Light ? .55f + .45f * sinf(age * 9 - fabsf(float(i)) * 1.1f)
                                          : .35f + .65f * fabsf(sinf(age * (7.3f + i * 1.7f) + i * 2.1f) *
                                                                sinf(age * 3.1f + i));
        float tall = (scene.reduceMotion ? .6f : beat) * r * (1.25f - fabsf(float(i)) * .26f);
        ui.rect(x + i * r * .28f - 1.5f, y - tall / 2, 3, tall, tint.alpha(fade));
    }
}
// Mark the current goal on the ground, or point to it from the screen edge.
void objectiveMarker() {
    if (mapOpen || standings || mission.result >= 0)
        return;
    int at = mission.target(g);
    if (!valid(at))
        return;
    auto p = scene.cam.screen(center(at));
    const float right = w - sidebar - 34, pulse = scene.reduceMotion ? .5f : .5f + .5f * sinf(clock * 3.2f);
    const bool visible = p.x > 30 && p.x < right && p.y > 84 && p.y < h - 40;
    auto diamond = [&](float x, float y, float s, Color c) {
        ui.ink.quad({x, y - s}, {x + s, y}, {x, y + s}, {x - s, y}, c);
    };
    if (visible) {
        float lift = 46 * std::clamp(scene.cam.zoom, .5f, 1.6f) + 5 * pulse;
        ui.rect(p.x - 1, p.y - lift + 9, 2, lift - 9, Color(Gold, .55f));
        diamond(p.x, p.y - lift, 11, Color(Shade, .9f));
        diamond(p.x, p.y - lift, 8, Color(Gold, .8f + .2f * pulse));
        diamond(p.x, p.y - lift, 3, Color(Shade, .9f));
        return;
    }
    float mx = (w - sidebar) / 2, my = h / 2, dx = p.x - mx, dy = p.y - my;
    float reach = std::min((right - mx) / std::max(1.f, fabsf(dx)), (h / 2 - 96) / std::max(1.f, fabsf(dy)));
    float len = std::max(1.f, hypotf(dx, dy)), ux0 = dx / len, uy0 = dy / len;
    float ax = std::max(mx + dx * reach, 34.f), ay = my + dy * reach;
    if (ax < 410 && ay < sideTop + 24)
        ax = 422; // Clear of the panels.
    if (ax > w - sidebar - 330)
        ay = std::max(ay, feedTop() + 133); // Below the weather panel and the event feed.
    ui.circle(ax, ay, 17, Color(Shade, .88f), 28);
    float s = 9 + 2 * pulse;
    ui.ink.tri({ax + ux0 * s, ay + uy0 * s}, {ax - ux0 * 5 - uy0 * 7, ay - uy0 * 5 + ux0 * 7},
               {ax - ux0 * 5 + uy0 * 7, ay - uy0 * 5 - ux0 * 7}, Gold);
    buttons.push_back({ax - 18, ay - 18, 36, 36, Jump, at});
}
