#version 120
attribute vec4 point,mixes;
attribute vec2 detail;
uniform vec4 pivot3,basis,climate;
uniform sampler2D sun;
uniform float invDistance,clockTime;
uniform vec2 view,window3,scroll;
uniform vec4 rising[8];
varying vec3 world,info;
varying vec4 biome;
uniform vec4 airPlane,sunWindow;
varying vec3 airCoord;
varying vec2 shade,sunUV;
void main(){
    world=point.xyz;biome=mixes;info=vec3(detail,point.w);
    if(point.w>13.5){
        if(point.w<15.5){
            float wind=sin(dot(mixes.xy,vec2(.037,.049))-clockTime*2.46);
            float flutter=sin(mixes.z+clockTime*4.1);
            world.xy+=mixes.w*vec2(-.91,.42)*(.63*wind+.21*flutter);
            if(climate.w>.5){
                vec2 root=mixes.xy*vec2(1.,.5)-vec2(0.,.8660254*point.z)-scroll;
                vec2 tap=.5+(root+(view-vec2(168.,32.))*.5-sunWindow.xy)*sunWindow.zw;
                float wear=texture2D(sun,vec2(tap.x,1.-tap.y)).b;
                float pressed=smoothstep(.04,.32,wear)*mixes.w;
                world.z-=1.68*pressed;
                world.xy+=vec2(-1.74,.78)*pressed;
            }
        }
    }else if(point.w>6.5){
        // A section that has just been placed grows out of the ground.
        for(int i=0;i<8;i++){
            vec2 d=abs(world.xy-rising[i].xy);
            if(rising[i].w>.5&&d.x+d.y<31.)world.z-=mixes.w*(1.-rising[i].z);
        }
    }
    vec3 d=world-pivot3.xyz;
    float along=dot(d.xy,basis.yx);
    vec2 pos=window3+pivot3.w*vec2(basis.x*d.x-basis.y*d.y,basis.z*along-basis.w*d.z);
    float depth=basis.w*along+basis.z*d.z;
    float w=1.-depth*invDistance;
    vec2 ndc=(2.*(pos-window3)/view+w*(2.*window3/view-1.))*vec2(1.,-1.);
    gl_Position=vec4(ndc,-depth/4096.,w);
    vec2 uv=(world.xy*vec2(1.,.5)-vec2(0.,.8660254*world.z)-scroll+(view-vec2(168.,32.))*.5)/view;
    shade=vec2(uv.x,1.-uv.y);
    sunUV=.5+(uv*view-sunWindow.xy)*sunWindow.zw*vec2(1.,-1.);
    airCoord=vec3((world.xy+world.z*airPlane.zw-airPlane.xy)*vec2(1.,-1.)/3072.+.5,world.z);
}
