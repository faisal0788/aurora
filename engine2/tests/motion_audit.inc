// Run only from the graphics audit. Exercise the same pose queues that
// feed the color and shadow passes, including pieces absent from the catalog.
static void auditFieldMotion() {
    World g(Map::coast(), 0);
    g.map.tile.fill(Grass);
    g.map.amount.fill(0);
    g.units.clear();
    Scene scene;
    scene.cam.side = 0;
    scene.cam.x = 32.5f;
    scene.cam.y = 22.5f;
    g.players[0].sight.fill(2);
    auto check = [](bool ok, int slot, const char *why) {
        if (!ok)
            throw std::runtime_error(std::string(why) + " on slot " + std::to_string(slot));
    };
    auto finite = [](Point p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); };
    int models = 0;
    for (auto &model : designs) {
        int slot = model.slot, role = fieldRole(slot);
        if (role < 0)
            continue;
        ++models;
        Entity e;
        e.id = slot;
        e.skin = slot;
        e.kind = role;
        e.hp = e.stats().hp;
        e.oldX = e.x = 32 * U;
        e.oldY = e.y = 22 * U;
        e.air = e.oldAir = role == Jet ? Hz : 0;
        scene.clearPoses();
        for (int step = 0; step <= 24; step++) {
            e.rank = step / 7;
            scene.time = step / float(Hz);
            scene.tick = step;
            e.oldX = e.x;
            if (!e.building() && step > 0 && step < 12)
                e.x += e.stats().speed;
            if (e.building()) {
                e.duration = 16;
                e.work = std::max(0, 16 - step);
            }
            if (step == 12) {
                e.hp = std::max(1, e.hp / 3);
                e.shooting = e.stats().damage ? e.stats().delay : 0;
                e.aimX = e.x + U;
                e.aimY = e.y + U;
                e.focus = e.shooting ? 1 : 0;
            } else if (e.shooting)
                --e.shooting;
            art::begin(scene);
            art::actor(scene, g, e, scene.at(e));
            auto &a = art::queue.back();
            check(a.rank == (e.building() ? 0 : e.rank), slot, "Incorrect rank paint");
            check(a.slot == slot && finite(a.pos) && a.scale > 0 && a.scale < 2 &&
                      std::isfinite(a.ride.pitch + a.ride.bank + a.ride.rotor + a.ride.spring + a.yaw +
                                    a.aim + a.stage),
                  slot, "Bad field pose");
            if (a.person >= 0)
                for (auto &joint : art::palettes.at(a.person).joint)
                    for (float v : joint.m)
                        check(std::isfinite(v), slot, "Invalid skinning transform");
        }
        Effect loss{e.x, e.y, 0, e.building() ? 5 : 1, e.skin, e.side, e.dx, e.air};
        for (int age : {0, 7, 16, loss.lifetime()}) {
            loss.age = age;
            art::begin(scene);
            art::remnant(scene, loss);
            check(age == loss.lifetime() ? art::queue.empty()
                                         : art::queue.size() == 1 && finite(art::queue.back().pos),
                  slot, "Bad loss pose or cleanup");
        }
    }
    // Exercise a complete production, movement and combat cycle at fixed
    // presentation times. Re-render paused frames from another camera too.
    auto unit = [&](int slot) {
        scene.clearPoses();
        Entity e;
        e.id = e.skin = slot;
        e.kind = fieldRole(slot);
        e.hp = e.stats().hp;
        e.oldX = e.x = 32 * U;
        e.oldY = e.y = 22 * U;
        e.air = e.oldAir = 0;
        return e;
    };
    auto frame = [&](const Entity &e, int tick) {
        g.tick = scene.tick = tick;
        scene.time = tick / float(Hz);
        scene.blend = 1;
        art::begin(scene);
        art::actor(scene, g, e, scene.at(e));
        return art::queue.back();
    };
    for (int slot : {301, 324, 342}) {
        auto factory = unit(slot);
        check(art::models[slot].interior && frame(factory, 0).gate == 0, slot, "Factory interior or shutter");
        factory.queue.push_back(100);
        factory.wait = g.players[0].item(100).build - 16;
        for (int t = 1; t < 10; t++)
            frame(factory, t);
        factory.wait = g.players[0].item(100).build - 1;
        frame(factory, 9);
        check(art::queue.size() == 2 && art::queue.front().slot == 100, slot, "Unfinished vehicle handoff");
        scene.me = 1;
        frame(factory, 9);
        check(art::queue.size() == 1, slot, "Visible enemy queue");
        scene.me = 0;
        factory.queue.clear();
        factory.release.tick = 10;
        check(frame(factory, 10).gate > .98f, slot, "Shutter closed on release");
        for (int t = 11; t < 44; t++)
            frame(factory, t);
        check(frame(factory, 44).gate < .01f, slot, "Shutter did not return");
    }
    // A unit using a perpendicular exit rolls over the front pad before
    // turning. Pause each frame and pick from a different camera.
    for (int side : {-1, 1}) {
        auto &vehicle = g.units[100] = unit(100);
        vehicle.x = vehicle.oldX = (32 + 2 * side) * U + U / 2;
        vehicle.y = vehicle.oldY = 22 * U + U / 2;
        vehicle.release = {0, cell(32, 22), vehicle.pos()};
        Point previous;
        for (int tick = 0; tick <= 13; ++tick) {
            scene.tick = tick;
            scene.blend = 0;
            auto p = scene.at(vehicle), delta = p - center(vehicle.release.factory);
            scene.cam.turn = side * tick * .28f;
            scene.cam.tilt = .68f;
            scene.cam.zoom = .59f + tick * .1f;
            auto q = scene.cam.screen(p);
            check(scene.pick(g, q.x, q.y) == vehicle.id && scene.at(vehicle).x == p.x &&
                      (tick > 0 ? hypotf(p.x - previous.x, p.y - previous.y) < .52f : p.z > .15f) &&
                      (delta.y > 1.25f || fabsf(delta.x) > 1.39f),
                  100, "Side exit drifted from the apron, selection or clearance");
            previous = p;
        }
        auto end = previous - center(vehicle.pos());
        check(end.x == 0 && end.y == 0 && end.z == .03f, 100, "Side exit missed destination");
        g.units.clear();
    }
    auto tank = unit(100);
    tank.release = {0, cell(32, 20), tank.pos()};
    frame(tank, 0);
    auto lip = frame(tank, 5);
    check(lip.bumps > .8f && lip.travel > 0 && lip.ride.pitch < 0, 100, "Ramp response");
    tank.release = {};
    tank.dy = U;
    tank.x += 35;
    auto tracked = frame(tank, 6);
    scene.cam.zoom = 2;
    scene.cam.turn = .78f;
    auto paused = frame(tank, 6);
    check(fabsf(tracked.arc) > .1f && paused.arc == tracked.arc && paused.travel == tracked.travel &&
              paused.bumps == tracked.bumps && paused.contact == tracked.contact &&
              paused.yaw == tracked.yaw && paused.ride.bank == tracked.ride.bank,
          100, "Differential drive moved on orbit");
    scene.reduceMotion = true;
    auto reduced = frame(tank, 7);
    check(reduced.bumps == 0 && reduced.arc == 0 && reduced.ride.pitch == 0, 100, "Reduced road motion");
    scene.reduceMotion = false;
    auto pivot = unit(100);
    pivot.dx = U;
    auto rough = frame(pivot, 0);
    pivot.dx = -U;
    pivot.x -= 24;
    auto reverse = frame(pivot, 1);
    check(reverse.travel < 0 && fabsf(reverse.yaw) < .65f && fabsf(reverse.yaw) > .1f, 100,
          "Unbounded pivot or reversed belt");
    g.map.tile.fill(Road);
    scene.clearPoses();
    pivot.dx = U;
    pivot.x = pivot.oldX;
    auto smooth = frame(pivot, 0);
    check(fabsf(rough.contact[0]) > fabsf(smooth.contact[0]), 100, "Wheel contacts ignore road surface");
    g.map.tile.fill(Grass);
    auto runner = unit(200);
    frame(runner, 0);
    runner.y += 29;
    runner.focus = 1;
    runner.aimX = runner.x + U;
    runner.aimY = runner.y;
    auto strafe = frame(runner, 1);
    check(strafe.sidestep > .36f && frame(runner, 1).sidestep == strafe.sidestep, 200,
          "Side step lost during aim");
    auto soldier = unit(200);
    frame(soldier, 0);
    soldier.x += 35;
    auto run = frame(soldier, 2);
    scene.cam.turn = 0;
    scene.cam.zoom = 1;
    check(run.gait > 0 && frame(soldier, 2).gait == run.gait, 200, "Footfall moved on orbit");
    soldier.oldX = soldier.x;
    soldier.focus = 1;
    soldier.shooting = soldier.stats().delay / 2;
    soldier.aimX = soldier.x + U;
    soldier.aimY = soldier.y;
    auto fire = frame(soldier, 5);
    check(fire.crouch > .2f && fire.reload > .18f, 200, "Combat stance or reload");
    soldier.hp--;
    auto hit = frame(soldier, 6);
    check(hit.crouch > fire.crouch && hit.flash > 0, 200, "Hit reaction");
    scene.reduceMotion = true;
    check(frame(soldier, 7).reload == 0, 200, "Reduced reload motion");
    scene.reduceMotion = false;
    for (int slot = 169; slot <= 176; slot++) {
        auto plane = unit(slot);
        check(art::models[slot].gear && frame(plane, 0).gear == 0, slot, "Missing parked gear");
        for (int t = 1; t <= 2 * Hz; t++) {
            plane.oldAir = plane.air;
            plane.air += t <= Hz ? 1 : -1;
            plane.dy = t < Hz ? 0 : U;
            auto pose = frame(plane, t);
            if (t == 7)
                check(pose.gear > 0 && pose.gear < 1 && pose.ride.pitch > 0, slot, "Takeoff attitude");
            if (t == Hz + 1)
                check(pose.gear == 1 && fabsf(pose.ride.bank) > .01f, slot, "Bank or gear stow");
            if (t == 2 * Hz)
                check(pose.gear == 0 && pose.ride.bank == 0 && pose.ride.spring < 0, slot,
                      "Touchdown response");
        }
    }
    std::cout << "PASS three production bays, differential tracks, footfalls, reload and eight gear cycles\n";
    for (int total : {2, 4, 8, 20, 40}) {
        Shot s{};
        s.total = total;
        s.life = total - 1;
        check(radiance::progress(s, 0) == 0, 0, "Tracer started late");
        s.life = 1;
        check(radiance::progress(s, 1) == 1, 0, "Tracer vanished before impact");
    }
    scene.clearPoses();
    {
        constexpr int slot = art::ashfallSlot;
        const auto &mesh = art::models[slot];
        check(mesh.full.count > mesh.medium.count && mesh.medium.count > mesh.distant.count &&
                  mesh.distant.count > 0,
              slot, "Missing Ashfall detail level");
        Scene shot;
        shot.me = 0;
        g.players[1].faction = Ember;
        const int ticks = doctrines[Ember].delay;
        g.shots = {{32 * U, 22 * U, 37 * U, 22 * U, ticks - 1, ticks, 0, 1, 0, Array}};
        auto draw = [&] {
            shot.lights.v.clear();
            art::begin(shot);
            Plume plume(shot.lights, shot.cam);
            rockets::render(shot, g, plume);
            ashfall::render(shot, g, plume);
        };
        auto hidden = [&] {
            draw();
            check(art::queue.empty() && shot.lights.v.empty() && rockets::emitters.empty(), slot,
                  "Unexpected Ashfall geometry or exhaust");
        };
        g.players[0].sight.fill(1);
        hidden();
        g.players[0].sight.fill(2);
        g.players[1].faction = Azure;
        hidden();
        g.players[1].faction = Ember;
        for (float t : {0.f, .5f, 1.f}) {
            g.shots.front().life = t == 0 ? ticks - 1 : t == 1 ? 1 : ticks / 2;
            shot.blend = t;
            auto hash = g.hash();
            for (float zoom : {.3f, 1.f, 2.6f}) {
                shot.cam.turn = zoom;
                shot.cam.zoom = zoom;
                draw();
                check(art::queue.size() == 1 && !shot.lights.v.empty() && rockets::emitters.size() == 1,
                      slot, "Missing Ashfall geometry or exhaust");
                auto &body = art::queue.front();
                Point aim{37, 22, 9 * (1 - t)};
                Point light = aim + Point{0, 0, body.scale * mesh.top + .23f};
                check(body.slot == slot && body.side == 1 && body.scale == art::ashfall::scale &&
                          rockets::norm(body.pos - aim) < 1.e-5f &&
                          rockets::norm(rockets::emitters.front().at - light) < 1.e-5f,
                      slot, "Ashfall drift under camera motion");
            }
            check(hash == g.hash(), slot, "Ashfall changed simulation");
        }
        g.shots.clear();
        hidden();
        std::cout << "PASS Ashfall detail, faction, fog, flight, exhaust and impact cleanup\n";
    }
    if (art::launcher.ready()) {
        for (int slot : {99, 109, 153, 168, 170, 171}) {
            Shot shot{32 * U,
                      22 * U,
                      37 * U,
                      22 * U,
                      9,
                      10,
                      10,
                      0,
                      0,
                      fieldRole(slot),
                      12,
                      slot,
                      fieldRole(slot) == Jet ? Hz : 0,
                      0,
                      U,
                      0,
                      slot == 109 ? 1 : 0,
                      301};
            auto path = rockets::trajectory(scene, g, shot);
            Point end = path.target;
            check(rockets::enabled(shot), slot, "Expected missile flight");
            for (int frame = 0; frame <= 90; ++frame) {
                auto pose = path.at(path.seconds * frame / 90);
                check(finite(pose.tail) && std::abs(rockets::norm(pose.dir) - 1) < 1.e-4f, slot,
                      "Bad flight tangent");
                if (frame == 90)
                    check(rockets::norm(pose.tail + pose.dir * (rockets::length * path.scale) - end) < .001f,
                          slot, "Missile missed visual impact");
            }
            if (slot != 99)
                continue;
            g.shots = {shot};
            Plume plume(scene.lights, scene.cam);
            auto launch = [&](float turn, float zoom) {
                scene.cam.turn = turn;
                scene.cam.zoom = zoom;
                scene.lights.v.clear();
                scene.actors.v.clear();
                art::begin(scene);
                rockets::render(scene, g, plume);
            };
            const auto hash = g.hash();
            for (int life : {9, 7, 5}) {
                g.shots[0].life = life;
                launch(0, 2);
                check(art::queue.size() == 1 && !rockets::emitters.empty() == (life < 9), slot,
                      "Release or ignition");
                auto body = art::queue.front();
                for (float z : {.31f, .90f, 2.2f}) {
                    launch(.63f, z);
                    check(art::queue.size() == 1 && art::queue.front().piece.count &&
                              rockets::norm(art::queue.front().pos - body.pos) < 1.e-5f,
                          slot, "Camera-dependent flight");
                }
            }
            g.shots[0].life = shot.life;
            check(hash == g.hash(), slot, "Renderer modified simulation");
            g.players[0].sight.fill(1);
            launch(0, 2);
            check(art::queue.empty() && rockets::emitters.empty() && scene.lights.v.empty(), slot,
                  "Fog leak");
            g.players[0].sight.fill(2);
            g.shots.clear();
            for (float cycle : {.10f, .32f, .64f, 1.f}) {
                art::begin(scene);
                art::Instance truck{};
                truck.slot = 99;
                truck.scale = art::models[99].fieldScale;
                art::queue.push_back(truck);
                rockets::assemble(scene, cycle * 3.7f, cycle);
                check(art::queue.size() == (cycle < .44f ? 3u : 4u), slot, "Extra round on rail");
                for (auto &part : art::queue)
                    check(part.piece.count && finite(part.pos), slot, "Missing launcher part");
                if (cycle >= .44f)
                    check((art::queue.back().feed > 0) == (cycle < .84f), slot, "Incorrect reload phase");
            }
        }
        std::cout << "PASS six missile sources, ignition, orbit, zoom, fog, reload and contacts\n";
    } else
        std::cout << "SKIP stock launcher rig, different mesh topology\n";
    scene.clearPoses();
    std::cout << "PASS " << models << " field models, movement or assembly, damage, losses and retirement\n";
}

