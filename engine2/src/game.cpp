#include "view.hpp"
#include "sound.hpp"
#include "opening.hpp"
#include "updates.hpp"
#include "campaign.hpp"
#include "replay.hpp"
#include "../tests/routes.hpp"
#include "catalog.hpp"
#include "net.hpp"
#include "benchmark.hpp"
#include "../gpu/board.hpp"
#ifdef TIDE_NATIVE
#include "../gpu/device.hpp"
#include "online.hpp"
#endif
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <utility>
#include <stdexcept>
#include <functional>
#include <bitset>
#include <ctime>
#include <cstdlib>
#include <cstring>
namespace tide {
namespace fs = std::filesystem;
using std::string;
using std::to_string;
constexpr unsigned Teal = 0x68f0cc, Sky = 0x72bcff, Gold = 0xf3bc58, Red = 0xff7962, Light = 0xedf5f9,
                   Dim = 0x91aab9, Panel = 0x0d1c28, Deck = 0x142938, Shade = 0x07141e, Edge = 0x294251;
enum Page {
    Menu,
    Setup,
    Game,
    Pause,
    Options,
    Editor,
    Connect,
    Waiting,
    Finished,
    Studio,
    Film,
    Replay,
    Archive
};
enum Battlefield { Glasswater, Breakwater, Basin, Custom, FirstRegion, LastRegion = Custom + RegionCount - 1 };
constexpr const char *mapNames[] = {"Glasswater Bay", "Breakwater Bay", "Crosswind Basin", "Custom coast"};

enum Action {
    Play = 1,
    Rules,
    HotkeyPage,
    OpenMap,
    OpenOrders,
    SelectShape,
    SetPolicy,
    AssignTask,
    QueueMove,
    CancelLine,
    JoinWatch,
    JoinQuick,
    NetTab,
    OnlineRoom,
    OnlinePrivate,
    CopyInvitation,
    ObserverSeat,
    ObserverFog,
    MarkReplay,
    SeekMark,
    FindOrder,
    TickStep,
    TrackCamera,
    Resume,
    Continue,
    PauseGame,
    Workshop,
    Back,
    Quit,
    Settings,
    Multiplayer,
    ConnectNow,
    SaveGame,
    QuitMatch,
    MapSelect,
    PickMap,
    CloseMaps,
    AiSelect,
    ToggleAudio,
    ToggleFullscreen,
    ToggleScroll,
    ToggleDetail,
    Speed,
    ResetMap,
    SaveMap,
    TestMap,
    LoadMap,
    Undo,
    SelectTab,
    Buy,
    OrderMode,
    GoHome,
    ShowRange,
    Paint,
    Browser,
    Browse,
    Gesture,
    Colorway,
    BrushModel,
    EditSide,
    Scheme,
    StartMode,
    UnitOrder,
    AutoRotate,
    StudioScale,
    SelectCategory,
    FocusProduction,
    CycleProduction,
    Players,
    SeatCount,
    Reroll,
    ChooseSeat,
    Team,
    Style,
    TeamPreset,
    Standings,
    Visit,
    Rematch,
    Operation,
    Launch,
    Jump,
    Retry,
    ChangeSlot,
    Adjust,
    ToggleContrast,
    ToggleFlash,
    ToggleGuide,
    SetSubtitles,
    Bind,
    ResetKeys,
    RenderScale,
    InterfaceSize,
    LobbyReady,
    FilterGroup,
    ToggleMotion,
    SubtitleSize,
    SelectChapter,
    NextChapter,
    SkipIntro,
    Library,
    Watch,
    TurnPage,
    PlayPause,
    HoldGame,
    GameSpeed,
    Scrub,
    StepTape,
    PlaybackRate,
    WatchFog,
    Record,
    RestoreSeat,
    UpdateMenu,
    UpdateClose,
    UpdateToggle,
    UpdateWeb,
    UpdateCheck,
    UpdateDownload,
    UpdateCancel,
    UpdateInstall,
    CoachClose,
    TogglePace,
    OpenForecast, SkyApply, SkyCancel, ClearNoon, SkyDefaults, SolarHour, HourStep, CycleSpeed, SkyPattern, SkyIntensity, WeatherImpact
};
struct Button {
    float x, y, w, h;
    int action, param;
    bool contains(float u, float v) const { return u >= x && v >= y && u < x + w && v < y + h; }
};
string load(const fs::path &path) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return "";
    if (fs::file_size(path) > 8000000)
        return "";
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}
bool storeFile(const fs::path &path, const string &text, bool preserveBackup = false) {
    fs::path temp = path;
    temp += ".writing";
    {
        std::ofstream f(temp, std::ios::binary);
        if (!f)
            return false;
        f << text;
        f.close();
        if (!f)
            return false;
    }
    std::error_code ec;
    if (fs::exists(path)) {
        auto prior = path;
        prior += preserveBackup ? ".damaged" : ".bak";
        fs::remove(prior, ec);
        fs::rename(path, prior, ec);
        if (ec)
            return false;
    }
    fs::rename(temp, path, ec);
    return !ec;
}
#include "chart.inc"
struct GameApp {
    ChartRenderer chartRenderer;
    SDL_Window *window = nullptr;
#ifndef TIDE_NATIVE
    SDL_GLContext context = nullptr;
#endif
    fs::path profile;
    updates::Updater updater;
    static constexpr Environment skirmishSky{9,10,1,2,false};
    bool forecastOpen = false;
    Environment skyDraft{};
    bool updateOpen = false, autoUpdates = true, automaticSession = false;
    float nextCheck = 0;
    bool installing() const {
        auto state = updater.view().state;
        return state == updates::State::Installing || state == updates::State::Restart;
    }
    void pollUpdates() {
        updater.poll();
        if (updater.view().state == updates::State::Restart) {
            running = false;
            return;
        }
        if (automaticSession && autoUpdates && page == Menu && !briefing && !updateOpen && clock >= nextCheck) {
            nextCheck = clock + 6 * 3600;
            if (updater.view().state != updates::State::Available)
                updater.check();
        }
    }
    Scene scene;
    Painter ui;
    Sound sound;
    World g;
    Map custom = Map::coast(), draft = custom, setup = custom;
    std::deque<Map> history;
    std::unique_ptr<Client> link;
#ifdef TIDE_NATIVE
    RoomBrowser browser;
    bool internet = true;
    string invitation;
    void addTransport(Client &c) {
        c.setTransport([this](const string &room) {
            return std::make_unique<OnlinePipe>(chartRenderer.base, room);
        });
    }
    void enterRoom(const string &room) {
        auto c = std::make_unique<Client>();
        addTransport(*c);
        c->setStatsPath(profile / "multiplayer.stats");
        c->join("@" + room, 443, room == "quick" ? JoinMode::Quick : JoinMode::Play);
        link = std::move(c);
        switchPage(Waiting);
    }
    void typeCode(const string &s) {
        for (char ch : s) {
            if (ch >= 'a' && ch <= 'z')
                ch = char(ch - 'a' + 'A');
            if (((ch >= 'A' && ch <= 'Z') || (ch >= '2' && ch <= '7')) && invitation.size() < 10)
                invitation += ch;
        }
    }
#endif
    string roomName() const {
        if (!link || link->room().empty())
            return endpoint;
        string id = link->room();
        if (id == "quick") return "Quick match";
        if (id == "open") return "Glasswater Bay";
        if (id == "bay") return "Breakwater Bay";
        if (id == "basin") return "Crosswind Basin";
        if (id == "new") return "Creating private room";
        return "Room code   " + id;
    }
    Page page = Menu, previous = Menu;
    bool running = true, fullscreen = false, scroll = true, customValid = false, standings = false;
    bool dragging = false, pan = false, rotate = false, draw = false, minidrag = false;
    Battlefield battlefield = Glasswater;
    Page mapOrigin = Menu;
    bool choosingMap = false;
    std::vector<Map> mapChoices;
    static const char *fieldName(Battlefield name) {
        return name >= FirstRegion ? regions[name - Custom].name : mapNames[name];
    }
    void openMapChoices() {
        choosingMap = true;
        mapChoices.resize(LastRegion + 1);
        mapChoices[Glasswater] = Map::coast();
        mapChoices[Breakwater] = Map::breakwater();
        mapChoices[Basin] = Map::arena(setup.count, seed);
        mapChoices[Custom] = custom;
        for (int i = 1; i < RegionCount; ++i)
            mapChoices[Custom + i] = Map::regional(i);
    }
    int seat = 0, seed = 0, choice = 0, brushSide = 0, brushSlot = 90;
    bool fromEditor = false, spin = true;
    Camera editorCam;
    string search;
    int category[2] = {}, productionFocus = -1;
    int tab = 0, tool = Grass, mode = -1, speed = 1, lastGroup = 0;
    std::set<int> groups[10];
    float x = 0, y = 0, downX = 0, downY = 0, w = 1440, h = 810, sidebar = 264, ux = 1, ratioX = 1,
          ratioY = 1;
    int px = 0, py = 0;
    float clock = 0, acc = 0, messageEnd = 0, lastGroupTime = 0, velX = 0, velY = 0;
    string message, endpoint = "127.0.0.1:48900";
    std::vector<Button> buttons;
    int me() const { return scene.me; }
    bool field() const { return page == Game || page == Editor; }

    auto &selection() { return scene.selected; }
    int pointerCell() const {
        if (x < 0 || x >= w - sidebar || y < 0 || y >= h)
            return -1;
        auto p = scene.cam.ground(x, y);
        return cell((int)floorf(p.x), (int)floorf(p.y));
    }
    void note(string text) {
        message = std::move(text);
        messageEnd = clock + 2.4f;
    }
#include "feedback.inc"
#include "session.inc"
#include "coach.inc"
#include "story.inc"
    // Local games can run slower or faster, or hold still while orders are
    // given. The simulation always advances in the same whole ticks.
    static constexpr const char *tempoNames[] = {"Slow", "Normal", "Fast", "Fastest"};
    int tempo = 1;
    bool held = false;
    float pace() const {
        static constexpr float rates[] = {.6f, 1.f, 1.5f, 2.f};
        return link ? 1.f : held ? 0.f : rates[tempo];
    }
    float curtain = -1; // Seconds since the mission was decided.
    int finishTick = 0;
    bool cinematics = true;
#include "history.inc"
#include "directives.inc"
    void settings() {
        std::ostringstream out;
        out << sound.on << ' ' << scene.detail() << ' ' << scroll << ' ' << fullscreen << ' ' << speed << ' '
            << scene.quality << ' ' << scene.contrast << ' ' << scene.reduceFlash << ' ' << scene.renderScale
            << ' ' << uiScale << ' ' << guidance << ' ' << captions << ' ' << saveSlot;
        for (int v : sound.levels)
            out << ' ' << v;
        for (int i = 0; i < 8; ++i)
            out << ' ' << keymap[i];
        out << ' ' << scene.reduceMotion << ' ' << largeCaptions << ' ' << autoUpdates;
        for (size_t i = 8; i < keymap.size(); ++i)
            out << ' ' << keymap[i];
        out << '\n';
        storeFile(profile / "settings.cfg", out.str());
    }
    // Opaque production chrome covers the right side. Shrink both the logical
    // camera and its physical viewport by the same amount so picking, projected
    // labels, world scale and shadow framing stay invariant. Leave a narrow
    // overscan for filtered edges. Never crop a spectator or an editor.
    void renderWorld() {
        auto &cam = scene.cam;
        if (page != Game || watching() || cam.side <= 12 || cam.w <= cam.side) {
            scene.render(g);
            return;
        }
        float full = cam.w, panel = cam.side;
        const int hidden = int((panel - 10) * px / full);
        const float crop = hidden * full / px;
        cam.w -= crop;
        cam.side -= crop;
        glViewport(0, 0, px - hidden, py);
        scene.render(g);
        cam.w = full;
        cam.side = panel;
        glViewport(0, 0, px, py);
    }
    void dimensions() {
        int width, height;
        SDL_GetWindowSize(window, &width, &height);
        drawableSize(window, px, py);
        ux = std::max(.4f, std::min(std::min(px / 1024.f, py / 766.f),
                                    std::min(px / 1100.f, py / 810.f) * uiScale / 100.f));
        w = px / ux;
        h = py / ux;
        ratioX = w / std::max(1, width);
        ratioY = h / std::max(1, height);
        scene.cam.w = w;
        scene.cam.h = h;
        glViewport(0, 0, px, py);
    }
    void init(bool hidden, int width, int height, string dataPath, string profilePath, IntroMode intro) {
        SDL_SetMainReady();
#ifdef TIDE_NATIVE
        if (!SDL_Init(SDL_INIT_VIDEO) || !TTF_Init())
            throw std::runtime_error(SDL_GetError());
        const char *base = SDL_GetBasePath();
#else
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0 || TTF_Init())
            throw std::runtime_error(SDL_GetError());
        char *base = SDL_GetBasePath();
#endif
        char *prefs = SDL_GetPrefPath("Aurora", "Tideline");
        if (!base || !prefs)
            throw std::runtime_error("No installation or profile directory");
        ui.assets = dataPath.empty() ? string(base) + "assets" : dataPath;
        profile = fs::u8path(profilePath.empty() ? string(prefs) : profilePath);
        chartRenderer.base = fs::u8path(base);
        updater.init(updates::locate(fs::u8path(base)));
        SDL_free(prefs);
#ifndef TIDE_NATIVE
        SDL_free(base);
#endif
        fs::create_directories(profile);
        std::istringstream saved(load(profile / "settings.cfg"));
        bool detailed = true;
        int tier = 2;
        saved >> sound.on >> detailed >> scroll >> fullscreen >> speed;
        scene.quality = (saved >> tier) && tier >= 0 && tier <= 3 ? tier : detailed ? 2 : 0;
        speed = std::clamp(speed, 0, 2);
        if (saved >> scene.contrast >> scene.reduceFlash >> scene.renderScale >> uiScale >> guidance >>
            captions >> saveSlot) {
            if (scene.renderScale)
                scene.renderScale = std::clamp(scene.renderScale, 50, 100);
            uiScale = std::clamp(uiScale, 80, 110);
            saveSlot = std::clamp(saveSlot, 0, 4);
            for (auto &n : sound.levels) {
                saved >> n;
                n = std::clamp(n, 0, 100);
            }
            // Keep the original eight positions intact for existing profiles.
            for (int i = 0; i < 8; ++i)
                saved >> keymap[i];
            saved >> scene.reduceMotion >> largeCaptions >> autoUpdates;
            for (size_t i = 8; i < keymap.size(); ++i)
                if (!(saved >> keymap[i]))
                    break;
            sanitizeBindings();
        }
        readCareer();
        savedSeat = load(seatFile());
#ifdef TIDE_NATIVE
        const bool haveAudio = SDL_InitSubSystem(SDL_INIT_AUDIO);
#else
        const bool haveAudio = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
#endif
        customValid = custom.decode(load(profile / "coast.tide"));
        draft = custom;
        setup.landing = 1;
        setup.environment = skirmishSky;
        seat = soloRoster(setup);
#ifdef TIDE_NATIVE
        gpu::screen.create(hidden, width, height);
        window = gpu::screen.handle;
        SDL_SetWindowMinimumSize(window, 960, 640);
        if (fullscreen && !hidden)
            SDL_SetWindowFullscreen(window, true);
        SDL_HideCursor();
#else
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        for (int aa : {4, 0}) {
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, aa ? 1 : 0);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, aa);
            window = SDL_CreateWindow("Aurora 2.0  /  Tideline", SDL_WINDOWPOS_CENTERED,
                                      SDL_WINDOWPOS_CENTERED, width, height,
                                      SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI |
                                          (hidden ? SDL_WINDOW_HIDDEN : 0));
            if (window && (context = SDL_GL_CreateContext(window)))
                break;
            if (window)
                SDL_DestroyWindow(window);
            window = nullptr;
        }
        if (!window)
            throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window, 960, 640);
        if (fullscreen && !hidden)
            SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
        // SDL may probe newer GL version enums on a 2.1 context. Isolate
        // any loader errors from the game's own upload/validation checks.
        glGetError();
        SDL_GL_SetSwapInterval(hidden ? 0 : 1);
        SDL_ShowCursor(SDL_DISABLE);
