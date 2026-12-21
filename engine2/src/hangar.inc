// The bay is separate from the battle camera. The same indexed mesh and
// turret articulation as the field renderer are lit by the hangar doors.
void Scene::showcase(int slot, int side, float x, float y, float radius, bool hangarView) const {
    Scene studio;
    studio.exhibit = slot;
    studio.livery = side;
    studio.examine = studio.time = reduceMotion ? 2.f : time;
    studio.motion = 4;
    studio.cam.x = studio.cam.y = 0;
    studio.cam.tilt = hangarView ? .29f : slot >= 200 && slot < 265 ? .24f : .57f;
    float orbit = reduceMotion ? 0.f : sinf(studio.time * (hangarView ? .35f : .78f));
    studio.cam.turn = hangarView ? .13f * orbit : (slot >= 300 ? -.68f : .16f) + .74f * orbit;
    art::queue.clear();
    art::palettes.clear();
    art::exhibit(studio);
    auto &unit = art::queue.back();
    const auto &model = art::models[unit.slot];
    unit.pos = {0, 0, -unit.scale * (hangarView ? model.bottom : .5f * (model.top + model.bottom))};
    if (hangarView) {
        unit.yaw = 2.47f;
        unit.aim = unit.yaw + .18f + .16f * sinf(studio.time * .58f);
    } else {
        unit.aim = unit.yaw;
    }
    unit.kick = 0;
    unit.age = 1;
    unit.ride = {};
    sun::reset();
    radiance::reset();
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, cam.w, cam.h, 0, -160, 160);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatef(x, y, 0);
    glScalef(radius / 3.47f, radius / 3.47f, 1);
    glRotatef(90 - studio.cam.tilt * 180 / Pi, 1, 0, 0);
    glRotatef(studio.cam.turn * 180 / Pi, 0, 0, 1);
    const auto pass = location(art::program, "studioLight");
    sky::apply(art::program, studio, true);
    uniform1(pass, hangarView ? 1 : 2);
    if (hangarView) {
        // Project onto the deck once per pixel. The tracks and cannon cast
        // separate silhouettes without stacking opacity on overlapping faces.
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_EQUAL, 0, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glPushMatrix();
        const GLfloat deck[] = {1, 0, 0, 0, 0, 1, 0, 0, -.46f, 1.26f, 0, 0, 0, 0, 0, 1};
        glMultMatrixf(deck);
        art::render(studio, true);
        glPopMatrix();
        glDisable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glStencilFunc(GL_ALWAYS, 0, 0xff);
    }
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_BLEND);
    art::render(studio, false);
    use(art::program);
    uniform1(pass, 0);
    use(0);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    art::poses.erase(-1);
    art::queue.clear();
}