void Scene::auditMotion() {
    auditFieldMotion();
    constexpr int width = 320, height = 240, size = width * height;
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    std::vector<float> depth(size), initial(size);
    std::vector<unsigned char> rgb(size * 3), base(size * 3);
    int moving = 0, lit = 0, steady = 0, liveries = 0;
    for (auto &model : designs) {
        // Render the production card, including its normal pose and native aspect.
        constexpr int w = 256, h = 192;
        art::poses.erase(-1);
        studioPose(model.slot, 0, w, h, 1.84f, true);
        glReadPixels(0, 0, w, h, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
        if (glGetError() || *std::min_element(depth.begin(), depth.begin() + w * h) >= 1)
            throw std::runtime_error(std::string("Empty portrait for ") + model.id);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if ((x == 0 || x == w - 1 || y == 0 || y == h - 1) && depth[y * w + x] < 1)
                    throw std::runtime_error(std::string("Clipped portrait for ") + model.id);
        int role = fieldRole(model.slot);
        if (role >= Miner && spec[model.slot].faction >= 0) {
            // A promotion changes the actual mesh colour at this fixed pose.
            // Preserve the silhouette and depth of every wheel, bone and gun.
            ++liveries;
            for (int rank = 0; rank <= 3; ++rank) {
                art::poses.erase(-1);
                studioPose(model.slot, spec[model.slot].faction, width, height, .09f, false, 0, rank);
                glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
                glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
                if (glGetError() || (rank && depth != initial))
                    throw std::runtime_error(std::string("Rank changed geometry on ") + model.id);
                if (rank) {
                    int changes = 0;
                    for (int i = 0; i < size * 3; ++i)
                        changes += std::abs(rgb[i] - base[i]) >= 8;
                    if (changes < 3)
                        throw std::runtime_error(std::string("Missing insignia on ") + model.id +
                                                 " rank " + std::to_string(rank));
                }
                initial = depth;
                base = rgb;
            }
        }
        auto sample = [&](int mode) {
            art::poses.erase(-1);
            int geometry = 0, finish = 0;
            // Three different phases avoid aliasing a single animation's period.
            for (float t : {.09f, .56f, 1.38f}) {
                float phase = mode == 2 ? .96f + 2 * t : t;
                studioPose(model.slot, 0, width, height, phase, false, mode);
                glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
                glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
                if (glGetError() || *std::min_element(depth.begin(), depth.end()) >= 1)
                    throw std::runtime_error(std::string("Empty motion sample for ") + model.id);
                if (t == .09f) {
                    initial = depth;
                    base = rgb;
                    continue;
                }
                int d = 0, c = 0;
                for (int i = 0; i < size; i++) {
                    if (std::abs(initial[i] - depth[i]) > 1e-6f)
                        ++d;
                    for (int channel = 3 * i; channel < 3 * i + 3; ++channel)
                        if (std::abs(base[channel] - rgb[channel]) >= 4) {
                            ++c;
                            break;
                        }
                }
                geometry = std::max(geometry, d);
                finish = std::max(finish, c);
            }
            return std::pair<int, int>{geometry, finish};
        };
        auto [geometry, finish] = sample(0);
        if (role >= Miner && geometry < 8)
            throw std::runtime_error(std::string("No movement detected for ") + model.id);
        if (geometry >= 8)
            ++moving;
        else if (finish >= 8)
            ++lit;
        else
            ++steady;
        std::cout << "POSE," << model.slot << ',' << model.id << ',' << categoryLabel(model.slot) << ','
                  << role << ',' << geometry << ',' << finish;
        // Use the same order as the motion selector. A library control can
        // legitimately have no effect on a prop or an incompatible rig.
        for (int mode = 1; mode < 8; ++mode) {
            auto [depthChange, colorChange] = sample(mode);
            std::cout << ',' << depthChange << ',' << colorChange;
        }
        std::cout << '\n';
    }
    art::poses.erase(-1);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    std::cout << "PASS " << DesignCount << " full model portraits\n";
    std::cout << "PASS " << liveries << " mobile liveries, four ranks with identical depth\n";
    std::cout << "Eight modes at three times per model. Cycle mode, " << moving << " geometry changes, "
              << lit << " finish only, " << steady << " steady in preview" << std::endl;
}