#endif
        const auto seen = profile / "silent-channel.seen";
        const bool automatic = intro == IntroMode::Automatic && !scene.reduceFlash && !scene.reduceMotion &&
                               !std::getenv("TIDELINE_CI") && !fs::exists(seen);
        if (!hidden && (intro == IntroMode::Replay || automatic)) {
            auto result = playOpening(window, ui, haveAudio && sound.on, captions, largeCaptions);
            if (result == IntroResult::Quit) {
                running = false;
                return;
            }
            if (result == IntroResult::Shown && !fs::exists(seen))
                storeFile(seen, "1\n");
        }
        // The opening owns a short-lived queued device. Start the regular mixer only after it closes.
        if (haveAudio)
            sound.init(ui.assets);
        else
            sound.prepare(ui.assets); // Keep the spoken line timings for silent cinematics.
        sound.sync(false, false);
        dimensions();
#ifdef TIDE_NATIVE
        float mouseX, mouseY;
#else
        int mouseX, mouseY;
#endif
        SDL_GetMouseState(&mouseX, &mouseY);
        x = mouseX * ratioX;
        y = mouseY * ratioY;
        scene.init(ui.assets, hidden);
        scene.build(g.map);
        std::cout << "Audio " << (sound.dev ? SDL_GetCurrentAudioDriver() : "unavailable") << " | PCM "
                  << sound.loaded << "/" << Sound::Click << "\n";
#if defined(__aarch64__) || defined(_M_ARM64)
        constexpr auto arch = "arm64";
#else
        constexpr auto arch = "x64";
#endif
#ifdef TIDE_NATIVE
        std::cout << "Tideline " << arch << " | " << gpu::screen.driver()
#else
        std::cout << "Tideline " << arch << " | " << glGetString(GL_RENDERER)
