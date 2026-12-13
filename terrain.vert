#version 120
// Relief is in projected pixels. Preserve the map's original cliff profiles,
// command grid and footprints. Displacement only on open grass and water.
uniform sampler2D source;
uniform vec2 size,offset;
uniform vec3 lens;
uniform float time;
varying vec2 uv;
varying vec2 roughNormal;
void main(){
    uv=gl_Vertex.xy;
    vec2 p=uv*size;
    vec2 samplePoint=p/lens.z+lens.xy;
    vec2 world=samplePoint+offset;
    vec4 a=texture2DLod(source,samplePoint/size,0.);
    vec3 b=texture2DLod(source,(samplePoint+vec2(3.,-3.))/size,0.).rgb;
    vec3 c=texture2DLod(source,(samplePoint-vec2(3.,-3.))/size,0.).rgb;
    float mask=1.-smoothstep(.106,.25,length(a.rgb-b)+length(a.rgb-c));
    mask*=(1.-step(.2,a.a))*smoothstep(.11,.38,length(a.rgb));
    mask*=smoothstep(0.,13.,min(min(p.x,p.y),min(size.x-168.-p.x,size.y-32.-p.y)));
    float water=smoothstep(.04,.11,a.b-a.r)*smoothstep(.018,.07,a.b-a.g)*mask;
    float land=smoothstep(.066,.16,a.g-a.b)*smoothstep(-.06,.016,a.g-a.r)*mask;
    vec2 u=world*vec2(.065,.127);
    float sw=u.x*.78+u.y*1.61+time*1.51;
    float chop=u.x*1.83-u.y*.58-time*1.08;
    float wave=.72*sin(sw)+.38*cos(chop);
    float turf=sin(u.x+.54*cos(u.y))*cos(u.y*.7)*.6+.24*sin(u.x*.6-u.y*1.5);
    roughNormal=vec2(cos(sw),-sin(chop))*water+vec2(cos(u.x)*cos(u.y*.7),-sin(u.x)*sin(u.y*.7))*land;
    p.y-=lens.z*(wave*water*.73+turf*land*.64);
    gl_Position=vec4((2.*p/size-1.)*vec2(1.,-1.),0.,1.);
}
