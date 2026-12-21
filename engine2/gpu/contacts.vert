#version 450
struct Contact { vec4 loc; vec4 tint; };
layout(std430,set=0,binding=0) readonly buffer Contacts { Contact points[]; };
layout(location=0) out vec2 uv;
layout(location=1) flat out vec4 tint;
layout(location=2) flat out float relation;
void main() {
    Contact a=points[gl_InstanceIndex];
    const vec2 corners[6] = vec2[6](vec2(-1,-1),vec2(1,-1),vec2(-1,1),vec2(-1,1),vec2(1,-1),vec2(1,1));
    uv=corners[gl_VertexIndex]*1.92;
    vec2 pos=a.loc.xy+uv*a.loc.z;
    gl_Position=vec4(pos/vec2(32.,-22.)+vec2(-1.,1.),0.,1.);
    tint=a.tint;
    relation=a.loc.w;
}
