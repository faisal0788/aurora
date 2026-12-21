// Local feedback must be derived from changes observed during live play.
{
    auto &scene = a.scene;
    const bool motion = scene.reduceMotion, flash = scene.reduceFlash, subtitles = a.captions;
    const int scale = scene.renderScale, volume = a.sound.levels[Sound::Radio];
    a.start(World(Map::coast(), 0));
    auto &world = a.g;
    int first = world.create(0, Tank, cell(15, 15));
    int second = world.create(0, Tank, cell(17, 15));
    world.units.at(first).rank = 1;
    a.beginWatch();
    a.sound.levels[Sound::Radio] = 0;
    a.captions = false;
    auto observe = [&] {
        ++world.tick;
        a.watchBattle();
    };
    observe();
    check(a.logbook.promotions.empty(), "Rank on load is silent");
    world.units.at(first).rank = 2;
    world.units.at(second).rank = 1;
    observe();
    int when = world.tick;
    check(a.logbook.promotions.size() == 2 && a.logbook.lastPromotion == when &&
          a.logbook.subtitle == "Unit promoted." && a.logbook.promotionDue < 0,
          "Simultaneous promotions share a muted announcement");
    a.captions = scene.reduceMotion = scene.reduceFlash = true;
    scene.cam.x = 16;
    scene.cam.y = 15;
    scene.selected = {first, second};
    world.survey();
    auto state = world.hash();
    for (int percent : {0, 70, 100}) {
        scene.renderScale = percent;
        a.frame();
        check(glGetError() == GL_NO_ERROR && world.hash() == state, "Presentation changed ranked unit state");
        scene.endFrame();
    }
    world.units.at(first).rank = 3;
    observe();
    check(a.logbook.lastPromotion == when && a.logbook.promotions.size() == 2,
          "Fast promotions update labels without radio spam");
    for (int i = 0; i < 3 * Hz; ++i)
        observe();
    check(a.logbook.promotions.empty(), "Promotion label expiry");
    a.logbook.constructionPending = true;
    world.units.at(second).rank = 2;
    observe();
    check(a.logbook.subtitle == "Construction complete." && a.logbook.promotionDue > 0,
          "Building and promotion announcements are queued");
    for (int i = 0; i < Hz; ++i)
        observe();
    check(a.logbook.subtitle == "Unit promoted." && a.logbook.promotionDue < 0,
          "Promotion followed construction");
    a.beginWatch();
    a.page = Replay;
    world.units.at(second).rank = 3;
    observe();
    check(a.logbook.lastPromotion < 0 && a.logbook.promotions.empty(), "Silent replay");
    a.page = Game;
    a.beginWatch();
    a.sound.levels[Sound::Radio] = volume;
    a.captions = subtitles;
    scene.renderScale = scale;
    scene.reduceMotion = motion;
    scene.reduceFlash = flash;
    std::cout << "PASS promotion cues, coalescing, mute, replay, reduced effects and render scales\n";
}
