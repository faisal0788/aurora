#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(std430,set=2,binding=0) readonly buffer Ground { vec4 cells[]; };
vec4 sampleCell(ivec2 k) {
    ivec2 q = clamp(k, ivec2(0), ivec2(63,43));
    return cells[q.y*64+q.x];
}
float grain(vec2 q) {
    vec3 a=fract(q.xyx*vec3(.1031,.11369,.13787));
    a+=dot(a,a.yzx+19.19);
    return fract((a.x+a.y)*a.z);
}
float water(vec4 k) {return k.x==1. && k.y>0. ? 1. : 0.;}
float heightOf(vec4 k) {return k.y==0. ? 0. : k.z*.15+float(k.x==4.)*.7+float(k.x==5.)*.29-water(k)*.68;}
void main() {
    vec2 p = uv*vec2(64.,44.);
    ivec2 q=ivec2(p);
    vec4 k=sampleCell(q);
    vec2 local = fract(p)-.5;
    vec3 unknown=vec3(.026,.061,.108);
    float salt=grain(floor(p*8.));
    if(k.y==0.) {
        float stripe=step(.84,fract((p.x+p.y)*1.45));
        color=vec4(unknown+stripe*.013,1.);
        return;
    }
    vec4 l=sampleCell(q-ivec2(1,0)),r=sampleCell(q+ivec2(1,0));
    vec4 u=sampleCell(q-ivec2(0,1)),d=sampleCell(q+ivec2(0,1));
    vec4 edges=smoothstep(vec4(.10),vec4(.54),vec4(-local.x,local.x,-local.y,local.y));
    vec4 wet=vec4(water(l),water(r),water(u),water(d));
    float h=heightOf(k);
    vec4 grades=vec4(heightOf(l),heightOf(r),heightOf(u),heightOf(d))-h;
    float ridge=dot(grades*edges,vec4(-.65,.45,-.72,.55));
    float speckle=grain(vec2(q));
    vec3 c=mix(vec3(.164,.279,.255),vec3(.244,.350,.270),speckle);
    if(k.x==1.) {
        float bank=dot(edges,1.-wet);
        c=mix(vec3(.035,.137,.238),vec3(.044,.521,.599),.13+.58*bank+.055*speckle);
        float line=sin(13.*p.y+2.6*sin(p.x*2.)+sin(4.*p.y));
        c+=vec3(.06,.18,.19)*smoothstep(.9,1.,line)*(.4+.58*salt);
    } else if(k.x==2.) c=vec3(.60,.51,.32)+.045*speckle;
    else if(k.x==3.) c=vec3(.39,.45,.46)-.048*float(max(abs(local.x),abs(local.y))>.46);
    else if(k.x==4.) c=vec3(.395,.38,.342)+.08*speckle;
    else if(k.x==5.) c=vec3(.063,.203,.158)+vec3(.08,.12,.06)*grain(floor(p*3.));
    else if(k.x==6.) c=vec3(.20,.47,.38)+vec3(.14,.32,.27)*step(.58,grain(floor(p*3.)));
    c*=1.+ridge+.08*(salt-.5);
    if(k.w==1.) c=vec3(.91,.70,.34);
    if(k.w==2.) c=mix(vec3(.45,.19,.14),vec3(.86,.46,.20),step(.54,fract((p.x+p.y)*2.)));
    if(k.y==1.) c=mix(unknown,c,.42);
    color=vec4(c,1.);
}
