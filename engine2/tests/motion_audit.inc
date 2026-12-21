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
    for (int total : {2, 4, 8, 20, 40}) {
        Shot s{};
        s.total = total;
        s.life = total - 1;
        check(radiance::progress(s, 0) == 0, 0, "Tracer started late");
        s.life = 1;
        check(radiance::progress(s, 1) == 1, 0, "Tracer vanished before impact");
    }
    scene.clearPoses();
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
    int moving = 0, lit = 0, steady = 0;
    for (auto &model : designs) {
        int role = fieldRole(model.slot);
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
    std::cout << "Eight modes at three times per model. Cycle mode, " << moving << " geometry changes, " << lit << " finish only, "
              << steady << " steady in preview" << std::endl;
}