#endif
                  << " | " << px << " x " << py
                  << "\n";
    }
    ~GameApp() {
        link.reset();
#ifdef TIDE_NATIVE
        browser.request.reset();
#endif
        if (sound.dev)
            closePlayback(sound.dev);
#ifdef TIDE_NATIVE
        if (gpu::screen.started) {
#else
        if (context) {
#endif
            chartRenderer.release();
            ui.clear();
            scene.shutdown();
#ifndef TIDE_NATIVE
            SDL_GL_DeleteContext(context);
#endif
        }
#ifdef TIDE_NATIVE
        gpu::screen.destroy();
#else
        if (window)
            SDL_DestroyWindow(window);
#endif
        TTF_Quit();
        SDL_Quit();
    }
    void cancel() {
        scene.ghost = mode = -1;
        facingDrag = wallDrag = mapOpen = ordersOpen = false;
        zoomTail = 0;
        slider = -1;
        dragging = draw = rotate = pan = minidrag = false;
        velX = velY = 0;
    }
    void switchPage(Page p) {
        cancel();
        standings = false;
        buttons.clear();
        if (page == Connect || page == Studio)
#ifdef TIDE_NATIVE
            SDL_StopTextInput(window);
#else
            SDL_StopTextInput();
#endif
#ifdef TIDE_NATIVE
        if (p == Connect)
            browser.next = 0;
        else
            browser.request.reset();
#endif
        page = p;
        forecastOpen = false;
        slider = keyCapture = -1;
        briefing = false;
        if (p == Connect || p == Studio)
#ifdef TIDE_NATIVE
            SDL_StartTextInput(window);
#else
            SDL_StartTextInput();
#endif
        if (p != Studio)
            scene.exhibit = 0;
    }
    void home() {
        auto p = center(g.map.home[me()]);
        for (int k : {Hub, Rig}) {
            int id = g.closest(me(), k, g.map.home[me()]);
            if (id) {
                p = center(g.find(id)->pos());
                break;
            }
        }
        scene.cam.x = p.x;
        scene.cam.y = p.y + .84f;
        zoomTail = 0;
        scene.cam.turn = p.x < Width / 2 ? -.42f : .42f;
        scene.cam.zoom = 1;
        scene.cam.tilt = .82f;
        velX = velY = 0;
    }
    void start(World next, Page dest = Game, int s = 0) {
        g = std::move(next);
        scene.me = s;
        scene.reveal = false;
        stopLine();
        followUnit = 0;
        pinned.fill(false);
        shape = AutoFormation;
        saveStamp = g.tick;
        checkpoint.clear();
        beginWatch();
        switchPage(dest);
        category[0] = category[1] = 0;
        productionFocus = -1;
        tab = 0;
        acc = 0;
        selection().clear();
        for (auto &group : groups)
            group.clear();
        scene.signal = -1;
        scene.hover = 0;
        scene.range = false;
        message.clear();
        scene.cam.side = sidebar;
        scene.editing = dest == Editor;
        curtain = -1;
        held = false;
        scene.clearPoses();
        scene.build(g.map);
        home();
        if (dest == Game && g.map.landing) {
            if (int rig = g.closest(me(), Rig, g.map.home[me()])) {
                selection() = {rig};
                if (guidance)
                    note(string("Press ") + SDL_GetKeyName(keymap[0]) + " to deploy your mobile HQ");
            }
        }
        if (dest == Editor) {
            scene.cam.x = Width / 2;
            scene.cam.y = Height / 2;
            scene.cam.turn = 0;
            scene.cam.tilt = 1.35;
            scene.cam.zoom = .28f;
        }
    }
    void menu() {
        clearRadio();
        epilogue = false;
        curtain = -1;
        link.reset();
        start(World(Map::coast(), 0), Menu);
        scene.cam.side = 0;
    }
    void problem(const string &what) {
        menu();
        note(what);
    }
    int producer(int k) {
        for (int i : selection())
            if (auto e = g.find(i);
                e && e->kind == g.players[me()].item(k).producer && e->ready() && e->side == me())
                return i;
        int best = 7, id = 0;
        for (auto &[i, e] : g.units)
            if (e.kind == g.players[me()].item(k).producer && e.side == me() && e.ready() &&
                int(e.queue.size()) < best) {
                best = e.queue.size();
                id = i;
            }
        return id;
    }
    bool send(Order o) {
        if (watching() || (link && link->lobby && (link->reconnecting || link->connected < link->humans)))
            return false;
        // A local deployment morphs the rig before an acknowledgement can inspect it.
        auto unit = o.verb == Deploy ? g.find(o.who) : nullptr;
        bool deploying = unit && unit->kind == Rig;
        bool ok = link ? link->send(o) : g.command(me(), o);
        if (ok) {
            if (o.verb == Rally)
                logbook.rallied = true;
            if (deploying)
                radio(S::FleetCalls + g.players[me()].faction * 32 + 6 * 4 + 2);
            else if (auto u = g.find(o.who))
                acknowledge(*u, o.verb, o.at);
        }
        return ok;
    }
    // Solo saves can restore the local commander from the one human slot.
    // With a passive opponent both slots are idle and the player is P1.
    static int soloRoster(Map &m) {
        if (m.count == 2 && !m.bots[0] && !m.bots[1])
            return 0;
        int local = 0;
        for (int i = 0; i < m.count; ++i)
            if (m.bots[i] == 0) {
                local = i;
                break;
            }
        for (int i = 0; i < m.count; ++i)
            m.bots[i] = i == local ? 0 : std::max(1, m.bots[i]);
        return local;
    }
    void selectField(Battlefield name, int count = 2) {
        battlefield = name;
        if (name == Custom) {
            bool advanced = setup.advanced, beta = setup.beta;
            auto env = setup.environment;
            setup = custom;
            setup.environment = env;
            setup.advanced = advanced;
            setup.beta = beta;
            seat = soloRoster(setup);
            return;
        }
        Map next = name >= FirstRegion  ? Map::regional(name - Custom)
                   : name == Basin        ? Map::arena(count, seed)
                   : name == Breakwater ? Map::breakwater()
                                        : Map::coast();
        next.landing = setup.landing;
        next.advanced = setup.advanced;
        next.beta = setup.beta;
        next.environment = setup.environment;
        if (seat >= next.count)
            seat = 0;
        for (int i = 0; i < next.count; ++i) {
            next.crews[i] = setup.crews[i];
            next.bots[i] = i == seat ? 0 : std::max(1, setup.bots[i]);
            next.teams[i] = setup.teams[i] < next.count ? setup.teams[i] : i;
            next.personalities[i] = setup.personalities[i];
        }
        if (next.count == 2) {
            next.teams[0] = 0;
            next.teams[1] = 1;
            if (setup.count == 2)
                next.bots[1 - seat] = setup.bots[1 - seat];
        }
        setup = std::move(next);
    }
    bool hasRival() const {
        for (int i = 0; i < setup.count; ++i)
            if (setup.teams[seat] != setup.teams[i])
                return true;
        return false;
    }
    void choose(int i) {
        choice = (i + DesignCount) % DesignCount;
        scene.exhibit = designs[choice].slot;
        scene.examine = 0;
        scene.clearPoses();
    }
    void closeStudio(bool paint) {
        if (!fromEditor && !paint) {
            menu();
            return;
        }
        if (!fromEditor) {
            draft = setup;
            brushSide = seat;
            history.clear();
        }
        if (paint) {
            tool = TileCount + 2;
            brushSlot = scene.exhibit;
        }
        start(World(Map::coast(), 0), Editor);
        g.map = draft;
        scene.build(draft);
        if (fromEditor)
            scene.cam = editorCam;
    }
    void buy(int k) {
        cancel();
        auto &p = g.players[me()];
        if (p.item(k).site() && linePlan.key >= 0 && !(p.plan == k && !p.finished())) {
            note("Cancel the current defense line first");
            return;
        }
        if (g.map.landing && p.item(k).site() && p.plan == k && !p.finished()) {
            productionFocus = 0;
            send({Hold});
            return;
        }
        if (const char *r = g.requirement(me(), k)) {
            note(string(r) == "Limit reached" ? string(r) : string("Requires ") + r);
            return;
        }
        if (g.map.landing && p.item(k).site()) {
            if (p.plan == k && p.finished()) {
                scene.ghost = k;
                note("Choose a green building site");
                return;
            }
            if (!send({Commission, 0, 0, k}))
                note("Finish or cancel the current structure first");
            else
                productionFocus = 0;
            return;
        }
        if (!g.map.landing && p.money < p.item(k).cost) {
            note("Need more credits");
            return;
        }
        if (p.item(k).site()) {
            scene.ghost = k;
            note("Choose a green site near your base");
            return;
        }
        int i = producer(k);
        if (!i) {
            note(string("Build a ") + p.item(p.item(k).producer).name + " first");
            return;
        }
        int amount = (SDL_GetModState() & KMOD_SHIFT) ? 5 : 1;
        int made = 0;
        // Ctrl distributes production across available factories. Account
        // for requests in this batch before the network echoes the orders.
        if (SDL_GetModState() & KMOD_CTRL) {
            std::map<int, int> depth;
            for (auto &[id, e] : g.units)
                if (e.side == me() && e.ready() && e.kind == p.item(k).producer && !e.pause &&
                    e.queue.size() < 6)
                    depth[id] = int(e.queue.size());
            while (made < amount && !depth.empty()) {
                auto best = std::min_element(depth.begin(), depth.end(),
                                             [](auto &a, auto &b) { return a.second < b.second; });
                i = best->first;
                if (!send({Train, i, 0, k}))
                    break;
                ++made;
                if (++best->second == 6)
                    depth.erase(best);
            }
        } else
            while (made < amount && send({Train, i, 0, k}))
                made++;
        if (made) {
            productionFocus = i;
            note(string(p.item(k).name) + (made > 1 ? " ×" + to_string(made) : "") + " queued");
            selection() = {i};
        } else
            note("Production queue full");
    }
    void applyTool() {
        int i = pointerCell();
        if (!valid(i))
            return;
        if (tool == TileCount + 2) {
            Placement item{brushSlot, brushSide};
            if (!draft.canPlace(i, item)) {
                note("Choose clear space away from the bases");
                return;
            }
            draft.placements[i] = item;
        } else if (tool == TileCount + 3)
            draft.placements.erase(i);
        else if (tool < TileCount) {
            if (draft.tile[i] == tool)
                return;
            draft.tile[i] = tool;
            draft.amount[i] = tool == Ore ? 3600 : 0;
        } else
            draft.home[brushSide] = i;
        g.map = draft;
        scene.build(draft);
    }
    void action(int a, int v = 0) {
        sound.play(730);
        switch (a) {
        case HotkeyPage:
            keyCapture = -1;
            bindingPage ^= 1;
            break;
        case Rules:
            setup.advanced = !setup.advanced;
            setup.beta = setup.advanced;
            if (!setup.advanced)
                setup.environment.tactical = false;
            break;
        case OpenForecast:
            skyDraft = setup.environment;
            forecastOpen = true;
            buttons.clear();
            break;
        case SkyApply:
            if (skyDraft.valid()) {
                skyDraft.tactical &= setup.advanced;
                setup.environment = skyDraft;
            }
            [[fallthrough]];
        case SkyCancel:
            forecastOpen = false;
            buttons.clear();
            break;
        case ClearNoon: skyDraft = {}; break;
        case SkyDefaults: skyDraft = skirmishSky; break;
        case SolarHour: skyDraft.startHour = v; break;
        case HourStep: skyDraft.startHour = (skyDraft.startHour + v + 24) % 24; break;
        case CycleSpeed: skyDraft.cycleMinutes = v; break;
        case SkyPattern:
            skyDraft.pattern = v;
            if (v && !skyDraft.intensity)
                skyDraft.intensity = 2;
            break;
        case SkyIntensity: skyDraft.intensity = v; break;
        case WeatherImpact:
            skyDraft.tactical = setup.advanced && v;
            break;
        case OpenMap:
            toggleMap();
            break;
        case OpenOrders: {
            bool open = !ordersOpen;
            cancel();
            ordersOpen = open;
            standings = false;
            break;
        }
        case SelectShape:
            shape = v;
            break;
        case SetPolicy:
            issueStance(v);
            break;
        case AssignTask:
            aimTask(v);
            break;
        case QueueMove:
            promote(v);
            break;
        case CancelLine:
            stopLine();
            note("Remaining line cancelled");
            break;
        case MarkReplay:
            markReplay();
            break;
        case SeekMark:
            seekMark(v);
            break;
        case FindOrder:
            findOrder(v);
            break;
        case TickStep:
            playing = false;
            jumpReplay((seekTick < 0 ? g.tick : seekTick) + v);
            break;
        case ObserverSeat:
            observerSeat(v);
            break;
        case ObserverFog:
            showAll = !showAll;
            followUnit = 0;
            break;
        case TrackCamera:
            toggleFollow();
            break;
        case UpdateMenu:
        case UpdateClose:
            updateOpen = a == UpdateMenu;
            buttons.clear();
            break;
        case UpdateToggle:
            autoUpdates = !autoUpdates;
            settings();
            if (!autoUpdates && updater.view().state == updates::State::Checking)
                updater.cancel();
            break;
        case UpdateWeb:
#ifdef TIDE_NATIVE
            if (!SDL_OpenURL(updates::releases))
#else
            if (SDL_OpenURL(updates::releases) < 0)
#endif
                note("Visit github.com/faisal0788/aurora/releases");
            break;
        case UpdateCheck:
            nextCheck = clock + 6 * 3600;
            updater.check();
            break;
        case UpdateDownload:
            updater.download();
            break;
        case UpdateCancel:
            updater.cancel();
            break;
        case UpdateInstall:
            settings();
            updater.install();
            buttons.clear();
            break;
        case FilterGroup:
            filterGroup(v);
            break;
        case ToggleMotion:
            scene.reduceMotion = !scene.reduceMotion;
            break;
        case SubtitleSize:
            largeCaptions = v != 0;
            break;
        case SelectChapter:
            if (unlocked(v))
                chapterChoice = v;
            break;
        case NextChapter:
            chapterChoice = v;
            menu();
            briefing = true;
            break;
        case SkipIntro:
            finishFilm();
            break;
        case CoachClose:
            coach.dismissed = true;
            break;
        case TogglePace:
            relaxedPace = !relaxedPace;
            storeCareer();
            break;
        case Library:
            browse();
            break;
        case Watch:
            openReplay(v);
            break;
        case TurnPage:
            archivePage = std::clamp(archivePage + v, 0, std::max(0, (int(archive.size()) - 1) / 6));
            break;
        case PlayPause:
            if (g.tick == tape.end) {
                jumpReplay(0);
                playing = true;
            } else
                playing = !playing;
            break;
        case Scrub:
            jumpReplay(int(tape.end * std::clamp((x - w * .5f + 372) / 744.f, 0.f, 1.f)));
            break;
        case StepTape:
            jumpReplay(g.tick + v * Hz);
            break;
        case PlaybackRate:
            playSpeed = playSpeed == 4 ? 1 : playSpeed * 2;
            break;
        case WatchFog:
            showAll = !showAll;
            break;
        case RestoreSeat:
            reconnectSeat();
            break;
        case Record:
            note(recordMatch() ? "Saved to Replays" : "Could not save replay");
            break;
        case LobbyReady:
            if (link && link->lobby && !watching() && !link->matchmaking)
                link->setReady(!link->ready);
            break;
        case Players:
            switchPage(Setup);
            break;
        case SeatCount:
            if (v != setup.count)
                selectField(Basin, v);
            break;
        case Reroll:
            if (battlefield == Basin)
                seed = (seed + 1) % 1000;
            selectField(Basin, setup.count);
            break;
        case ChooseSeat:
            if (v != seat) {
                setup.bots[seat] = std::max(1, setup.bots[v]);
                setup.bots[v] = 0;
                seat = v;
            }
            break;
        case Team:
            setup.teams[v] = (setup.teams[v] + 1) % setup.count;
            break;
        case TeamPreset:
            for (int i = 0; i < setup.count; ++i)
                setup.teams[i] = v == 1 ? int(i >= setup.count / 2) : v == 2 ? i / 2 : i;
            break;
        case Style:
            setup.personalities[v] = (setup.personalities[v] + 1) % std::size(personalityNames);
            break;
        case Scheme:
            setup.crews[v] = (setup.crews[v] + 1) % FactionCount;
            break;
        case StartMode:
            setup.landing ^= 1;
            break;
        case Standings:
            ordersOpen = mapOpen = false;
            standings = !standings;
            break;
        case Visit: {
            auto p = center(g.map.home[v]);
            scene.cam.x = p.x;
            scene.cam.y = p.y;
            velX = velY = 0;
            standings = false;
            break;
        }
        case Browser: {
            fromEditor = page == Editor;
            editorCam = scene.cam;
            Map blank = Map::coast();
            blank.tile.fill(Grass);
            blank.amount.fill(0);
            start(World(blank, 0), Studio);
            search.clear();
            scene.cam.x = 32;
            scene.cam.y = 21;
            scene.cam.zoom = 1.42f;
            scene.cam.turn = .48f;
            scene.cam.tilt = .63f;
            scene.motion = 0;
            scene.livery = 0;
            spin = true;
            choose(choice);
            break;
        }
        case Browse:
            search.clear();
            choose(choice + v);
            break;
        case Gesture:
            scene.motion = v;
            scene.examine = 0;
            scene.clearPoses();
            break;
        case Colorway:
            scene.livery = v;
            break;
        case AutoRotate:
            spin = !spin;
            break;
        case StudioScale:
            scene.cam.zoom = std::clamp(scene.cam.zoom + v * .14f, .4f, 3.2f);
            break;
        case BrushModel:
            closeStudio(true);
            break;
        case EditSide:
            brushSide = (brushSide + 1) % draft.count;
            break;
        case UnitOrder:
            if (v == Scrap) {
                stopLine();
                send({Scrap});
                cancel();
                break;
            }
            if (v == Hold && selection().empty())
                break;
            for (int id : selection()) {
                if (selection().size() > 1 && !groupCanOrder(id, v))
                    continue;
                if (!send({v, id})) {
                    if (v == Unload)
                        note("Move closer to open ground");
                    if (v == Deploy)
                        note("Clear the 3 × 3 site or finish production");
                }
            }
            break;
        case Play:
            if (!hasRival()) {
                switchPage(Setup);
                note("Assign at least two different teams");
            } else
                start(World(setup, 1, setup.beta, true), Game, seat);
            break;
        case Rematch:
            if (mission.active())
                launchChapter(mission.chapter, false);
            else
                start(World(g.start, g.difficulty, g.adaptiveAI, g.streets), Game, me());
            break;
        case Resume:
            switchPage(Game);
            break;
        case Continue:
            restoreSlot(saveSlot);
            break;
        case ChangeSlot:
            saveSlot = (saveSlot + 1) % 5;
            settings();
            break;
        case SaveGame:
            if (saveSlot == 4)
                note("Choose a manual slot with the slot button");
            else if (saveSlotTo(saveSlot))
                note(string(slots[saveSlot]) + " saved");
            else
                note("Could not save this match");
            break;
        case Operation:
            briefing = !briefing;
            buttons.clear();
            break;
        case Launch:
            if (unlocked(chapterChoice))
                launchChapter(chapterChoice, true);
            break;
        case Jump:
            visitPing(v);
            break;
        case Retry: {
            auto data = checkpoint;
            if (!resumeData(data))
                note("No checkpoint available");
            break;
        }
        case ToggleGuide:
            guidance = !guidance;
            if (page == Game)
                settings();
            break;
        case SetSubtitles:
            captions = v != 0;
            break;
        case ToggleContrast:
            scene.contrast = !scene.contrast;
            break;
        case ToggleFlash:
            scene.reduceFlash = !scene.reduceFlash;
            break;
        case Adjust:
            slider = v;
            updateSlider();
            break;
        case InterfaceSize:
            uiScale = uiScale >= 110 ? 80 : uiScale + 10;
            dimensions();
            break;
        case RenderScale:
            scene.renderScale = scene.renderScale == 100  ? 85
                                : scene.renderScale == 85 ? 70
                                : scene.renderScale == 70 ? 55
                                : scene.renderScale == 55 ? 0
                                                          : 100;
            break;
        case Bind:
            keyCapture = v;
            break;
        case ResetKeys:
            keymap = defaults;
            keyCapture = -1;
            break;
        case HoldGame:
            held = !held;
            sound.play(660);
            break;
        case GameSpeed: {
            int next = v ? std::clamp(tempo + v, 0, 3) : (tempo + 1) % 4;
            if (next == tempo)
                break;
            tempo = next;
            held = false;
            note(string("Game speed   /   ") + tempoNames[tempo]);
            break;
        }
        case PauseGame:
            switchPage(Pause);
            break;
        case QuitMatch:
            menu();
            break;
        case Quit:
            running = false;
            break;
        case Settings:
            bindingPage = 0;
            message.clear();
            previous = page;
            switchPage(Options);
            break;
        case Back:
            if (page == Studio) {
                closeStudio(false);
                break;
            }
            if (page == Options) {
                settings();
                switchPage(previous);
            } else
                menu();
            break;
        case Multiplayer:
            switchPage(Connect);
            break;
#ifdef TIDE_NATIVE
        case NetTab:
            internet = !internet;
            browser.request.reset();
            browser.next = 0;
            break;
        case OnlineRoom: {
            static const char *ids[] = {"open", "bay", "basin", "quick", "new"};
            if (v >= 0 && v < 5)
                enterRoom(ids[v]);
            break;
        }
        case OnlinePrivate:
            if (invitation.size() == 10)
                enterRoom(invitation);
            else
                note("Enter the 10-character room code");
            break;
        case CopyInvitation:
            if (link && link->room().size() == 10 && SDL_SetClipboardText(link->room().c_str()))
                note("Room code copied");
            break;
#endif
        case JoinWatch:
        case JoinQuick:
        case ConnectNow: {
            auto p = endpoint.find(':');
            if (p == string::npos) {
                note("Enter an IPv4 address and port");
                break;
            }
            auto client = std::make_unique<Client>();
            client->setStatsPath(profile / "multiplayer.stats");
            client->join(endpoint.substr(0, p), std::stoi(endpoint.substr(p + 1)),
                         a == JoinWatch   ? JoinMode::Watch
                         : a == JoinQuick ? JoinMode::Quick
                                          : JoinMode::Play);
            link = std::move(client);
            switchPage(Waiting);
            break;
        }
        case Workshop:
            draft = setup;
            brushSide = seat;
            start(World(draft, 0), Editor);
            history.clear();
            break;
        case LoadMap:
            if (customValid) {
                draft = custom;
                brushSide = 0;
                start(World(draft, 0), Editor);
                history.clear();
            } else
                note("No saved map");
            break;
        case ResetMap: {
            history.push_back(draft);
            auto clean = draft.count > 2 ? Map::arena(draft.count, seed) : Map::coast();
            draft.placements.clear();
            draft.tile = clean.tile;
            draft.amount = clean.amount;
            std::copy_n(clean.home, draft.count, draft.home);
            start(World(draft, 0), Editor);
            break;
        }
        case SaveMap:
        case TestMap: {
            if (!draft.playable()) {
                note("Check teams, bases, nearby crystals and a clear land route");
                break;
            }
            if (a == TestMap) {
                auto test = draft;
                int local = soloRoster(test);
                start(World(test), Game, local);
            } else if (storeFile(profile / "coast.tide", draft.encode())) {
                custom = draft;
                customValid = true;
                selectField(Custom);
                note("Map saved to Custom coast");
            } else
                note("Map write failed");
            break;
        }
        case Undo:
            if (!history.empty()) {
                draft = history.back();
                history.pop_back();
                brushSide %= draft.count;
                g.map = draft;
                scene.build(draft);
            }
            break;
        case MapSelect:
            mapOrigin = page;
            switchPage(Setup);
            openMapChoices();
            break;
        case PickMap:
            if (choosingMap && v >= 0 && v <= LastRegion && (v != Custom || customValid)) {
                selectField(Battlefield(v), setup.count);
                choosingMap = false;
                switchPage(mapOrigin);
            }
            break;
        case CloseMaps:
            choosingMap = false;
            switchPage(mapOrigin);
            break;
        case AiSelect:
            if (v != seat)
                setup.bots[v] = nextDifficulty(setup.bots[v]);
            if (setup.bots[v] == 0 && v != seat && (seat || setup.count > 2))
                setup.bots[v] = Beginner;
            break;
        case ToggleAudio:
            sound.on = !sound.on;
            break;
        case ToggleScroll:
            scroll = !scroll;
            break;
        case ToggleDetail:
            scene.quality = (scene.quality + 1) % 4;
            break;
        case ToggleFullscreen:
#ifdef TIDE_NATIVE
            if (SDL_SetWindowFullscreen(window, !fullscreen))
#else
            if (SDL_SetWindowFullscreen(window, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP) == 0)
#endif
                fullscreen = !fullscreen;
            dimensions();
            break;
        case Speed:
            speed = (speed + 1) % 3;
            break;
        case SelectCategory:
            if (tab < 2) {
                cancel();
                category[tab] = (v + groupCount(tab)) % groupCount(tab);
            }
            break;
        case FocusProduction:
            focusJob(v);
            break;
        case CycleProduction:
            productionFocus = v;
            break;
        case SelectTab:
            cancel();
            tab = v;
            break;
        case GoHome:
            home();
            break;
        case ShowRange:
            scene.range = !scene.range;
            break;
        case Buy:
            buy(v);
            break;
        case Paint:
            tool = v;
            break;
        case OrderMode:
            cancel();
            if (v == Boost) {
                note(send({Boost}) ? "Overdrive engaged" : "Overdrive needs power and charge");
            } else if (v == Stop || v == Cancel) {
                for (int id : selection())
                    send({v, id});
            } else {
                mode = v;
                note(v == Sweep    ? "Choose an attack-move destination"
                     : v == Repair ? "Choose a repair zone"
                                   : "Choose a visible strike zone");
            }
            break;
        }
    }
    void minimap() {
        scene.cam.x = (x - w + sidebar - 14) * Width / (sidebar - 28);
        scene.cam.y = (y - 64) * Height / 158;
        scene.cam.clamp();
        velX = velY = 0;
    }
    void order(bool explicitMode) {
        int c = pointerCell();
        if (!valid(c))
            return;
        int who = scene.pick(g, x, y);
        bool ok = false;
        auto &f = g.players[me()];
        auto target = g.find(who);
        if (g.map.advanced && isTask(mode)) {
            issueTask(c, who);
            return;
        }
        if (scene.ghost >= 0) {
            if (g.canBuild(me(), scene.ghost, c))
                ok = send({Build, 0, c, scene.ghost});
            if (!ok) {
                note(scene.ghost == Pier ? "Place on open water next to a beach"
                                         : "Blocked site or insufficient credits");
                return;
            }
            scene.ghost = -1;
        } else if (mode == Repair || mode == Salvo || mode == Ultimate)
            ok = send({mode, 0, c});
        else {
            const bool append = SDL_GetModState() & KMOD_SHIFT;
            bool attackObject = (!explicitMode && (SDL_GetModState() & KMOD_CTRL)) ||
                                (explicitMode && mode == Sweep && !who);
            const int local = attackObject ? scene.pickLocal(g, x, y) : 0;
            std::vector<int> movers;
            int sent = 0, requested = 0;
            for (int id : selection()) {
                auto *u = g.find(id);
                if (!u || u->side != me())
                    continue;
                ++requested;
                if (local)
                    sent += send({AttackLocal, id, c, local});
                else if (target && target->side == me() && target->stats().seats && u->stats().infantry())
                    sent += send({Board, id, c, who});
                else if (target && target->side == me() && target->kind == Pad && u->kind == Jet)
                    sent += send({ReturnToBase, id, c, who});
                else if (target && !g.allied(me(), target->side))
                    sent += send({u->kind == Tech ? Capture : Attack, id, c, who});
                else if (u->building())
                    sent += send({Rally, id, c});
                else if (u->kind == Miner && g.map.tile[c] == Ore && f.sight[c])
                    sent += send({Harvest, id, c});
                else
                    movers.push_back(id);
            }
            bool full = append && std::any_of(movers.begin(), movers.end(), [&](int id) {
                            return g.find(id)->waypoints.size() >= WaypointLimit;
                        });
            auto orders = g.formation(me(), movers, c, mode == Sweep ? Sweep : Move, append, shape);
            for (auto &o : orders)
                sent += send(o);
            if (requested && sent < requested) {
                string reason = full             ? "Waypoint limit reached"
                                : movers.empty() ? "Order unavailable"
                                                 : "Route blocked or unit unavailable";
                note(to_string(sent) + " of " + to_string(requested) + " orders sent   /   " + reason);
                mode = -1;
                return;
            }
            if (!orders.empty()) {
                string count = to_string(orders.size());
                if (append)
                    note(count + (orders.size() == 1 ? " waypoint sent" : " waypoints sent"));
                else if (requested > 1 || orders.front().at != c)
                    note(count + (orders.size() == 1 ? " unit moving to a nearby position"
                                                     : " units moving into formation"));
                if (orders.size() == 1)
                    c = orders.front().at;
            }
            ok = sent > 0;
        }
        if (ok) {
            scene.signal = c;
            scene.signalTime = scene.time;
            sound.play(470);
        } else if (explicitMode || !selection().empty())
            note("Order unavailable here");
        mode = -1;
    }
    void movementFeedback(int previousTick) {
        if (previousTick >= g.tick)
            return;
        int failed = 0;
        for (auto &[id, unit] : g.units)
            if (unit.side == me() && unit.moveFailed > previousTick)
                ++failed;
        if (failed)
            note(to_string(failed) + (failed == 1 ? " unit" : " units") + " could not reach the waypoint");
    }
    void select(bool add) {
        auto &set = selection();
        if (!add)
            set.clear();
        if (fabsf(x - downX) + fabsf(y - downY) < 6) {
            auto e = g.find(scene.pick(g, x, y));
            if (e && e->side == me()) {
                if (add && set.count(e->id))
                    set.erase(e->id);
                else
                    set.insert(e->id);
            }
        } else
            for (auto &[id, e] : g.units)
                if (e.side == me() && !e.building() && !e.carrier) {
                    Point p = scene.cam.screen(scene.at(e));
                    if (p.x >= std::min(downX, x) && p.x <= std::max(downX, x) && p.y >= std::min(downY, y) &&
                        p.y <= std::max(downY, y))
                        set.insert(id);
                }
        if (!set.empty()) {
            sound.play(870);
            if (auto e = g.find(*set.begin())) {
                if (set.size() == 1 && e->building())
                    showProducer(*e);
                acknowledge(*e, -1, e->pos());
            }
        }
    }
    void key(SDL_Keycode k, SDL_Keymod mods) {
        if (choosingMap) {
            if (k == SDLK_ESCAPE)
                action(CloseMaps);
            return;
        }
        if (forecastOpen) {
            if (k == SDLK_ESCAPE || k == SDLK_RETURN)
                action(k == SDLK_ESCAPE ? SkyCancel : SkyApply);
            if (k == SDLK_LEFT || k == SDLK_RIGHT)
                action(HourStep, k == SDLK_LEFT ? -1 : 1);
            return;
        }
        if (updateOpen) {
            if (k == SDLK_ESCAPE && !installing())
                action(UpdateClose);
            return;
        }
        bool ctrl = mods & KMOD_CTRL;
        if (page == Options && keyCapture >= 0) {
            bindKey(k);
            return;
        }
        if (page == Film && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_SPACE)) {
            finishFilm();
            return;
        }
        if (page == Replay) {
            if (k == SDLK_ESCAPE) {
                browse();
                return;
            }
            if (replayKey(k, mods))
                return;
            if (k == SDLK_SPACE)
                action(PlayPause);
            if (k == SDLK_LEFT || k == SDLK_RIGHT)
                action(StepTape, k == SDLK_LEFT ? -10 : 10);
            if (k == SDLK_HOME)
                jumpReplay(0);
            if (k == SDLK_TAB)
                action(PlaybackRate);
        }
        if (page == Menu && briefing) {
            if (k == SDLK_DOWN || k == SDLK_RIGHT)
                action(SelectChapter, chapterChoice + 1);
            if (k == SDLK_UP || k == SDLK_LEFT)
                action(SelectChapter, chapterChoice - 1);
            if (k == SDLK_RETURN)
                action(Launch);
            if (k == SDLK_ESCAPE)
                action(Operation);
            return;
        }
        if (page == Game)
            k = shortcut(k);
        if (page == Game && commandKeyDown(k, mods))
            return;
        if (k == SDLK_F11) {
            action(ToggleFullscreen);
            settings();
            return;
        }
        if (k == SDLK_ESCAPE) {
            if (page == Game) {
                if (mapOpen || ordersOpen)
                    mapOpen = ordersOpen = false;
                else if (standings)
                    standings = false;
                else if (mode != -1 || scene.ghost >= 0 || dragging || facingDrag || wallDrag)
                    cancel();
                else
                    switchPage(Pause);
            } else if (page == Pause)
                action(Resume);
            else if (page != Menu)
                action(Back);
            return;
        }
        if (page == Studio) {
            if (k == SDLK_LEFT || k == SDLK_RIGHT)
                action(Browse, k == SDLK_LEFT ? -1 : 1);
            if (k == SDLK_BACKSPACE && !search.empty())
                search.pop_back();
            if (ctrl && k == SDLK_a)
                search.clear();
            if (k == SDLK_SPACE)
                action(AutoRotate);
            if (k == SDLK_RETURN)
                action(BrushModel);
            return;
        }
#ifdef TIDE_NATIVE
        if (page == Connect && internet) {
            if (k == SDLK_BACKSPACE && !invitation.empty()) invitation.pop_back();
            if (k == SDLK_a && ctrl) invitation.clear();
            if (k == SDLK_v && (ctrl || (mods & SDL_KMOD_GUI))) {
                if (char *s = SDL_GetClipboardText()) {
                    invitation.clear();
                    typeCode(s);
                    SDL_free(s);
                }
            }
            if (k == SDLK_RETURN) {
                if (invitation.empty()) action(OnlineRoom,3);
                else action(OnlinePrivate);
            }
            return;
        }
#endif
        if (page == Connect) {
            if (k == SDLK_BACKSPACE && !endpoint.empty())
                endpoint.pop_back();
            if (k == SDLK_RETURN)
                action(ConnectNow);
            if (k == SDLK_a && ctrl)
                endpoint.clear();
        }
        if ((page == Menu || page == Setup) && k == SDLK_RETURN)
            action(Play);
        if (page == Editor && ctrl && k == SDLK_z)
            action(Undo);
        if (page == Editor && ctrl && k == SDLK_s)
            action(SaveMap);
        if (!link && (page == Game || page == Pause) && (k == SDLK_F5 || k == SDLK_F9)) {
            action(k == SDLK_F5 ? SaveGame : Continue);
            return;
        }
        if (page != Game)
            return;
        if (watching())
            return;
        if (k == SDLK_F2)
            action(Standings);
        if (k == SDLK_u)
            action(UnitOrder, Unload);
        if (k == SDLK_d)
            action(UnitOrder, Deploy);
        if (k == SDLK_f)
            action(UnitOrder, Service);
        if (k == SDLK_HOME || k == SDLK_SPACE)
            home();
        if (k == SDLK_r)
            action(ShowRange);
        if (k == SDLK_a)
            action(OrderMode, Sweep);
        if (k == SDLK_x)
            action(OrderMode, Stop);
        if (k == SDLK_p)
            action(PauseGame);
        if (!link && (k == SDLK_z || k == SDLK_PAUSE))
            action(HoldGame);
        if (!link && (k == SDLK_MINUS || k == SDLK_EQUALS))
            action(GameSpeed, k == SDLK_EQUALS ? 1 : -1);
        if (k == SDLK_TAB)
            action(SelectTab, (tab + 1) % 3);
        if (k >= SDLK_1 && k <= SDLK_9) {
            int n = k - SDLK_0;
            if (ctrl) {
                groups[n] = selection();
                note("Group " + to_string(n) + " assigned");
            } else {
                selection().clear();
                for (int id : groups[n])
                    if (auto unit = g.find(id); unit && !unit->carrier && unit->side == me())
                        selection().insert(id);
                if (lastGroup == n && clock - lastGroupTime < .36f && !selection().empty()) {
                    auto p = scene.at(*g.find(*selection().begin()));
                    scene.cam.x = p.x;
                    scene.cam.y = p.y;
                }
                lastGroup = n;
                lastGroupTime = clock;
            }
        }
    }
    void event(SDL_Event e) {
        if (installing())
            return;
        if (e.type == SDL_QUIT || windowEvent(e, SDL_WINDOWEVENT_CLOSE)) {
            running = false;
            return;
        }
        if (windowEvent(e)) {
            if (windowEvent(e, SDL_WINDOWEVENT_SIZE_CHANGED))
                dimensions();
            if (windowEvent(e, SDL_WINDOWEVENT_FOCUS_LOST)) {
                cancel();
                if (page == Game && !link)
                    switchPage(Pause);
            }
        }
        if (e.type == SDL_KEYDOWN && !e.key.repeat)
            key(keyCode(e), modifiers(e));
        if (e.type == SDL_TEXTINPUT && page == Studio) {
            for (unsigned char ch : std::string(e.text.text))
                if (search.size() < 20 && (std::isalnum(ch) || ch == '_'))
                    search += char(std::toupper(ch));
            int result = studioIndex(search);
            if (result < 0)
                for (int j = 0; j < DesignCount; j++)
                    if (string(designs[j].id).find(search) == 0) {
                        result = j;
                        break;
                    }
            if (result >= 0)
                choose(result);
        }
        if (e.type == SDL_TEXTINPUT && page == Connect) {
#ifdef TIDE_NATIVE
            if (internet) {
                typeCode(e.text.text);
                return;
            }
#endif
            for (char ch : string(e.text.text))
                if (((ch >= '0' && ch <= '9') || ch == '.' || ch == ':') && endpoint.size() < 22)
                    endpoint += ch;
        }
        auto &cam = scene.cam;
        if (e.type == SDL_MOUSEMOTION) {
            x = e.motion.x * ratioX;
            y = e.motion.y * ratioY;
            if (slider >= 0 && page == Options)
                updateSlider();
            if (pan)
                followUnit = 0;
            if (pan)
                cam.pan(-e.motion.xrel * ratioX, -e.motion.yrel * ratioY);
            if (rotate) {
                cam.turn += e.motion.xrel * .008f;
                cam.tilt = std::clamp(cam.tilt + e.motion.yrel * .006f, .39f, 1.45f);
            }
            if (draw)
                applyTool();
            if (minidrag)
                minimap();
        }
        if (page == Game && mapOpen && e.type == SDL_MOUSEWHEEL)
            return;
        if (page == Game && !watching() && tab < 2 && e.type == SDL_MOUSEWHEEL && x >= w - sidebar &&
            e.wheel.y)
            action(SelectCategory, category[tab] + (e.wheel.y < 0 ? 1 : -1));
        if (page == Studio && e.type == SDL_MOUSEWHEEL)
            action(StudioScale, int(std::clamp(float(e.wheel.y), -3.f, 3.f)));
        if (e.type == SDL_MOUSEWHEEL && ((field() && x < w - sidebar) || page == Replay)) {
            float turns = std::clamp(float(e.wheel.y), -4.f, 4.f);
            if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
                turns = -turns;
            zoomX = x;
            zoomY = y;
            float amount = std::log(1.16f) * turns;
            if (scene.reduceMotion || page == Editor)
                zoomAt(amount);
            else {
                if (amount * zoomTail < 0)
                    zoomTail = 0;
                zoomAt(amount * .55f);
                zoomTail = std::clamp(zoomTail + amount * .45f, -.48f, .48f);
            }
        }
        if (e.type != SDL_MOUSEBUTTONDOWN && e.type != SDL_MOUSEBUTTONUP)
            return;
        x = e.button.x * ratioX;
        y = e.button.y * ratioY;
        int b = e.button.button;
        if (e.type == SDL_MOUSEBUTTONUP) {
            if (page == Game && facingDrag && b == (mode == Sweep ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT)) {
                finishFacing();
                return;
            }
            if (page == Game && b == SDL_BUTTON_LEFT && wallDrag) {
                finishLine();
                return;
            }
            if (b == SDL_BUTTON_MIDDLE)
                pan = rotate = false;
            if (b == SDL_BUTTON_LEFT) {
                if (dragging && page == Game)
                    select(SDL_GetModState() & KMOD_SHIFT);
                slider = -1;
                dragging = draw = minidrag = false;
            }
            return;
        }
        if (b == SDL_BUTTON_LEFT) {
            for (auto hit : buttons)
                if (hit.contains(x, y)) {
                    action(hit.action, hit.param);
                    return;
                }
        }
        if (updateOpen)
            return;
        if (page == Game && mapOpen) {
            clickMap(b);
            return;
        }
        if (page == Game && ordersOpen && orderPanelHit())
            return;
        if (page == Game && !watching() && unitCardHit())
            return;
        if ((page == Replay || watching()) && b == SDL_BUTTON_MIDDLE) {
            rotate = SDL_GetModState() & KMOD_CTRL;
            pan = !rotate;
            return;
        }
        if ((page == Replay || (page == Game && watching())) && b == SDL_BUTTON_LEFT) {
            followPicked();
            return;
        }
        if (page == Game && watching())
            return;
        if (page == Studio && b == SDL_BUTTON_MIDDLE) {
            rotate = true;
            spin = false;
            return;
        }
        if (page == Game && b == SDL_BUTTON_RIGHT && x >= w - sidebar) {
            for (auto hit : buttons)
                if (hit.contains(x, y) && hit.action == Buy) {
                    if (g.players[me()].item(hit.param).site() && g.players[me()].plan == hit.param)
                        action(UnitOrder, Scrap);
                    else if (!g.players[me()].item(hit.param).site()) {
                        const auto &p = g.players[me()];
                        int id = 0;
                        auto matches = [&](int key) { return p.item(key).slot == p.item(hit.param).slot; };
                        for (auto &[unit, factory] : g.units) {
                            if (factory.side != me() ||
                                std::none_of(factory.queue.begin(), factory.queue.end(), matches))
                                continue;
                            if (!id || selection().count(unit) || unit == productionFocus)
                                id = unit;
                            if (unit == productionFocus)
                                break;
                        }
                        if (id)
                            send({Cancel, id, 0, hit.param});
                    }
                    return;
                }
        }
        if (facingDrag || wallDrag) {
            if (b == SDL_BUTTON_RIGHT)
                cancel();
            return;
        }
        if (!field() || (standings && over(18, 18, 460, 88 + g.map.count * 36)))
            return;
        if (b == SDL_BUTTON_MIDDLE) {
            rotate = (SDL_GetModState() & KMOD_CTRL);
            pan = !rotate;
            return;
        }
        if (b == SDL_BUTTON_RIGHT && (scene.ghost != -1 || mode != -1)) {
            cancel();
            return;
        }
        if (x >= w - sidebar) {
            if (page == Game && x > w - sidebar + 14 && x < w - 14 && y >= 64 && y < 222 &&
                b == SDL_BUTTON_LEFT) {
                minidrag = true;
                minimap();
            }
            return;
        }
        if (page == Editor && b == SDL_BUTTON_LEFT) {
            draw = tool != TileCount + 2;
            if (history.size() >= 32)
                history.pop_front();
            history.push_back(draft);
            applyTool();
            return;
        }
        if (page != Game)
            return;
        if (b == SDL_BUTTON_LEFT) {
            if (mode == Sweep && beginFacing())
                return;
            if (scene.ghost >= 0 && g.players[me()].item(scene.ghost).role == Gun && valid(pointerCell())) {
                wallDrag = true;
                lineStart = pointerCell();
            } else if (mode >= 0 || scene.ghost >= 0)
                order(true);
            else {
                dragging = true;
                downX = x;
                downY = y;
            }
        } else if (b == SDL_BUTTON_RIGHT && !beginFacing())
            order(false);
    }
    void update(float dt) {
        clock += dt;
#ifdef TIDE_NATIVE
        if (page == Connect && internet)
            browser.poll(chartRenderer.base,clock);
#endif
        // Keep the UI clock running while local battlefield poses are frozen.
        // A connected match continues behind the options screen.
        if (link || (page != Pause && !(page == Options && previous == Pause) && page != Replay))
            scene.time += dt * (page == Game ? pace() : 1);
        if (link && (page != Finished || (link->lobby && !link->matchmaking && !watching()))) {
            int round = link->round;
            bool before = link->started;
            int lastTick = g.tick;
            link->poll(g);
            if (before && link->started && round == link->round)
                watchBattle();
            // Blend the last authoritative tick, without predicting remote orders.
            acc = lastTick == g.tick ? std::min(acc + dt, 1.f / Hz) : 0.f;
            if ((!before || round != link->round) && link->started) {
                World loaded = std::move(g);
                start(std::move(loaded), Game, link->side);
                if (watching()) {
                    selection().clear();
                    scene.reveal = showAll = true;
                    note("Spectating   /   Click a unit to follow");
                } else {
                    keepSeat(link->resumeCode());
                    note("Player " + to_string(me() + 1) + "    /    Team " +
                         to_string(g.map.teams[me()] + 1) + "    /    F2 for roster");
                }
            }
        }
        if (page == Studio) {
            scene.examine += dt;
            if (spin)
                scene.cam.turn += dt * .23f;
        }
        if (page == Archive || page == Menu || page == Setup || page == Connect || page == Waiting ||
            (page == Options && previous == Menu)) {
            scene.cam.side = 0;
            scene.cam.x = 9;
            scene.cam.y = 13.35;
            scene.cam.zoom = 1.24;
            scene.cam.turn = -.52f + (scene.reduceMotion ? 0 : .145f * sinf(clock * .15f));
            scene.cam.tilt = .76f;
            frameStage(0, 0);
        } else
            scene.cam.side = page == Replay || watching() ? 0 : sidebar;
        const bool wasFilm = page == Film;
        if (wasFilm)
            directScene(dt);
        if (page == Replay) {
            advanceReplay(dt);
            scene.time = (g.tick + scene.blend) / Hz;
            auto keys = SDL_GetKeyboardState(nullptr);
            scene.cam.turn += (keys[SDL_SCANCODE_E] - keys[SDL_SCANCODE_Q]) * dt * 1.3f;
        }
        updateCamera(dt);
        if (field() && !pan && !rotate && !dragging && !draw && !facingDrag && !wallDrag && !mapOpen &&
            !minidrag) {
            auto keys = SDL_GetKeyboardState(nullptr);
            bool edge = scroll && (SDL_GetWindowFlags(window) & SDL_WINDOW_MOUSE_FOCUS);
            int mx = (keys[SDL_SCANCODE_RIGHT] || (edge && x >= w - 2)) -
                     (keys[SDL_SCANCODE_LEFT] || (edge && x <= 1));
            int my = (keys[SDL_SCANCODE_DOWN] || (edge && y >= h - 2)) -
                     (keys[SDL_SCANCODE_UP] || (edge && y <= 1));
            float rate = (370 + speed * 220) * (keys[SDL_SCANCODE_LSHIFT] ? 2.f : 1.f);
            if (mx || my)
                followUnit = 0;
            if (mx && my)
                rate *= .70710678f;
            float ease = scene.reduceMotion ? 1.f : 1.f - expf(-dt * 16);
            velX += (mx * rate - velX) * ease;
            velY += (my * rate - velY) * ease;
            scene.cam.pan(velX * dt, velY * dt);
            scene.cam.turn += (keys[SDL_SCANCODE_E] - keys[SDL_SCANCODE_Q]) * dt * 1.53f;
        }
        if (page == Game && !link && !wasFilm) {
            acc += dt * pace();
            while (acc >= 1.f / Hz) {
                g.step();
                scene.follow(g);
                if (curtain < 0)
                    missionTick();
                watchBattle();
                acc -= 1.f / Hz;
                if ((g.winner >= 0 || mission.result >= 0) && curtain < 0) {
                    acc = 0;
                    break;
                }
            }
        }
        if (page == Game && !watching() && g.winner < 0)
            pumpLine();
        if (page == Game && mission.active()) {
            pumpRadio(dt);
            observeCoach(dt);
        }
        if (page != Replay)
            scene.blend = acc * Hz;
        scene.follow(g);
        for (auto i = selection().begin(); i != selection().end();) {
            if (!g.find(*i) || g.find(*i)->carrier || g.find(*i)->side != me())
                i = selection().erase(i);
            else
                ++i;
        }
        if ((page == Game || (link && link->started)) && (g.winner >= 0 || mission.result >= 0) &&
            page != Finished) {
            const bool first = curtain < 0;
            if (first) {
                if (link && !watching())
                    keepSeat({});
                finishTick = g.tick;
                if (!recordMatch())
                    note("Could not archive this match");
                completeChapter();
                sound.cue(mission.active() ? (mission.result == 0 ? S::Victory : S::Loss)
                                           : (g.won(me()) ? S::Victory : S::Loss),
                          S::Alerts, .88f);
                curtain = 0;
            }
            // Let the last shot land and the last line finish before the
            // picture changes. Skirmishes and network games end at once.
            curtain += first ? 0 : dt;
            held = false;
            bool talking = onAir >= 0 || !radioQueue.empty() || !mission.radio.empty();
            if (!mission.active() || curtain > 9 || (curtain > 2.4f && !talking)) {
                curtain = -1;
                clearRadio();
                if (mission.active() && mission.result == 0 && cinematics) {
                    aftermath = g;
                    beginFilm(true);
                } else
                    switchPage(Finished);
            }
        }
        sound.sync(g.tick < logbook.hotUntil && page == Game,
                   page == Pause || page == Options || page == Finished, coastMix(),
                   page == Game || page == Replay || page == Film,
                   page == Archive || page == Menu || page == Connect || page == Setup || page == Studio ||
                       page == Waiting || (page == Film && epilogue),
                   mission.chapter >= Campaign::CinderPass || g.players[me()].faction == Ember,
                   climateAt(g.map.environment, (g.tick + scene.blend) / Hz, scene.reduceFlash));
        scene.target = pointerCell();
        scene.hover = page == Game && (watching() || !unitCardHit()) && valid(scene.target)
                          ? scene.pick(g, x, y) : 0;
        scene.reveal =
            ((watching() && showAll) || page == Archive || page == Film || (page == Replay && showAll) ||
             page == Studio || page == Menu || page == Setup || page == Connect || page == Waiting ||
             page == Editor || (page == Options && previous == Menu));
    }
