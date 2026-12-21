// Tideline's color, depth and reflection passes run the same vertex rig.
// pose.zw are per-kind channels, independent of camera and screen size.
#define TIDELINE_RIG 1
uniform vec4 weather, climateDust, solar, roadPatch;

void hangarLift(inout vec3 q, inout vec3 n, vec3 pin) {
    // Run the slats up and round a circular header onto a horizontal rail.
    // Use arc length on the bend so the slats keep their spacing.
    float advance = smoothstep(0.,1.,drive.x) * (pin.z-1.35);
    float excess = q.z + advance - pin.z;
    if(excess <= 0.) {q.z += advance; return;}
    const float radius=.82;
    float theta = min(1.57079633, excess / radius);
    mat2 turn = rot(theta);
    q.xz = pin.xz + turn * vec2(radius + q.x-pin.x,0.) -
        vec2(radius + max(0.,excess-1.57079633*radius),0.);
    n.xz = turn * n.xz;
}

void loadingBay(inout vec3 q, inout float part) {
    float power = (1.-operation.y)*smoothstep(.88,1.,drive.w)*smoothstep(.08,.27,integrity);
    if(part==97.) {
        // Treadmill ribs travel one pitch at a time along the vehicle lane.
        q.x += mod((1.65*10./6.2831853)*ride.w,1.65) * drive.x;
    } else if(part==98.) {
        // The strips light up in pairs along the exit before a rollout.
        float phase=fract(.72*clockTime-.044*q.x+variation);
        if(power<.5 || max(drive.y,drive.x)<.16)mat=49.;
        else if(mat==15. && phase<.32)mat=13.;
    } else if(part==99.) {
        float clampStroke = (1.-smoothstep(.0,.31,drive.x)) * drive.y * power;
        q.y -= axle.y/256.*clampStroke*(2.78+1.18*cos(4.53*clockTime+variation*6.28));
        if(power<.5 && mat==15.)mat=49.;
    }
    // Inherit the wall's deployment, damage and collapse transform.
    part=62.;
}

void runningGear(inout vec3 q, float part, vec3 hub, float travel) {

    // Roll over a terrain profile sampled at each axle. For the linked belt
    // evaluate the same profile along the lower run and slacken the return.
    float x = part==11. ? hub.x : q.x;
    float lane = sign(q.y);
    vec2 terrain=roadPatch.xy+lane*roadPatch.zw;
    q.z+=terrain.x+terrain.y*x;
    if(pose.w<=.001)return;
    float at = travel + x + lane*6.7 + 23.*variation;
    float bump = .21+.13*sin(.39*at)+.08*sin(.93*at+.74*lane);
    if(part==12.) {
        float top = smoothstep(2.,6.,q.z);
        bump = mix(bump,.11*sin(.78*x-.25*travel)-.13,top);
    }
    q.z += pose.w*bump;
}

void canopyWind(inout vec3 q, inout vec3 normal, vec2 root, float bend) {
    // Tree trunks follow the broad front; frond tips lag and flutter.
    // The same prevailing wind advects cloud shadows over the field.
    vec2 air=vec2(.19,.12), wind=normalize(air);
    vec2 drift=root-clockTime*air;
    float gust=.5+.5*sin(dot(drift,vec2(.88,.72)));
    float pulse=sin(1.93*clockTime+dot(root,vec2(.56,.47))-.032*q.z);
    float angle=dot(root,vec2(1.61,3.09));
    float tip=smoothstep(2.,14.,length(q.xy))*bend;
    float flutter=sin(3.37*clockTime+angle+.36*q.x)+.37*sin(6.16*clockTime-.42*q.y+angle);
    float motion=pose.z;
    float trunk=bend*motion*(.38+.84*gust)*(.78*pulse+.92);
    float flex=tip*motion*(.48+.65*gust)*(kind>=82.?1.8:1.1);
    if(solar.z>.5){
        // A loaded trunk bends more slowly than the leaves on its crown.
        // Use the same rest point for all passes, including ground shadows.
        float blast=weather.z*weather.z;
        float front=sin(2.89*climateDust.w-dot(root,wind)*.82+.026*q.z);
        float lag=sin(4.37*climateDust.w-.63*angle-.072*q.z);
        trunk+=blast*motion*bend*(2.01+.98*front+.51*lag);
        flex*=1.+1.38*blast;
        q.xy+=vec2(-wind.y,wind.x)*motion*bend*blast*.64*lag;
        q.z-=bend*motion*blast*.88;
    }
    q.xy+=wind*(trunk+flex*.82*flutter);
    q.z+=flex*(.48*flutter-.25*gust);
    // Blast impulse and the short bow wave ahead of heavy vehicles.
    vec2 impulse=ride.xy;
#ifdef GL_ARB_draw_instanced
    if(treeBatch)impulse=treePick.xy;
#endif
    q.xy+=impulse*bend;
    normal.xy+=wind*(.06*trunk+.087*flex*flutter);
}

// The grove pass shares a mesh and motion channels. Vary root, scale,
// yaw and local impulses independently for each tree in the draw.
float fieldUnitScale() {
#ifdef GL_ARB_draw_instanced
    if(treeBatch)return canopy[gl_InstanceIDARB*3].x;
#endif
    return unitScale;
}
