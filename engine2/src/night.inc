// The night field is an orthographic irradiance atlas of the battlefield.
// All lamps share one additive draw. Unlike a nearest-N light list, lights
// in a convoy cannot steal each other's slots as the camera turns. The
// atmosphere pass reads the same texture for terrain, hulls and reflections.
namespace night {
static Mesh footprints, volume;
static GLuint target = 0, texture = 0;
static int resolution = 0, maxUnits = 0;
static float dimmer;
static bool ready = false, failed = false;
static void shutdown() {
    if (target)
        sun::map.release(1, &target);
    if (texture)
        glDeleteTextures(1, &texture);
    texture = target = 0;
    resolution = maxUnits = 0;
    failed = ready = false;
}
static void begin(const Scene &scene) {
    footprints.v.clear();
    volume.v.clear();
    ready = false;
    dimmer = 0;
    if (!scene.climate.enabled || scene.editing || scene.exhibit)
        return;
    dimmer = auSmooth(std::clamp(scene.climate.night * 1.25f + .23f * scene.climate.cloud,0.f,1.f));
    if (scene.reduceFlash)
        dimmer *= .75f;
}
static void apply(GLuint program) {
    if (ready) {
        art::active(GL_TEXTURE8);
        glBindTexture(GL_TEXTURE_2D, texture);
        art::active(GL_TEXTURE0);
    }
    // The complete bounce texture also serves as a dormant binding on
    // older drivers, which validate even unreachable texture lookups.
    art::u1i(location(program,"nightGrid"),ready ? 8 : 7);
    uniform1(location(program,"lampPower"),ready ? dimmer : 0.f);
}
static void render(const Scene &scene) {
    if (footprints.v.empty() || failed || !scene.detail())
        return;
    auto &gl = sun::map;
    if (!gl.fbo || gl.failed)
        return;
    if (!maxUnits)
        glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&maxUnits);
    if (maxUnits <= 8)
        return;
    GLint draw, read=0, active, previous, current;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING,&draw);
    if (!gl.ext)
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
    glGetIntegerv(GL_CURRENT_PROGRAM,&current);
    art::active(GL_TEXTURE8);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    if (!target) {
        gl.gen(1,&target);
        glGenTextures(1,&texture);
    }
    gl.bind(GL_FRAMEBUFFER,target);
    int density = std::min(gl.limit / Width, scene.quality >= 3 ? 32 : scene.quality == 2 ? 20 : 10);
    if (resolution != density) {
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,Width*density,Height*density,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        gl.attach(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        failed = gl.check(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE;
        resolution = density;
    }
    glBindTexture(GL_TEXTURE_2D,0);
    art::active(GL_TEXTURE0);
    if (!failed) {
        use(0);
        glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_TRANSFORM_BIT | GL_VIEWPORT_BIT |
                     GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_TEXTURE_2D);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glViewport(0,0,Width*density,Height*density);
        glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        glOrtho(0,Width,0,Height,-16,16);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE,GL_ONE);
        footprints.draw();
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glPopAttrib();
        ready = true;
    }
    gl.bind(GL_FRAMEBUFFER,draw);
    if (!gl.ext && read!=draw)
        gl.bind(GL_READ_FRAMEBUFFER,read);
    art::active(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D,previous);
    art::active(active);
    use(current);
}
static void scatter() {
    if (volume.v.empty())
        return;
    // Read scene depth, never write it. Bloom is applied later to the
    // battlefield only, before the UI and portraits are composited.
    use(0);
    glPushAttrib(GL_COLOR_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    volume.draw();
    glPopAttrib();
}
static void ribbon(Mesh &out,Vertex a,Vertex b,Vertex c,Vertex d) {
    out.v.insert(out.v.end(),{a,b,c,c,d,a});
}
// Project a soft elliptical pool. Multiple nested lobes approximate the
// bright central filament and the broader diffuse bounce around a fixture.
static void pool(Point p, Point along, float length, float width, Color color, float power) {
    Point cross{-along.y*width,along.x*width,0};
    along = along*length;
    Point last=p+along;
    const auto outer=color.lit(0);
    const auto core=color.lit(power);
    for (int i=1;i<=16;++i) {
        float a=2*Pi*i/16;
        Point next=p+along*cosf(a)+cross*sinf(a);
        footprints.v.insert(footprints.v.end(),{{p,core},{last,outer},{next,outer}});
        last=next;
    }
}
// Central-ray visibility uses only observed cells. Never read an unseen
// building or throw a tell-tale silhouette from behind remembered terrain.
static float reach(const Scene &s,const World &g,Point source,Point direction,float length,int owner) {
    for (float d=.08f;d<length;d+=.16f) {
        Point q=source+direction*d;
        if (!radiance::visible(s,g,q))
            return std::max(0.f,d-.17f);
        int c=cell(int(q.x),int(q.y));
        if (g.map.tile[c]==Rock || g.map.tile[c]==Forest)
            return std::min(length,d+.33f);
        if (auto *u=g.find(g.walls[c]); u && u->id!=owner && (s.reveal||g.visible(s.me,*u)))
            return std::min(length,d+.12f);
    }
    return length;
}
static void cone(const Scene &s,const World &g,Point origin,Point dir,float length,float width,Color tint,
                 float power,int owner,bool spot) {
    if (!radiance::visible(s,g,origin))
        return;
    float distance=reach(s,g,origin,dir,length,owner);
    if (distance<.16f)
        return;
    Point tip=origin+dir*distance;
    if (spot) {
        float radius=width*distance/length;
        pool(tip,dir,radius*1.39f,radius,tint,.73f*power);
        pool(tip,dir,radius*2.54f,radius*1.7f,tint,.21f*power);
    } else {
        // Two narrow overlapping ellipses carry an asymmetric falloff
        // across the road. The hot part sits in front of the bumper.
        pool(origin+dir*(distance*.32f),dir,distance*.47f,width*.54f,tint,.57f*power);
        pool(origin+dir*(distance*.52f),dir,distance*.55f,width,tint,.31f*power);
    }
    if (s.quality<2 || s.strategic())
        return;
    // Light scattered by airborne particles. Integrate a cone across its
    // apparent width. The section is perpendicular to both ray and eye,
    // giving it volume even when the camera looks down the beam.
    Point delta=dir*distance;
    delta.z=.03f-origin.z;
    Point eye{sinf(s.cam.turn)*cosf(s.cam.tilt),cosf(s.cam.turn)*cosf(s.cam.tilt),sinf(s.cam.tilt)};
    Point axis{delta.y*eye.z-delta.z*eye.y,delta.z*eye.x-delta.x*eye.z,delta.x*eye.y-delta.y*eye.x};
    float norm=sqrtf(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
    if (norm<.01f)
        return;
    axis=axis*(1.f/norm);
    float haze=1.f+.86f*s.climate.fog+.32f*s.climate.rain+.42f*s.climate.dust;
    float alpha=power*dimmer*(spot?.355f:.115f)*haze;
    Vertex last[7];
    for(int i=0;i<=3;++i) {
        float t=i/3.f;
        Point mid=origin+delta*t;
        float r=.029f+width*t*distance/length*(spot?1.f:.79f);
        float strength=(1-.47f*t)/(1+1.17f*t);
        Vertex prev{};
        for (int j=0;j<=6;++j) {
            float v=(j-3)/3.f;
            float falloff=(1-v*v)*(1-v*v);
            Vertex current{mid+axis*(r*v),tint.alpha(alpha*falloff*strength)};
            if(i && j)
                ribbon(volume,last[j-1],last[j],current,prev);
            if(j)last[j-1]=prev;
            prev=current;
        }
        last[6]=prev;
    }
}
static void illuminate(Scene &s,const World &g,const Entity &e,const art::Instance &a) {
    if (!s.climate.enabled || !e.ready() || e.stats().infantry() ||
        (!e.building() && (dimmer<.005f || e.disabled)) ||
        !radiance::visible(s,g,a.pos) || e.hidden || (e.submarine() && g.map.advanced))
        return;
    Plume bulb(volume,s.cam);
    auto glare=[&](Point p,Color color,float r,float brightness) {
        if (!radiance::visible(s,g,p))
            return;
        float f=brightness*dimmer;
        bulb.puff(p,r*.32f,color.lit(1.55f).alpha(.94f*f));
        bulb.puff(p,r,color.alpha(.32f*f));
        if(s.closeView())
            bulb.puff(p,r*1.6f,color.alpha(.14f*f),.11f);
    };
    const Color tungsten(0xffb453), daylight(0xe0edff);
    if (e.building()) {
        if (a.stage<.98f)
            return;
        bool powered=!a.blackout && dimmer>.005f;
        bool small=!e.stats().radius;
        float w=small?.51f:1.33f;
        // Lamps at the two approach corners. Put the light source at the
        // end of its bracket so both color and shadow follow the same post.
        Model fixture(s.actors,a.pos);
        Color lamp=e.kind==Pad || e.kind==Pier ? Color(0x78cfff) : tungsten;
        if (!small)
            for(float sign:{-1.f,1.f}) {
                Point foot{sign*w,sign*w,0},lateral{.15f*sign,0,0};
                Point lens=foot+lateral+Point{0,0,.78f};
                if (!radiance::visible(s,g,a.pos+lens))
                    continue;
                fixture.cone(foot.x,foot.y,0,.072f,.057f,.15f,0x393b42,6);
                fixture.beam(foot,foot+Point{0,0,.83f},.023f,0x47505a);
                fixture.beam(foot+Point{0,0,.79f},lens,.024f,0x565453);
                fixture.box(lens.x,lens.y,.75f,.135f,.083f,.076f,0x4a5052);
                if (!powered)
                    continue;
                Point p=a.pos+lens;
                glare(p+Point{0,0,-.047f},lamp,.28f,1.1f);
                pool(p+lateral*1.9f,{1,0},1.82f,1.58f,lamp,.66f);
                pool(p,{1,0},.71f,.62f,lamp,.29f);
            }
        if (powered)
            pool(a.pos,{1,0},w*1.91f,w*1.93f,lamp,small?.19f:.31f);
        // Swivelling floodlights watch the approaches to high-value sites.
        if (e.kind==Hub || e.kind==Gun || e.kind==Pier || e.kind==Pad) {
            float sign=cx(g.map.home[e.side]) < Width/2 ? 1.f : -1.f;
            Point foot{sign*w,-sign*w,0};
            float h=small?.91f:1.51f;
            Point axis=a.pos+foot+Point{0,0,h};
            if (!radiance::visible(s,g,axis))
                return;
            float clock=s.reduceMotion || a.blackout ? 0.f : s.climate.seconds;
            float angle=(sign>0 ? -.66f : Pi-.66f)+.96f*sinf(.47f*clock+a.seed*15.48f);
            Point d{cosf(angle),sinf(angle),0};
            fixture.cone(foot.x,foot.y,0,.14f,.11f,.18f,0x323840,8);
            fixture.cone(foot.x,foot.y,0,.068f,.036f,h,0x4d565a,7);
            fixture.cone(foot.x,foot.y,.18f,.069f,.066f,.083f,0xe29133,7);
            fixture.cone(foot.x,foot.y,h-.11f,.096f,.091f,.115f,0xa87438,8);
            auto head=foot+Point{0,0,h};
            fixture.beam(head-d*.072f,head+d*.15f,.084f,0x434952);
            if (!powered)
                return;
            Point aperture=axis+d*.17f;
            glare(aperture,daylight,.32f,1.24f);
            cone(s,g,aperture,d,4.62f+.46f*sinf(clock*.56f+a.seed*8.1f),.70f,daylight,.81f,e.id,true);
        }
        return;
    }
    if (a.stage<.95f || s.exitProgress(e)<.70f)
        return;
    Point along{cosf(a.yaw),sinf(a.yaw),0}, across{-along.y,along.x,0};
    const auto &mesh=art::models[a.slot];
    auto mount=[&](Point q) {
        // Apply the same sprung hull transform as the mesh vertex shader.
        auto turn=[](float &x,float &y,float angle){
            float p=x*cosf(angle)-y*sinf(angle);
            y=x*sinf(angle)+y*cosf(angle);
            x=p;
        };
        float pivot=mesh.rig<20 ? 4.f : mesh.rig<26 ? 6.f : 0.f;
        q.z-=pivot;
        turn(q.x,q.z,a.ride.pitch);
        turn(q.y,q.z,a.ride.bank);
        q.z+=pivot+a.ride.spring;
        turn(q.x,q.y,a.yaw);
        return a.pos+q*a.scale;
    };
    if(e.kind==Boat || e.kind==Jet) {
        if(mesh.rig>=30)
            return;
        for(int i=0;i<2;++i) {
            auto tint=i?Color(0x56ffd4):Color(0xff3929);
            if (!mesh.lamps[i].y)
                continue;
            auto lamp=mount(mesh.lamps[i])+Point{0,0,.014f};
            glare(lamp,tint,.14f,.88f);
            if(e.kind==Boat)
                pool(lamp,along,.91f,.64f,tint,.18f);
        }
        return;
    }
    float power=.79f+.15f*a.speed;
    for(int i=0;i<2;++i) {
        float sign=i?-1.f:1.f;
        if(mesh.lamps[i].y) {
            Point lens=mount(mesh.lamps[i])+along*.014f;
            glare(lens,0xffedbb,.17f,1.12f);
            cone(s,g,lens,along+across*(.032f*sign),2.87f+.32f*a.speed,.69f,0xffdf99,power,e.id,false);
        }
        if(mesh.lamps[i+2].y) {
            Point rear=mount(mesh.lamps[i+2])-along*.012f;
            glare(rear,0xff3617,.106f,.63f);
            pool(rear,along,.50f,.35f,0xf82d09,.145f);
        }
    }
}
} // namespace night