#include "hud.inc"
};

// Render one mission's scenes and some scripted play at 30 frames a second
// into reel.rgb, which may be a pipe. Prints when each radio line starts.
static void captureStory(GameApp &a, int chapter) {
    if (chapter < 0 || chapter >= Campaign::count)
        throw std::runtime_error("Unknown mission");
    auto file = std::fopen((a.profile / "reel.rgb").u8string().c_str(), "wb");
    if (!file)
        throw std::runtime_error("Could not open reel.rgb");
    std::vector<unsigned char> pixels(size_t(a.px) * a.py * 3);
    std::vector<double> times;
    a.captions = true;
    a.launchChapter(chapter, true);
    int frame = 0, spoken = -1, stage = 0;
    float quiet = 0;
    // Opening, up to a minute of play, then the closing scene.
    for (int battle = 0; frame < 30 * 240; ++frame) {
        auto start = SDL_GetPerformanceCounter();
        if (a.page == Game && a.curtain < 0) {
            if (++battle % 3 != 1)
                campaignOrders(a.g, a.mission);
            // Follow the squad the way a player would.
            std::vector<std::pair<float, Point>> lead;
            const Point goal = center(a.mission.target(a.g));
            for (auto &[id, u] : a.g.units)
                if (!u.side && !u.building() && u.stats().damage && !u.carrier) {
                    auto p = a.scene.at(u);
                    lead.push_back({hypotf(p.x - goal.x, p.y - goal.y), p});
                }
            std::sort(lead.begin(), lead.end(), [](auto &a, auto &b) { return a.first < b.first; });
            Point middle{};
            const int n = std::min<int>(5, lead.size());
            for (int j = 0; j < n; ++j)
                middle = middle + lead[j].second;
            if (n) {
                a.scene.cam.x += (middle.x / n - a.scene.cam.x) * .03f;
                a.scene.cam.y += (middle.y / n - a.scene.cam.y) * .03f;
            }
        }
        a.x = (a.w - a.sidebar) / 2; // Off the scrolling edges.
        a.y = a.h * .62f;
        a.update(1.f / 30);
        a.frame();
        glFinish();
        times.push_back(1000. * (SDL_GetPerformanceCounter() - start) / SDL_GetPerformanceFrequency());
        if (times.back() > 1000. / 60)
            std::cout << "SLOW " << frame << " page " << a.page << " tick " << a.g.tick << ' ' << times.back() << " ms\n";
        if (a.onAir != spoken) {
            spoken = a.onAir;
            if (spoken >= 0)
                std::cout << "LINE " << frame << ' ' << spoken << '\n';
        }
        glReadPixels(0, 0, a.px, a.py, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        std::fwrite(pixels.data(), 1, pixels.size(), file);
        presentFrame(a.window);
        if (a.page == Film && a.epilogue)
            stage = 1;
        if (a.page == Finished && (quiet += 1.f / 30) > 3)
            break;
    }
    std::fclose(file);
    auto slow = std::count_if(times.begin(), times.end(), [](double ms) { return ms > 1000. / 60; });
    std::sort(times.begin(), times.end());
    std::cout << "REEL " << frame << " frames, ending " << stage << ", median " << times[times.size() / 2]
              << " ms, p99 " << times[times.size() * 99 / 100] << " ms, worst " << times.back() << " ms, "
              << slow << " over 16.7 ms\n";
}
// A minute of traffic and maneuvers from a fixed camera, for judging how
// vehicles handle. Style 0 draws the plain simulation path for comparison.
static void captureMotion(GameApp &a, int style) {
    auto file = std::fopen((a.profile / "reel.rgb").u8string().c_str(), "wb");
    if (!file)
        throw std::runtime_error("Could not open reel.rgb");
    std::vector<unsigned char> pixels(size_t(a.px) * a.py * 3);
    auto m = Map::regional(4);
    m.landing = 1;
    int slots[] = {Tank, Heavy, Tank, Ranger, Miner, Tank, Scout, Scout, Heavy, Tech};
    std::vector<int> squad;
    a.start(World(m, 0, false, style != 0), Game);
    for (int i = 0; i < 10; ++i)
        squad.push_back(a.g.create(0, slots[i], cell(10 + i % 5, 14 + i / 5)));
    auto &cam = a.scene.cam;
    int frame = 0, seen = 0, ticks = 0;
    float fastest = 0, jolt = 0;
    std::map<int, float> last;
    for (; frame < 60 * 40; ++frame) {
        if (frame == 1200) {
            a.start(World(Map::regional(1), 0, false, style != 0), Game);
            squad.clear();
        }
        if (frame % 200 == 0) {
            // Sharp corners, reversals and a slope no single heading fits.
            static constexpr int to[][2] = {{18, 9}, {11, 16}, {16, 13}, {8, 12}, {17, 17}, {12, 9}};
            auto &t = to[frame / 200 % 6];
            for (int i = 0; i < int(squad.size()); ++i)
                if (a.g.find(squad[i]))
                    a.g.command(0, {Move, squad[i], cell(t[0] + i % 5 - 2, t[1] + i / 5)});
        }
        a.x = (a.w - a.sidebar) / 2;
        a.y = a.h * .9f;
        a.update(1.f / 60);
        a.scene.reveal = true;
        // The second half watches rush hour in Port Calder.
        cam.x = frame < 1200 ? 14 : 22;
        cam.y = frame < 1200 ? 13 : 14;
        cam.zoom = frame < 1200 ? 1.25f : 1.1f;
        cam.turn = -.35f;
        if (a.g.tick != seen) {
            seen = a.g.tick;
            for (int id : squad) {
                auto e = a.g.find(id);
                auto s = e ? a.scene.glide(*e) : nullptr;
                if (!s || e->stats().infantry())
                    continue;
                if (ticks++ > int(squad.size())) {
                    fastest = std::max(fastest, fabsf(s->spin));
                    jolt = std::max(jolt, fabsf(s->spin - last[id]));
                }
                last[id] = s->spin;
            }
        }
        if (!style)
            a.scene.glides.clear();
        a.frame();
        glReadPixels(0, 0, a.px, a.py, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        std::fwrite(pixels.data(), 1, pixels.size(), file);
        presentFrame(a.window);
    }
    std::fclose(file);
    std::cout << "HANDLING fastest " << fastest * 180 / Pi << " degrees/s, largest change " << jolt * 180 / Pi
              << " degrees/s in a tick\n";
}
static void grab(const GameApp &a, const fs::path &file) {
#ifdef TIDE_NATIVE
    auto b = SDL_CreateSurface(a.px, a.py, SDL_PIXELFORMAT_RGB24);
#else
    auto b = SDL_CreateRGBSurfaceWithFormat(0, a.px, a.py, 24, SDL_PIXELFORMAT_RGB24);
#endif
    if (!b)
        throw std::runtime_error(SDL_GetError());
    glReadPixels(0, 0, a.px, a.py, GL_RGB, GL_UNSIGNED_BYTE, b->pixels);
    auto first = static_cast<unsigned char *>(b->pixels);
    if (std::none_of(first, first + b->pitch * b->h, [](auto value) { return value > 32; })) {
        SDL_FreeSurface(b);
        throw std::runtime_error("Empty frame captured: " + file.u8string());
    }
    for (int y = 0; y < a.py / 2; y++) {
        auto p = (unsigned char *)b->pixels + y * b->pitch;
        std::swap_ranges(p, p + b->pitch, (unsigned char *)b->pixels + (a.py - 1 - y) * b->pitch);
    }
#ifdef TIDE_NATIVE
    if (!SDL_SaveBMP(b, file.u8string().c_str()))
#else
    if (SDL_SaveBMP(b, file.u8string().c_str()))
#endif
        throw std::runtime_error(SDL_GetError());
    SDL_FreeSurface(b);
}
// Use a fresh default server for the complete duel, or --ticks 60 for
// a team session. Each side records the same server-verified final state.
void networkSmoke(GameApp &a, const string &address, bool teams) {
    a.action(Multiplayer);
    a.endpoint = address;
    a.action(ConnectNow);
    auto &g = a.g;
    int last = -1;
    bool ordered = false;
    Uint32 began = SDL_GetTicks();
    while (SDL_GetTicks() - began < 180000) {
        SDL_PumpEvents();
        a.update(.002f);
        if (a.page == Finished || (teams && a.page == Game && g.tick >= 60)) {
            if (teams) {
                std::array<int, MaxPlayers> orders{};
                for (const auto &e : g.journal)
                    ++orders[e.side];
                for (int i = 0; i < g.map.count; ++i)
                    if (orders[i] != (g.botLevel(i) ? 0 : 2))
                        throw std::runtime_error("Unexpected orders for seat " + to_string(i + 1));
            }
            a.frame();
            grab(a, a.profile / "online.bmp");
            if ((teams ? g.tick != 60 : !g.won(0)) || glGetError() != GL_NO_ERROR)
                throw std::runtime_error("Unexpected multiplayer outcome");
            string result =
                "FINAL " + to_string(g.tick) + " " + to_string(g.hash()) + " " + to_string(g.journal.size());
            if (!storeFile(a.profile / "net-result.txt", result + "\n"))
                throw std::runtime_error("Cannot record final state");
            std::cout << result << std::endl;
            return;
        }
        if (a.page == Game && last != g.tick / 10) {
            last = g.tick / 10;
            int home = g.map.home[a.me()];
            if (teams) {
                if (!ordered) {
                    if (g.map.landing)
                        a.send({Deploy, g.closest(a.me(), Rig, home)});
                    else
                        a.send({Train, g.closest(a.me(), Camp, home), 0, Scout});
                    a.send({Stop, g.closest(a.me(), Tank, home)});
                    a.key(SDLK_F2, KMOD_NONE);
                    ordered = true;
                }
                a.frame();
                presentFrame(a.window);
                continue;
            }
            if (g.map.landing) {
                for (auto order : expeditionOrders(g, a.me()))
                    a.send(order);
                if (last % 2 == 0) {
                    a.frame();
                    presentFrame(a.window);
                }
                continue;
            }
            if (!ordered) {
                if (!a.me())
                    a.send({Build, 0, cell(18, 11), Pad});
                a.send({Train, g.closest(a.me(), Camp, home), 0, Scout});
                ordered = true;
            }
            if (!a.me()) {
                int pad = g.closest(0, Pad, home);
                if (pad && g.players[0].money >= spec[Jet].cost && g.find(pad)->queue.empty())
                    a.send({Train, pad, 0, Jet});
                int target = g.map.home[1];
                bool spotted = g.players[0].sight[target] == 2;
                if (g.tick >= 780) {
                    if (spotted) {
                        if (!g.players[0].boost)
                            a.send({Boost});
                        if (!g.players[0].salvo)
                            a.send({Salvo, 0, target});
                    }
                    for (auto &[id, u] : g.units)
                        if (u.kind == Jet && u.side == 0 && u.mode != Attack) {
                            if (spotted)
                                a.send({Attack, id, 0, g.closest(1, Hub, target)});
                            else if (u.mode != Move)
                                a.send({Move, id, cell(50 + id % 3, 11 + id % 3)});
                        }
                }
            }
            if (last % 2 == 0) {
                a.frame();
                presentFrame(a.window);
            }
        }
        SDL_Delay(2);
    }
    throw std::runtime_error("Multiplayer match timed out");
}
// Keep visuals independent from the authoritative exit tile and death tick.
static void checkMotion(GameApp &a) {
    World g(Map::coast(), 0);
    g.units.clear();
    g.map.amount.fill(0);
    g.map.tile.fill(Grass);
    g.players[0].sight.fill(2);
    Scene &scene = a.scene;
    scene.clearPoses();
    scene.build(g.map);
    scene.reveal = false;
    scene.me = 0;
    scene.quality = 2;
    scene.cam.side = 0;
    scene.cam.x = 32.5f;
    scene.cam.y = 22.5f;
    scene.cam.zoom = 1.7f;
    scene.cam.tilt = .83f;
    int exit = cell(32, 23), id = g.create(0, Tank, exit);
    auto &unit = g.units.at(id);
    unit.release = {0, cell(32, 21), exit};
    float prev = 22;
    for (int i : {0, 5, 10, 13}) {
        g.tick = i;
        scene.blend = 0;
        scene.time = i / float(Hz);
        scene.cam.turn = -.8f + i * .12f;
        auto hash = g.hash();
        scene.render(g);
        auto p = scene.at(unit);
        auto q = scene.cam.screen(p);
        if (p.y <= prev || p.y > 23.5f || (i == 13 && p.y != 23.5f) || scene.pick(g, q.x, q.y) != id ||
            g.hash() != hash || unit.pos() != exit)
            throw std::runtime_error("Production exit drifted from model, picking or simulation");
        prev = p.y;
    }
    g.units.clear();
    int site = cell(32, 22);
    auto slot = g.players[0].item(Mill).slot;
    g.effects.push_back({32 * U + U / 2, 22 * U + U / 2, 12, 5, slot, 0, U, 0, 0});
    scene.render(g);
    const auto first = scene.actors.v;
    if (first.empty())
        throw std::runtime_error("No debris in the shadow pass");
    scene.cam.turn += .91f;
    scene.cam.zoom = 2.32f;
    scene.render(g);
    if (first.size() != scene.actors.v.size())
        throw std::runtime_error("Debris changed on camera turn");
    for (size_t i = 0; i < first.size(); ++i) {
        auto d = first[i].p - scene.actors.v[i].p;
        if (d.x || d.y || d.z)
            throw std::runtime_error("Debris moved with camera");
    }
    g.players[0].sight[site] = 1;
    scene.render(g);
    if (!scene.actors.v.empty() || !scene.lights.v.empty())
        throw std::runtime_error("Hidden blast leaked through fog");
    g.players[0].sight[site] = 2;
    g.winner = 0;
    scene.render(g);
    scene.time += 4;
    scene.render(g);
    if (!scene.actors.v.empty() || !scene.lights.v.empty() || glGetError())
        throw std::runtime_error("Frozen end-of-match particles");
    std::cout << "PASS rollout, picking, debris, camera orbit, fog and final blast cleanup\n";
#include "../tests/aftermath.inc"
}
// Sample the light spilling onto a road beyond the blast sprite. Test
// visibility independently of the actor and particle drawing paths.
static void checkLighting(GameApp &a) {
    World probe(Map::coast(), 0);
    probe.units.clear();
    probe.map.tile.fill(Road);
    probe.map.amount.fill(0);
    probe.map.placements.clear();
    probe.players[0].sight.fill(2);
    Scene &scene = a.scene;
    scene.build(probe.map);
    scene.me = 0;
    scene.reveal = false;
    scene.cam.x = 32.5f;
    scene.cam.y = 22.5f;
    scene.cam.zoom = 1.5f;
    scene.cam.tilt = 1.f;
    scene.cam.turn = 0;
    scene.cam.side = 0;
    scene.blend = 0;
    scene.time = 13;
    scene.quality = 2;
    auto sample = [&]() {
        scene.render(probe);
        unsigned char rgba[8 * 8 * 4];
        glReadPixels(a.px / 2 - 4, a.py / 2 - 4, 8, 8, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        int red = 0;
        for (unsigned i = 0; i < sizeof(rgba); i += 4)
            red += rgba[i];
        return red / 64;
    };
    int before = sample();
    int emitter = cell(29, 22);
    probe.effects.push_back({29 * U + U / 2, 22 * U + U / 2, 0, 5});
    int lit = sample();
    probe.players[0].sight[emitter] = 1;
    int hidden = sample();
    probe.effects.clear();
    int after = sample();
    if (glGetError() || before < 10 || lit - before < 12 || std::abs(hidden - after) > 1 ||
        std::abs(before - after) > 1)
        throw std::runtime_error("Lighting check failed at receiver: " + to_string(before) + "/" +
                                 to_string(lit) + "/" + to_string(hidden) + "/" + to_string(after));
    std::cout << "PASS presets, impact light, fog visibility and reset (" << before << "/" << lit << "/"
              << hidden << "/" << after << ")\n";
}
void smoke(GameApp &a, bool teams, bool harbor, bool campaign) {
    auto check = [](bool ok, const char *label) {
        if (!ok)
            throw std::runtime_error(string("Failed UI check: ") + label);
    };
    auto render = [&](string name = "") {
        a.update(.015);
        a.frame();
        if (!name.empty())
            grab(a, a.profile / (name + ".bmp"));
        check(glGetError() == GL_NO_ERROR, "Frame rendering");
        presentFrame(a.window);
    };
    auto button = [&](Point q, int b = SDL_BUTTON_LEFT, bool up = true) {
        SDL_Event e{};
        e.type = SDL_MOUSEBUTTONDOWN;
        e.button.button = b;
        e.button.x = lroundf(q.x / a.ratioX);
        e.button.y = lroundf(q.y / a.ratioY);
        a.event(e);
        if (up) {
            e.type = SDL_MOUSEBUTTONUP;
            a.event(e);
        }
    };
    auto hit = [&](int code, int value = 0) {
        for (auto u : a.buttons)
            if (u.action == code && u.param == value) {
                button({u.x + u.w / 2, u.y + u.h / 2});
                return;
            }
        check(false, "Missing button");
    };
    a.x = 40;
    a.y = 200;
    render("menu");
#ifdef TIDE_NATIVE
    if (SDL_getenv("TIDELINE_TEST_ONLINE")) {
        hit(Multiplayer);
        render();
        for (int n = 0; n < 700 && a.browser.latency == -1; ++n) {
            SDL_Delay(10);
            a.update(.01f);
        }
        render("rooms");
        check(a.browser.latency >= 0, "Live public rooms");
        hit(NetTab);
        render("direct");
        hit(NetTab);
        render();
        hit(OnlineRoom, 4);
        for (int n = 0; n < 800 && a.link && !a.link->hasPreview; ++n) {
            SDL_Delay(10);
            a.update(.01f);
        }
        check(a.link && a.link->hasPreview && a.link->room().size() == 10, "Invite room");
        render("invitation");
        hit(Back);
        render();
        std::cout << "PASS integrated rooms, LAN and private invitation" << std::endl;
        return;
    }
#endif
    if (!teams && !campaign && !harbor) {
        int opponent = 1 - a.seat, original = a.setup.bots[opponent];
        for (int n = 0; n < 5 && a.setup.bots[opponent] != Beginner; ++n)
            hit(AiSelect, opponent);
        check(a.setup.bots[opponent] == Beginner, "Beginner available from main menu");
        render("beginner");
        for (int n = 0; n < 5 && a.setup.bots[opponent] != original; ++n)
            hit(AiSelect, opponent);
        check(a.setup.bots[opponent] == original, "AI menu round trip");
#include "../tests/forecast_ui.inc"
        hit(UpdateMenu);
        render("updates");
        check(a.updateOpen && a.autoUpdates, "Update panel opens");
        a.key(SDLK_RETURN, KMOD_NONE);
        check(a.page == Menu && a.updateOpen, "Update panel blocks skirmish shortcuts");
        hit(UpdateToggle);
        render();
        check(!a.autoUpdates, "Automatic checks can be disabled");
        hit(UpdateToggle);
        a.key(SDLK_ESCAPE, KMOD_NONE);
        render();
        check(!a.updateOpen && a.autoUpdates, "Close updates without starting a match");
        int initial = a.setup.crews[a.seat];
        for (int i = 1; i <= FactionCount; i++) {
            hit(Scheme, a.seat);
            render();
            check(a.page == Menu && a.setup.crews[a.seat] == (initial + i) % FactionCount,
                  "Hangar fleet preview");
            for (auto u : a.buttons)
                check(u.x >= 0 && u.y >= 0 && u.x + u.w <= a.w && u.y + u.h <= a.h, "Menu targets on screen");
        }
        a.x = 40;
        a.y = 200;
    }
    if (campaign) {
        const auto all = (1 << Campaign::count) - 1;
        uint64_t finale = 0;
        hit(Settings);
        render();
        hit(ToggleMotion);
        hit(SubtitleSize, 1);
        check(a.scene.reduceMotion && a.largeCaptions, "Accessibility toggles");
        hit(Back);
        render();
        hit(Operation);
        render("campaign");
        check(a.unlocked(0) && !a.unlocked(1), "Future chapters locked");
        hit(TogglePace);
        render("relaxed");
        check(a.relaxedPace, "Relaxed pace");
        hit(TogglePace);
        render();
        auto watchFilm = [&](const string &name) {
            const auto &reel = a.reel();
            for (int j = 0; j < int(reel.size()); j++) {
                check(a.page == Film && a.shotIndex == j, "Cinematic timeline");
                auto position = a.scene.cam;
                a.update(.05f);
                if (a.scene.reduceMotion && a.shotIndex == j) {
                    auto held = a.scene.cam;
                    a.update(.05f);
                    check(held.x == a.scene.cam.x && held.y == a.scene.cam.y, "Reduced motion hold");
                } else
                    check(position.w == a.scene.cam.w, "Film camera");
                while (a.page == Film && a.shotIndex == j && a.shotAge < a.shotDuration * .55f)
                    a.update(.05f);
                check(a.onAir == a.reel()[j].line, "Line on air");
                render(name + "-" + to_string(j + 1));
                while (a.page == Film && a.shotIndex == j)
                    a.update(.05f);
                if (a.page != Film)
                    break;
            }
        };
        for (int i = 0; i < Campaign::count; i++) {
            check(a.unlocked(i) && a.briefing, "Campaign path");
            hit(SelectChapter, i);
            render("chapter" + to_string(i + 1));
            hit(Launch);
            watchFilm("intro" + to_string(i + 1));
            check(a.page == Game && a.g.tick == 0 && !a.scene.reveal, "No gameplay before handoff");
            check(a.g.start.encode() == Campaign::map(i).encode(), "Cutscene leaked into the mission");
            if (!i)
                a.action(ToggleMotion);
            finale = 0;
            int stage = -1;
            while (a.page == Game && a.g.tick <= 600 * Hz) {
                if (a.g.tick == 17 * Hz) {
                    auto before = a.g.hash();
                    int step = a.mission.stage, since = a.mission.since;
                    check(a.resumeData(a.sessionState()) && a.mission.chapter == i && a.g.hash() == before &&
                              a.mission.stage == step && a.mission.since == since,
                          "Resume chapter");
                }
                campaignOrders(a.g, a.mission);
                a.update(1.f / Hz);
                if (a.mission.stage != stage || a.g.tick % (60 * Hz) == 0) {
                    stage = a.mission.stage;
                    render("play" + to_string(i + 1) + "-" + to_string(stage));
                }
                if (a.mission.result >= 0 && !finale) {
                    finale = a.g.hash();
                    check(a.curtain >= 0 && a.bestTimes[i] == a.g.tick, "Win chapter");
                    render("won" + to_string(i + 1));
                }
            }
            check(a.page == Film && a.epilogue && a.mission.result == 0, "Closing scene");
            watchFilm("outro" + to_string(i + 1));
            check(a.page == Finished && a.g.start.encode() == Campaign::map(i).encode(), "Debrief battlefield");
            render("result" + to_string(i + 1));
            if (i + 1 < Campaign::count) {
                hit(NextChapter, i + 1);
                render();
            }
        }
        auto times = a.bestTimes;
        a.cleared = 0;
        a.bestTimes.fill(0);
        a.readCareer();
        check(a.cleared == all && times == a.bestTimes, "Persistent chapter progress");
        a.menu();
        render("completed");
        hit(Library);
        render("archive");
        check(a.archive.size() == Campaign::count, "All automatic recordings");
        hit(Watch, 0);
        check(a.page == Replay, "Replay browser");
        render("replay");
        hit(PlayPause);
        hit(WatchFog);
        hit(PlaybackRate);
        check(!a.playing && a.showAll && a.playSpeed == 2, "Replay controls");
        auto seek = [&](int tick) {
            a.jumpReplay(tick);
            for (int n = 0; n <= a.tape.end / 180 + 1 && a.seekTick >= 0; n++)
                a.update(0);
            check(a.seekTick < 0 && a.g.tick == tick, "Bounded replay seeking");
        };
        seek(a.tape.end);
        check(a.g.hash() == finale, "Finale replay hash");
        seek(10 * Hz);
        float pausedAt = a.scene.time;
        a.update(.25f);
        check(a.scene.time == pausedAt && a.g.tick == 10 * Hz, "Paused replay pose clock");
        render("rewind");
        a.key(SDLK_SPACE, KMOD_NONE);
        a.update(.5f);
        check(a.g.tick == 11 * Hz && a.scene.time == 11.f, "Double speed playback and poses");
        a.key(SDLK_ESCAPE, KMOD_NONE);
        check(a.page == Archive, "Exit replay");
        std::cout << "PASS seven missions, cinematics, checkpoints, progression, archive and playback hash "
                  << finale << "\n";
        return;
    }
    if (harbor) {
        hit(Settings);
        render("settings");
        hit(Adjust, Sound::Music);
        check(std::abs(a.sound.levels[Sound::Music] - 50) <= 1 && a.slider < 0, "Volume control");
        hit(Bind, 7);
        a.key(SDLK_b, KMOD_NONE);
        check(a.shortcut(SDLK_b) == SDLK_j && !a.shortcut(SDLK_j), "Alert key change");
        hit(SetSubtitles, 0);
        hit(ToggleAudio);
        render();
        hit(Back);
        check(!a.captions && !a.sound.on && !load(a.profile / "settings.cfg").empty(), "Settings persisted");
        // Start each check with an empty font cache so only this frame's text can match.
        auto draws = [&](const string &line) {
            a.ui.clear();
            render();
            return std::any_of(a.ui.cache.begin(), a.ui.cache.end(), [&](const auto &entry) {
                return entry.first.substr(entry.first.find('|') + 1) == line;
            });
        };
        render();
        hit(Operation);
        render("campaign");
        a.cleared = 3;
        render();
        hit(SelectChapter, Campaign::HarborWatch);
        render("briefing");
        a.key(SDLK_RETURN, KMOD_NONE);
        check(a.page == Film, "Mission introduction");
        for (int n = 0; n < 60; ++n)
            a.update(.05f);
        const string dialogue = script::lines[a.onAir].text;
        check(!draws(dialogue), "Muted cinematic with subtitles off");
        a.action(SetSubtitles, 1);
        check(draws(dialogue), "Muted cinematic with subtitles on");
        render("cinema");
        a.key(SDLK_SPACE, KMOD_NONE);
        check(a.page == Game && a.mission.active(), "Launch Harbor Watch");
        a.logbook.subtitle = "Radio subtitle test";
        a.logbook.until = a.g.tick + 20;
        a.action(SetSubtitles, 0);
        check(!draws("Radio subtitle test"), "Muted radio with subtitles off");
        a.action(SetSubtitles, 1);
        check(draws("Radio subtitle test"), "Muted radio with subtitles on");
        a.logbook.until = 0;
        render("harbor");
        a.key(SDLK_ESCAPE, KMOD_NONE);
        render("pause");
        auto hash = a.g.hash();
        a.key(SDLK_F5, KMOD_NONE);
        check(a.page == Pause && !load(a.slotPath(0)).empty(), "Paused save");
        auto frozen = a.scene.time;
        a.update(.25f);
        check(a.scene.time == frozen, "Paused field pose clock");
        hit(Resume);
        a.update(.55f);
        a.key(SDLK_F5, KMOD_NONE);
        std::ofstream(a.slotPath(0)) << "damaged";
        a.key(SDLK_ESCAPE, KMOD_NONE);
        a.key(SDLK_F9, KMOD_NONE);
        check(a.g.hash() == hash && a.mission.active() && a.page == Game, "Backup recovery");
        check(load(a.slotPath(0)) == load(a.slotPath(0).string() + ".bak"), "Primary repair");
        a.scene.cam.x = 39;
        a.scene.cam.y = 22;
        bool alerted = false;
        while (a.page == Game && a.g.tick < 400 * Hz) {
            a.update(1.f / Hz);
            if (!alerted && a.page == Game && !a.logbook.feed.empty() &&
                a.logbook.feed.front().priority >= 2) {
                int dest = a.logbook.feed.front().at;
                a.key(SDLK_b, KMOD_NONE);
                check(a.scene.signal == dest, "Muted alert jump");
                alerted = true;
                render("raid");
            }
        }
        check(alerted && a.page == Finished && a.mission.result == 1, "Defeat with muted alerts");
        check(a.incomingFrom(cell(8, 13), cell(3, 13)) == "From east" &&
                  a.incomingFrom(cell(42, 35), cell(45, 38)) == "From northwest" &&
                  a.incomingFrom(-1, cell(2, 2)) == "No sighting" && a.logbook.lastShotTick > 0,
              "Observed fire bearing");
        render("debrief");
        hit(Retry);
        check(a.page == Game && a.g.tick == 90 * Hz && a.mission.active() && a.mission.result < 0,
              "Retry latest checkpoint");
        // Orders can be given while time is held, and speed never skips a tick.
        a.action(HoldGame);
        auto still = a.g.tick;
        for (int n = 0; n < 20; ++n)
            a.update(.05f);
        check(a.g.tick == still && a.held, "Held time");
        a.action(HoldGame);
        a.action(GameSpeed, 1);
        a.action(GameSpeed, 1);
        for (int n = 0; n < 20; ++n)
            a.update(.05f);
        check(std::abs(a.g.tick - still - 2 * Hz) <= 1, "Double speed");
        a.action(GameSpeed, -1);
        a.action(GameSpeed, -1);
        a.action(ToggleAudio);
        a.update(0);
        if (a.sound.dev)
            check(a.sound.loaded == Sound::Click, "Game sample bank");
        // Start over with working sound, then win from an autosave.
        a.launchChapter(Campaign::HarborWatch, false);
        a.cinematics = false;
        bool heardBattery = false, heardVoice = false;
        while (a.page == Game && a.g.tick <= 500 * Hz) {
            campaignOrders(a.g, a.mission);
            a.update(1.f / Hz);
            heardVoice |= a.onAir == script::HarborQuiet;
            for (auto &line : a.logbook.feed)
                heardBattery |= line.label.find("headland battery") != string::npos;
            if (a.g.tick == 90 * Hz) {
                auto before = a.g.hash();
                int stage = a.mission.stage, flags = a.mission.flags;
                a.restoreSlot(4);
                check(a.g.hash() == before && a.mission.active() && a.mission.stage == stage &&
                          a.mission.flags == flags,
                      "Mission autosave");
            }
        }
        check(heardBattery && heardVoice && a.mission.result == 0 && a.page == Finished, "Harbor victory");
        render("victory");
        std::cout << "PASS mixer settings, key swap, muted alerts, backup recovery, checkpoint retry, "
                     "battery, convoy and victory at tick "
                  << a.finishTick << std::endl;
        return;
    }
    if (teams) {
        hit(Players);
        render();
        check(a.page == Setup && a.setup.count == 2, "team setup");
        hit(Team, 1);
        render();
        a.key(SDLK_RETURN, KMOD_NONE);
        check(!a.hasRival() && a.page == Setup, "single team refused");
        render();
        hit(TeamPreset, 0);
        for (int i = 3; i <= MaxPlayers; ++i) {
            hit(SeatCount, i);
            render();
            check(a.setup.count == i && a.setup.playable(), "Crosswind seat count");
        }
        hit(Reroll);
        hit(TeamPreset, 1);
        hit(ChooseSeat, 6);
        hit(StartMode);
        render();
        hit(Scheme, 6);
        for (int i = 0; i < MaxPlayers; ++i) {
            if (i == a.seat)
                continue;
            for (int j = 0; j < i % 3; ++j)
                hit(AiSelect, i);
            for (int j = 0; j < i % 4; ++j)
                hit(Style, i);
        }
        a.clock += 3;
        a.x = a.y = 10;
        render("setup");
        hit(Play);
        render();
        auto &g = a.g;
        check(a.me() == 6 && g.botLevel(6) == 0 && g.botLevel(2) == 3 && g.map.personalities[3] == 3 &&
                  g.players[6].faction == g.players[7].faction && g.allied(6, 7) && !g.allied(6, 3),
              "mirrored fleet, difficulty and alliances");
        int tank = g.closest(6, Tank, g.map.home[6]), ally = g.closest(7, Hub, g.map.home[7]);
        check(tank && ally && g.visible(6, *g.find(ally)), "shared sight");
        a.selection() = {tank};
        a.key(SDLK_F2, KMOD_NONE);
        render("teams");
        hit(Visit, 7);
        render();
        auto p = a.scene.cam.screen(a.scene.at(*g.find(ally)));
        button(p, SDL_BUTTON_RIGHT);
        check(g.find(tank)->mode == Move && !g.find(tank)->focus &&
                  dist2(g.find(tank)->moveTo, g.map.home[7]) <= 8,
              "allied click");
        button(p);
        check(a.selection().empty(), "cannot control ally");
        a.home();
        hit(SelectTab, 1);
        render();
        hit(SelectCategory, 1);
        render();
        for (auto u : a.buttons)
            if (u.action == Buy && u.param == Tank) {
                a.x = u.x + 20;
                a.y = u.y + 20;
            }
        render("counters");
        for (int i = 0; i < 320; ++i)
            g.step();
        a.x = a.y = 8;
        a.scene.cam.zoom = .42;
        a.scene.cam.x = 31;
        a.scene.cam.y = 27;
        a.scene.cam.turn = 0;
        a.scene.cam.tilt = 1.16;
        render("basin");
        hit(PauseGame);
        render();
        hit(SaveGame);
        auto hash = g.hash();
        hit(QuitMatch);
        render();
        hit(Continue);
        check(g.hash() == hash && a.me() == 6, "multi-seat save and restore");
        render();
        std::cout << "PASS 2–8 players, team presets, fleet mirror, AI settings, allied vision, "
                     "input and reloaded seat at tick "
                  << g.tick << " hash " << hash << std::endl;
        return;
    }
    hit(Browser);
    render();
    check(a.page == Studio, "studio");
    hit(Colorway, 1);
    a.scene.cam.turn = .56f;
    render("apoc");
    a.choose(studioIndex("E1"));
    a.scene.cam.turn = -.12f;
    hit(Gesture, 7);
    render("scout");
    a.choose(studioIndex("YACNST"));
    hit(Colorway, 2);
    a.scene.cam.turn = -.45f;
    render("veil");
    a.choose(studioIndex("ADOG"));
    hit(Colorway, 0);
    hit(Gesture, 1);
    render("hound");
    hit(Back);
    render();
    hit(MapSelect);
    render("maps");
    hit(PickMap, Breakwater);
    render();
    hit(Play);
    render("bay");
    check(a.g.map.home[0] == Map::breakwater().home[0] && a.g.map.home[1] == Map::breakwater().home[1],
          "Breakwater start");
    hit(SelectTab, 1);
    render();
    hit(SelectCategory, 1);
    render("roster");
    check(a.category[1] == 1, "Vehicle category");
    a.menu();
    render();
    hit(MapSelect);
    render();
    hit(PickMap, a.customValid ? Custom : Glasswater);
    render();
    hit(Play);
    render("landing");
    check(a.selection().size() == 1 && a.g.find(*a.selection().begin())->kind == Rig, "mobile HQ");
    hit(UnitOrder, Deploy);
    const int radioLevel = a.sound.levels[Sound::Radio];
    a.sound.levels[Sound::Radio] = 0;
    auto stepAndListen = [&](int ticks) {
        while (ticks--) {
            a.g.step();
            a.watchBattle();
        }
    };
    stepAndListen(14);
    render("deploy");
    stepAndListen(42);
    check(a.logbook.subtitle == "Construction complete.", "HQ deployment cue");
    a.logbook.subtitle.clear();
    render();
    hit(Buy, Reactor);
    check(a.g.players[0].plan == Reactor, "construction order");
    stepAndListen(89);
    check(a.logbook.subtitle == "Construction complete.", "construction ready for placement");
    const int announced = a.logbook.lastRadio;
    render("ready");
    hit(Buy, Reactor);
    check(a.scene.ghost == Reactor, "ready placement");
    int testSite = cell(8, 13);
    button(a.scene.cam.screen(center(testSite)));
    check(a.g.walls[testSite] > 0 && a.g.players[0].plan < 0, "funded placement");
    stepAndListen(32);
    check(a.logbook.lastRadio == announced, "duplicate construction cue after placement");
    a.sound.levels[Sound::Radio] = radioLevel;
    check(a.g.find(a.g.walls[testSite])->ready(), "new structure complete");
    a.menu();
    render();
    hit(StartMode);
    render();
    hit(Settings);
    render();
    hit(ToggleScroll);
    int initialQuality = a.scene.quality;
    for (int i = 1; i <= 4; ++i) {
        hit(ToggleDetail);
        check(a.scene.quality == (initialQuality + i) % 4, "graphics preset");
        render(i == 1 ? "lighting-settings" : "");
    }
    hit(Back);
    render();
    check(fs::is_regular_file(a.profile / "settings.cfg"), "preferences");
    hit(Workshop);
    render();
    hit(Browser);
    render();
    a.choose(studioIndex("MTNK"));
    hit(BrushModel);
    render();
    int inserted = cell(28, 16);
    check(a.draft.canPlace(inserted, {100, 0}), "unit site");
    button(a.scene.cam.screen(center(inserted)));
    check(a.draft.placements.count(inserted) && a.draft.placements.at(inserted).slot == 100, "placed mesh");
    hit(SaveMap);
    check(a.customValid, "save model");
    hit(LoadMap);
    render();
    check(a.draft.placements.count(inserted), "reload placed mesh");
    hit(TestMap);
    render();
    check(a.g.find(a.g.nextId - 1)->skin == 100, "live custom vehicle");
    a.menu();
    render();
    hit(Workshop);
    render();
    hit(ResetMap);
    render();
    int spot = cell(23, 32);
    hit(Paint, Forest);
    button(a.scene.cam.screen(center(spot)));
    check(a.draft.tile[spot] == Forest, "editor brush");
    hit(SaveMap);
    check(a.customValid, "save map");
    render("editor");
    hit(Back);
    render();
    hit(Play);
    render();
    check(a.page == Game && a.g.map.tile[spot] == Forest, "custom skirmish");
    auto &g = a.g;
    int id = g.closest(0, Tank, 0);
    auto project = [&](int i) { return a.scene.cam.screen(a.scene.at(*a.g.find(i)) + Point{0, 0, .36}); };
    // Drag a group in screen coordinates, assign it and restore it.
    button({(a.w - a.sidebar) / 2 - 202, a.h / 2 - 43}, SDL_BUTTON_LEFT, false);
    SDL_Event release{};
    release.type = SDL_MOUSEBUTTONUP;
    release.button.button = SDL_BUTTON_LEFT;
    release.button.x = lroundf(((a.w - a.sidebar) / 2 + 213) / a.ratioX);
    release.button.y = lroundf((a.h / 2 + 233) / a.ratioY);
    a.event(release);
    const auto group = a.selection();
    check(group.count(id) && group.size() >= 3, "drag selection");
    a.key(SDLK_1, KMOD_CTRL);
    a.selection().clear();
    a.key(SDLK_1, KMOD_NONE);
    check(group == a.selection(), "recall group");
    auto &cam = a.scene.cam;
    a.x = (a.w - a.sidebar) / 2 - 135;
    a.y = a.h / 2 + 96;
    auto before = cam.ground(a.x, a.y);
    SDL_Event wheel{};
    wheel.type = SDL_MOUSEWHEEL;
    wheel.wheel.y = 2;
    a.event(wheel);
    auto after = cam.ground(a.x, a.y);
    check(cam.zoom > 1 && hypotf(before.x - after.x, before.y - after.y) < .001f, "pointer anchored zoom");
    SDL_SetModState(KMOD_CTRL);
    button({a.x, a.y}, SDL_BUTTON_MIDDLE, false);
    SDL_Event motion{};
    motion.type = SDL_MOUSEMOTION;
    motion.motion.xrel = 70;
    motion.motion.yrel = 20;
    a.event(motion);
    release.button.button = SDL_BUTTON_MIDDLE;
    a.event(release);
    SDL_SetModState(KMOD_NONE);
    check(cam.turn > 0 && cam.tilt > .9f, "orbit and tilt");
    button(project(id));
    check(a.selection().size() == 1 && a.selection().count(id), "select after orbit");
    a.home();
    button(project(id));
    check(a.selection().count(id), "select tank");
    hit(ShowRange);
    auto q = a.scene.cam.screen(center(cell(16, 16)));
    button(q, SDL_BUTTON_RIGHT);
    check(g.find(id)->moveTo >= 0, "ground order");
    a.x = 175;
    a.y = 160;
    render("battle");
    int dest = g.find(id)->moveTo;
    for (int i = 0; i < 135; i++)
        g.step();
    check(g.find(id)->pos() == dest, "ground arrival");
    check(g.players[0].banked >= 300, "income");
    hit(SelectTab, 1);
    render();
    hit(Buy, Scout);
    render("queue");
    check(!g.find(g.closest(0, Camp, 0))->queue.empty(), "queue");
    hit(SelectTab, 0);
    render();
    hit(Buy, Reactor);
    int site = -1;
    for (int i = 0; i < Cells; i++) {
        auto p = a.scene.cam.screen(center(i));
        if (p.x > 70 && p.x < a.w - a.sidebar - 60 && p.y > 170 && p.y < a.h - 170 &&
            g.canBuild(0, Reactor, i)) {
            site = i;
            break;
        }
    }
    check(valid(site), "building site");
    button(a.scene.cam.screen(center(site)));
    check(g.walls[site] > 0, "building order");
    a.sound.levels[Sound::Radio] = 0;
    stepAndListen(112);
    check(a.logbook.subtitle == "Construction complete.", "Rapid construction cue");
    a.sound.levels[Sound::Radio] = radioLevel;
    check(g.find(g.walls[site])->ready(), "construction");
    hit(PauseGame);
    render();
    hit(SaveGame);
    auto sum = g.hash();
    hit(QuitMatch);
    render();
    hit(Continue);
    check(a.page == Game && a.g.hash() == sum, "restored simulation");
    a.scene.cam.turn = 1.37f;
    a.scene.cam.zoom = 1.24f;
    render("rotated");
    for (int i = 0; i < 6200 && a.g.winner < 0; i++)
        a.g.step();
    render("results");
    check(a.page == Finished && g.winner == 1, "finished match");
    int lossTick = g.tick;

    // Repeat from a clean start with player orders only. No unit spawning,
    // resource injection or map reveal. The command has to be sighted first.
    a.start(World());
    a.x = 300;
    a.y = 100;
    auto build = [&](int k, int x, int y) {
        int c = cell(x, y);
        check(a.send({Build, 0, c, k}), "build combined arms base");
        return g.walls[c];
    };
    // Keep the parked aircraft behind the forward garrison.
    int pad = build(Pad, 13, 10), pier = build(Pier, 10, 6);
    build(Mill, 10, 20);
    int target = g.map.home[1];
    bool fleet = false, seen = false, fired = false, captured = false;
    while (g.tick < 2700 && g.winner < 0) {
        g.step();
        if (g.tick % 20)
            continue;
        // Sustained sorties need a second hauler to replace combat losses.
        if (g.tick == 20)
            check(a.send({Train, g.closest(0, Depot, g.map.home[0]), 0, Miner}), "second hauler");
        if (g.tick == 160)
            check(a.send({Train, pier, 0, Boat}), "ship production");
        // Build up a bombardment fleet before sending in the aircraft.
        constexpr int airLaunch = 1200;
        if (g.find(pad) && g.find(pad)->ready() && g.find(pad)->queue.empty() &&
            (!g.closest(0, Jet, pad) || g.tick > airLaunch))
            a.send({Train, pad, 0, Jet});
        if (g.tick >= 220 && g.find(pier) && g.find(pier)->queue.empty())
            a.send({Train, pier, 0, 158}); // Flatdeck
        if (g.tick == 760) {
            int boat = g.closest(0, Boat, pier);
            check(boat != 0 && g.closest(0, Jet, pad) > 0, "aircraft and ship");
            a.selection() = {boat};
            a.scene.cam.x = 13;
            a.scene.cam.y = 10;
            a.scene.cam.zoom = .94f;
            a.scene.blend = 1;
            a.scene.time = 38;
            a.frame();
            grab(a, a.profile / "fleet.bmp");
            fleet = true;
        }
        // Give the slower fleet fifteen seconds to close the gap before
        // the flight crosses the defended shoreline.
        if (g.tick < airLaunch - 15 * Hz || g.winner >= 0)
            continue;
        bool spotted = g.players[0].sight[target] == 2;
        if (spotted) {
            a.send({Boost});
            a.send({Repair, 0, cell(48, 6)});
            fired |= a.send({Salvo, 0, target});
            seen = true;
        }
        for (auto &[id, u] : g.units) {
            if (u.side || u.mode == Attack ||
                !(u.kind == Boat || (u.kind == Jet && g.tick >= airLaunch) || u.kind == Tank ||
                  u.kind == Scout))
                continue;
            if (spotted)
                a.send({Attack, id, 0, g.closest(1, Hub, target)});
            else if (u.kind == Boat)
                // Approach from open water, clear of the opposing shipyard.
                a.send({Move, id, cell(cx(target) - 5 + id % 3, 4)});
            else if (u.kind == Jet)
                a.send({Move, id, cell(51 + id % 3, 12 + id % 3)});
            else
                a.send({Sweep, id, cell(49, 15)});
        }
        if (spotted && g.tick % 40 == 0 && !captured) {
            captured = true;
            a.selection().clear();
            a.scene.cam.x = 49;
            a.scene.cam.y = 12;
            a.scene.cam.zoom = 1.15f;
            a.scene.time = g.tick * .05f;
            a.frame();
            grab(a, a.profile / "strike.bmp");
        }
    }
    check(fleet && seen && fired && g.winner == 0, "player victory");
    {
        World copy;
        check(copy.restore(g.save()) && copy.hash() == g.hash(), "replay winning orders");
    }
    std::cout << "PASS player fleet, recon, strike and victory at tick " << g.tick << " hash " << g.hash()
              << std::endl;
    std::cout << "PASS menu, settings, editor, groups, zoom, orbit, selection, movement, income, queue, "
                 "placement, save, load, AI victory at tick "
              << lossTick << std::endl;
    checkLighting(a);
    checkMotion(a);
#include "../tests/promotion_ui.inc"
#include "../tests/production_ui.inc"
#include "../tests/directives_ui.inc"
}
#include "../tests/gallery.inc"
#include "../tests/rank_gallery.inc"
#include "../tests/region_gallery.inc"
#include "../tests/ashfall.inc"
#include "../tests/sky_gallery.inc"
#include "../tests/observer.inc"
} // namespace tide
int main(int argc, char **argv) {
    using namespace tide;
    try {
        bool mass = false, ranks = false, maps = false;
        int storyReel = -1, motionReel = -1;
        bool checkOnly = false, noUpdates = false, gallery = false, movie = false, ashfall = false;
        bool test = false, campaign = false, teams = false, harbor = false, bench = false, battle = false,
             audit = false;
        int observerPort = 0;
        int skyShot = -2;
        int width = 1440, height = 810;
        IntroMode intro = IntroMode::Automatic;
        string profile, assets, server, mapFile;
        for (int i = 1; i < argc; i++) {
            string k = argv[i];
            if (k == "--sky-check" || k == "--sky-reel") {
                gallery = true;
                skyShot = -1;
                if (k == "--sky-reel") {
                    if (++i == argc || (skyShot = std::stoi(argv[i])) < 0 || skyShot > 9)
                        throw std::runtime_error("Choose a weather shot from 0 through 9");
                }
            } else if (k == "--ashfall-scenes" || k == "--ashfall-motion") {
                gallery = ashfall = true;
                movie = k == "--ashfall-motion";
            } else if (k == "--map-scenes") {
                gallery = maps = true;
            } else if (k == "--rank-scenes") {
                gallery = ranks = true;
            } else if (k == "--visual-scenes" || k == "--visual-motion") {
                gallery = true;
                movie = k == "--visual-motion";
            } else if (k == "--check-updates")
                checkOnly = true;
            else if (k == "--no-updates")
                noUpdates = true;
            else if (k == "--intro")
                intro = IntroMode::Replay;
            else if (k == "--no-intro")
                intro = IntroMode::Skip;
            else if (k == "--audit-models")
                audit = true;
            else if (k == "--smoke-observer" && i + 1 < argc) {
                observerPort = std::stoi(argv[++i]);
                test = true;
            } else if (k == "--smoke")
                test = true;
            else if (k == "--smoke-campaign")
                test = campaign = true;
            else if (k == "--smoke-harbor")
                test = harbor = true;
            else if (k == "--smoke-teams")
                test = teams = true;
            else if (k == "--benchmark" || k == "--battle-benchmark" || k == "--mass-benchmark") {
                bench = true;
                mass = k == "--mass-benchmark";
                battle = mass || k == "--battle-benchmark";
            } else if (k == "--help") {
                std::cout << "tideline [--check-updates | --no-updates] [--intro | --no-intro] [--size 1440x810] [--profile folder] [--map file.tide] [--connect "
                             "IPv4:port] [--smoke | --smoke-teams | --smoke-harbor | --smoke-campaign | "
                             "--benchmark | --battle-benchmark | --mass-benchmark | --sky-check | --sky-reel 0..9 | --story-reel 0..6 | --motion-reel 0|1 | "
                             "--ashfall-scenes | --ashfall-motion | --rank-scenes | --map-scenes | --audit-models]\n";
                return 0;
            } else {
                if (++i >= argc)
                    throw std::runtime_error("Missing option value");
                string v = argv[i];
                if (k == "--map")
                    mapFile = v;
                else if (k == "--motion-reel")
                    motionReel = std::stoi(v);
                else if (k == "--story-reel")
                    storyReel = std::stoi(v);
                else if (k == "--profile")
                    profile = v;
                else if (k == "--assets")
                    assets = v;
                else if (k == "--connect")
                    server = v;
                else if (k == "--size") {
                    if (sscanf(v.c_str(), "%dx%d", &width, &height) != 2 || width < 960 || height < 640 ||
                        width > 7680 || height > 4320)
                        throw std::runtime_error("Invalid size");
                } else
                    throw std::runtime_error("Unknown option");
            }
        }
        GameApp a;
        if ((test || gallery) &&
            (profile.empty() || (fs::exists(fs::u8path(profile)) && !fs::is_empty(fs::u8path(profile)))))
            throw std::runtime_error("Run capture tests with a fresh --profile directory");
        if (intro == IntroMode::Automatic && (!server.empty() || !mapFile.empty()))
            intro = IntroMode::Skip;
        if (checkOnly) {
            SDL_SetMainReady();
            auto *base = SDL_GetBasePath();
            if (!base) return 1;
            updates::Updater client;
            client.init(updates::locate(fs::u8path(base)));
#ifndef TIDE_NATIVE
            SDL_free(base);
#endif
            client.check();
            while (client.view().state == updates::State::Checking) {
                SDL_Delay(25);
                client.poll();
            }
            auto &info = client.view();
            if (info.state == updates::State::Failed) {
                std::cerr << info.error << "\n";
                return 1;
            }
            std::cout << "Installed " << updates::version << " | Published " << info.release.number << " | "
                      << (client.package() == updates::Unmanaged ? "manual" : updates::names[client.package()])
                      << (info.state == updates::State::Available ? " | Update available" : " | Current") << "\n";
            return 0;
        }
        a.automaticSession = !noUpdates && !test && !bench && !audit && !std::getenv("TIDELINE_CI");
        a.init(test || bench || audit || gallery || storyReel >= 0 || motionReel >= 0, width, height, assets, profile, intro);
        if (gallery) {
            if (maps)
                regionGallery(a);
            else if (ranks)
                rankGallery(a);
            else if (ashfall)
                ashfallScenes(a, movie);
            else if (skyShot != -2)
                skyGallery(a, skyShot);
            else
                comparisonScenes(a, movie);
            return 0;
        }
        if (!a.running)
            return 0;
        if (!mapFile.empty()) {
            if (!a.custom.decode(load(fs::u8path(mapFile))))
                throw std::runtime_error("Invalid Tideline map");
            a.customValid = true;
            a.selectField(Custom);
            a.menu();
        }
        if (audit) {
            a.action(Browser);
            a.spin = false;
            a.scene.audit = true;
            Scene::auditMotion();
            // Use identical camera, lighting and UI. Comparing the depth buffer
            // isolates actual geometry changes from animated material effects.
            auto motionSample = [&](int slot, int motion) {
                const int w = a.px / 3, h = a.py / 3;
                a.choose(studioIndex(design(slot)->id));
                a.scene.cam.turn = -.56f;
                a.scene.motion = motion;
                std::vector<float> before(w * h), after(w * h);
                auto readPose = [&](float delta, auto &buf) {
                    a.update(delta);
                    a.frame();
                    glReadPixels(int((a.w - a.sidebar) * a.ux / 2) - w / 2, a.py / 2 - h / 2, w, h,
                                 GL_DEPTH_COMPONENT, GL_FLOAT, buf.data());
                };
                readPose(.09f, before);
                readPose(.47f, after);
                int changed = 0;
                for (int i = 0; i < w * h; ++i)
                    if (std::abs(after[i] - before[i]) > 1e-6f)
                        ++changed;
                if (changed < 20 || glGetError() != GL_NO_ERROR)
                    throw std::runtime_error(string("No rig motion detected for ") + design(slot)->id);
            };
            for (int slot : {90, 107, 170, 200, 201, 209, 228, 245, 247, 263, 300, 324, 341})
                motionSample(slot, slot >= 300 ? 2 : slot == 245 ? 4 : 1);
            std::cout << "PASS animated geometry for 13 representative rigs" << std::endl;
            unsigned minimum = ~0u;
            for (int i = 0; i < DesignCount; i++) {
                a.choose(i);
                for (int sample = 0; sample < 2; sample++) {
                    a.scene.motion = sample ? 1 : 7;
                    a.scene.cam.turn = sample ? .46f : -.88f;
                    a.update(.13f);
                    a.frame();
                    if (!a.scene.drawn || glGetError() != GL_NO_ERROR)
                        throw std::runtime_error(string("Failed to render ") + designs[i].id);
                    minimum = std::min(minimum, a.scene.drawn);
                }
            }
#ifdef TIDE_NATIVE
            constexpr auto coverage = " changed pixels";
#else
            constexpr auto coverage = " GL samples";
#endif
            std::cout << "PASS visible geometry on both views of " << DesignCount << " models, minimum "
                      << minimum << coverage << std::endl;
            return 0;
        }
        if (test) {
            if (observerPort)
                observerSmoke(a, observerPort);
            else if (server.empty())
                smoke(a, teams, harbor, campaign);
            else
                networkSmoke(a, server, teams);
            return 0;
        }
        if (bench) {
            std::cout << "World resolution " << (a.scene.renderScale ? to_string(a.scene.renderScale) + "%" :
                         "performance (1080-line cap)") << " / quality " << a.scene.quality << "\n";
            a.start(mass ? massBattle() : benchmarkWorld(battle));
            const auto initial = a.g.units.size();
            a.scroll = false;
            a.scene.cam.zoom = .28;
            a.scene.cam.tilt = 1.34;
            a.scene.cam.x = 32;
            a.scene.cam.y = 23;
            a.scene.cam.turn = 0;
            // Override only the view. Fog memory is part of the simulation hash.
            a.scene.reveal = true;
            std::vector<double> dt;
            // Exactly 300 authoritative ticks over 900 measured frames in
            // battle mode. Give each tick three interpolation samples.
            for (int i = -10; i < (battle ? 900 : 90); i++) {
                auto t = SDL_GetPerformanceCounter();
                if (battle && i >= 0) {
                    a.update(i % 3 == 0 ? 1.f / Hz : 0.f);
                    a.scene.blend = (i % 3) / 3.f;
                    a.scene.reveal = true;
                }
                a.scene.time = (i + 10) / 60.f;
                a.scene.cam.turn = .05f * sinf((i + 10) * .04f);
                a.frame();
                glFinish();
                if (glGetError() != GL_NO_ERROR)
                    throw std::runtime_error("Benchmark render error");
                if (i >= 0)
                    dt.push_back(1000. * (SDL_GetPerformanceCounter() - t) / SDL_GetPerformanceFrequency());
            }
            if (battle) {
                if (a.g.tick != 300 || a.g.units.size() >= initial)
                    throw std::runtime_error("Incomplete battle benchmark");
                std::cout << "Tick " << a.g.tick << ", " << a.g.units.size() << " survivors, hash "
                          << a.g.hash() << "\n";
            }
            grab(a, a.profile / (mass ? "mass-benchmark.bmp" : battle ? "battle-benchmark.bmp" : "benchmark.bmp"));
            std::sort(dt.begin(), dt.end());
            double total = 0;
            for (auto ms : dt)
                total += ms;
            std::cout << initial << " initial entities, " << dt.size() << " frames, " << dt.size() * 1000 / total
                      << " FPS, p95 " << dt[(dt.size() * 95 - 1) / 100] << " ms\n";
            return 0;
        }
        if (motionReel >= 0) {
            captureMotion(a, motionReel);
            return 0;
        }
        if (storyReel >= 0) {
            captureStory(a, storyReel);
            return 0;
        }
        if (!server.empty()) {
            a.endpoint = server;
            a.action(ConnectNow);
        }
        auto last = SDL_GetPerformanceCounter();
        while (a.running) {
            auto now = SDL_GetPerformanceCounter();
            float dt = std::min(.2, double(now - last) / SDL_GetPerformanceFrequency());
            last = now;
            try {
                SDL_Event event;
                a.pollUpdates();
                while (SDL_PollEvent(&event))
                    a.event(event);
                a.update(dt);
            } catch (std::exception &e) {
                a.problem(e.what());
            }
            a.frame();
            presentFrame(a.window);
            double ms = 1000. * (SDL_GetPerformanceCounter() - now) / SDL_GetPerformanceFrequency();
            if (ms < 7)
                SDL_Delay(Uint32(7 - ms));
        }
        if (!a.installing())
            a.settings();
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Tideline: " << e.what() << "\n";
#ifdef _WIN32
        if (!std::getenv("TIDELINE_CI"))
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Tideline", e.what(), nullptr);
#endif
        return 1;
    }
}
