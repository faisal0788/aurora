#version 450
layout(location=0) in vec2 uv;
layout(location=1) flat in vec4 tint;
layout(location=2) flat in float relation;
layout(location=0) out vec4 color;
void main() {
    float d=max(abs(uv.x),abs(uv.y));
    if(relation>1.5) d=abs(uv.x)+abs(uv.y)*.79;
    else if(relation>.5) d=max(uv.y,abs(uv.x)*1.92-uv.y*.82);
    vec3 c=tint.rgb*(.97-.10*uv.y);
    if(d>1.) c=vec3(.011,.034,.081);
    if(d>1.21) {
        if(tint.a<.5||abs(length(uv)-1.60)>.17) discard;
        c=vec3(1.);
    }
    color=vec4(c,1.);
}
