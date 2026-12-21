// Exercise the real menu controls, including the transactional Cancel path.
{
    auto before = a.setup;
    hit(OpenForecast);
    render();
    check(a.forecastOpen && a.skyDraft == before.environment, "Weather draft");
    hit(ClearNoon);
    render();
    hit(HourStep, -1);
    a.key(SDLK_RIGHT, KMOD_NONE);
    check(a.skyDraft == Environment{}, "Hour step");
    hit(SolarHour, 23);
    a.key(SDLK_RIGHT, KMOD_NONE);
    check(a.skyDraft.startHour == 0, "Midnight wraps");
    a.key(SDLK_ESCAPE, KMOD_NONE);
    render();
    check(!a.forecastOpen && a.setup.environment == before.environment, "Cancel weather edit");
    hit(Players);
    render();
    if (!a.setup.advanced)
        hit(Rules);
    render();
    hit(OpenForecast);
    render();
    hit(SolarHour, 19);
    hit(CycleSpeed, 5);
    hit(SkyPattern, 3);
    render();
    hit(SkyIntensity, 3);
    hit(WeatherImpact, 1);
    render("weather");
    for (const auto &u : a.buttons)
        check(u.x >= 0 && u.y >= 0 && u.x + u.w <= a.w && u.y + u.h <= a.h, "Forecast controls fit");
    a.key(SDLK_RETURN, KMOD_NONE);
    render("weather-applied");
    check(!a.forecastOpen && a.page == Setup && a.setup.environment == Environment{19, 5, 3, 3, true},
          "Weather apply");
    auto current = a.setup.encode();
    hit(MapSelect);
    render();
    a.key(SDLK_ESCAPE, KMOD_NONE);
    render();
    check(!a.choosingMap && a.page == Setup && a.setup.encode() == current,
          "Escape closes the chooser");
    hit(MapSelect);
    render();
    hit(PickMap, Basin);
    render();
    hit(Reroll);
    render();
    check(a.setup.environment == Environment{19, 5, 3, 3, true}, "Reroll retains selected weather");
    hit(Rules);
    render();
    check(!a.setup.environment.tactical && !a.setup.advanced && !a.setup.beta, "Classic disables weather penalties");
    hit(Rules);
    render();
    hit(OpenForecast);
    render();
    hit(WeatherImpact, 1);
    hit(SkyApply);
    render();
    hit(Play);
    render("weather-play");
    check(a.page == Game && a.g.map.beta && a.g.map.environment == Environment{19, 5, 3, 3, true} &&
              a.scene.climate.enabled && a.scene.climate.storm > .9f && a.g.radarLoss() > 0,
          "Tactical storm reached field");
    a.menu();
    a.battlefield = Glasswater;
    a.setup = before;
    a.seat = 0;
    a.seed = 0;
    render();
    std::cout << "PASS weather controls, midnight, cancel, skirmish and tactical radar\n";
}
