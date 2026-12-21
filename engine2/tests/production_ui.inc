// Exercise the real HUD hit targets, including the tightest supported layout.
{
    auto m = Map::coast();
    m.landing = m.bots[0] = m.bots[1] = 0;
    int count = 0;
    int oldScale = a.uiScale;
    a.uiScale = 110;
    a.scroll = false;
    for (int fleet = 0; fleet < FactionCount; fleet++) {
        m.crews[0] = fleet;
        a.start(World(m, 0));
        render();
        for (int section : {0, 1}) {
            hit(SelectTab, section);
            render();
            std::vector<int> seen;
            for (int group = 0; group < a.groupCount(section); group++) {
                hit(SelectCategory, group);
                render();
                check(a.category[section] == group && !a.currentCards().empty(), "Open production group");
                for (auto &u : a.buttons)
                    if (u.action == Buy) {
                        check(u.x >= a.w - a.sidebar && u.x + u.w <= a.w && u.y >= 305 &&
                                  u.y + u.h <= a.h - 166,
                              "All cards fit between groups and production panel");
                        seen.push_back(u.param);
                    }
                // Exercise a live hover portrait on top of the battlefield without
                // generating a purchase or changing the current category.
                auto hovered =
                    std::find_if(a.buttons.begin(), a.buttons.end(), [](auto u) { return u.action == Buy; });
                check(hovered != a.buttons.end(), "Card to inspect");
                a.x = hovered->x + hovered->w / 2;
                a.y = hovered->y + hovered->h / 2;
                render();
                check(a.jobs.empty() && a.category[section] == group, "Preview leaves production untouched");
            }
            auto expected = roster(fleet, section);
            std::sort(expected.begin(), expected.end());
            std::sort(seen.begin(), seen.end());
            check(seen == expected, "Every design appears exactly once");
            count += int(seen.size());
        }
    }
    a.uiScale = oldScale;
    m.crews[0] = Azure;
    a.start(World(m, 0));
    a.guidance = false;
    render();
    auto &base = a.g;
    auto &p = base.players[0];
    int camp = base.closest(0, Camp, 0), depot = base.closest(0, Depot, 0);
    auto &barracks = base.units.at(camp);
    button(a.scene.cam.screen(a.scene.at(barracks)));
    render();
    check(a.tab == 1 && a.category[1] == 0 && a.selection().count(camp), "Producer opens its own group");
    hit(Buy, Scout);
    hit(Buy, Scout);
    hit(Buy, Tech);
    for (int i = 0; i < 11; i++)
        base.step();
    render();
    auto &rifles = a.cardOrders[p.item(Scout).slot], &engineers = a.cardOrders[p.item(Tech).slot];
    check(a.jobs.size() == 1 && rifles.total == 2 && rifles.job == 0 && engineers.total == 1 &&
              engineers.job == -1 && a.jobs.front().done == barracks.wait && a.jobs.front().done > 0,
          "Active and waiting cards match the queue");
    hit(UnitOrder, Hold);
    int held = barracks.wait;
    for (int i = 0; i < 5; i++)
        base.step();
    render();
    check(barracks.wait == held && a.jobStatus(a.jobs.front()).label == "Paused", "Paused queue");
    hit(UnitOrder, Hold);
    for (auto u : a.buttons)
        if (u.action == Buy && u.param == Scout)
            button({u.x + u.w / 2, u.y + u.h / 2}, SDL_BUTTON_RIGHT);
    render();
    check(!barracks.pause && rifles.total == 1 && barracks.wait >= held, "Remove waiting duplicate");
    hit(SelectCategory, a.groupFor(p.item(Miner)));
    render();
    hit(Buy, Miner);
    a.selection().clear();
    hit(SelectTab, 2);
    base.units.at(base.closest(1, Camp, 0)).queue.push_back(Scout);
    render();
    check(a.jobs.size() == 2 && a.shownJob >= 0 && a.jobs[a.shownJob].id == depot && rifles.total == 1 &&
              a.scene.barAnchors.count(camp),
          "Only local queues persist on other tabs without selection");
    hit(CycleProduction, camp);
    render();
    check(a.selection().empty() && a.jobs[a.shownJob].id == camp, "Next previews without selecting");
    hit(FocusProduction, camp);
    render();
    check(a.selection().count(camp) && a.tab == 1 && a.category[1] == 0, "Click production to return");
    base.map.landing = 1;
    p.money = 0;
    check(a.jobStatus(a.jobs[a.shownJob]).label == "Need credits", "Expedition funding stalled");
    barracks.disabled = 3;
    check(a.jobStatus(a.jobs[a.shownJob]).label == "Disabled", "Disabled producer");
    barracks.disabled = 0;
    barracks.wait = p.item(Scout).build;
    a.readProduction();
    check(a.jobStatus(a.jobs[a.shownJob]).label == "Clear exit", "Blocked exit");
    barracks.queue.clear();
    base.units.at(depot).queue.clear();
    a.readProduction();
    check(a.jobs.empty() && a.shownJob == -1 && rifles.total == 0, "Idle after queues drain");
    std::cout << "PASS " << count << " production cards, multiple queues, selection, pause and delays\n";
}
