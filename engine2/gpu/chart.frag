#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 color;
layout(std430,set=2,binding=0) readonly buffer Ground { vec4 cells[]; };
vec4 sampleCell(ivec2 k) {
    ivec2 q=clamp(k,ivec2(0),ivec2(63,43));
    return cells[q.y*64+q.x];
}
float grain(vec2 q) {
    vec3 a=fract(q.xyx*vec3(.1031,.11369,.13787));
    a+=dot(a,a.yzx+19.19);
    return fract((a.x+a.y)*a.z);
}
float noise(vec2 p) {
    vec2 a=floor(p),t=smoothstep(vec2(0.),vec2(1.),fract(p));
    return mix(mix(grain(a),grain(a+vec2(1,0)),t.x),
               mix(grain(a+vec2(0,1)),grain(a+vec2(1,1)),t.x),t.y);
}
float water(vec4 k) {return float(k.x==1. && k.y>0.);}
float heightOf(vec4 k) {return k.y==0. ? 0. : k.z*.15+float(k.x==4.)*.7+float(k.x==5.)*.29-water(k)*.68;}
float road(vec4 k) {return float(k.x==3. && k.y>0.);}
void main() {
    vec2 p=uv*vec2(64.,44.);
    float aa=max(fwidth(p).x,.018);
    ivec2 q=ivec2(p);
    vec4 k=sampleCell(q);
    vec2 local=fract(p)-.5;
    vec3 unknown=vec3(.026,.061,.108);
    if(k.y==0.) {
        color=vec4(unknown+smoothstep(.4,.5,abs(fract((p.x+p.y)*.75)-.5))*.012,1.);
        return;
    }
    vec4 l=sampleCell(q-ivec2(1,0)),r=sampleCell(q+ivec2(1,0));
    vec4 u=sampleCell(q-ivec2(0,1)),d=sampleCell(q+ivec2(0,1));
    // Unexplored neighbors are not shorelines or cliff faces. Extend the last
    // known material for edge lighting without sampling hidden terrain.
    if (l.y==0.) l=k;
    if (r.y==0.) r=k;
    if (u.y==0.) u=k;
    if (d.y==0.) d=k;
    vec4 edges=smoothstep(vec4(.055),vec4(.57),vec4(-local.x,local.x,-local.y,local.y));
    vec4 wet=vec4(water(l),water(r),water(u),water(d));
    vec4 grades=vec4(heightOf(l),heightOf(r),heightOf(u),heightOf(d))-heightOf(k);
    float ridge=dot(grades*edges,vec4(-.48,.36,-.57,.39));
    float land=noise(p*.61),variation=noise(p*3.3),salt=grain(floor(p*15.))-.5;
    vec3 c=mix(vec3(.16,.285,.218),vec3(.35,.459,.242),.65*land+.35*variation);
    if(k.x==1.) {
        float bank=dot(edges,1.-wet);
        float shallows=smoothstep(.015,1.,bank+.13*variation);
        c=mix(vec3(.038,.154,.253),vec3(.065,.578,.624),shallows);
        float crest=sin(14.*p.y+2.8*sin(p.x*1.4)+variation*3.);
        c+=vec3(.065,.15,.164)*smoothstep(.75,1.,crest)*(.27+.65*variation);
        c+=vec3(.24,.37,.347)*smoothstep(.72,.92,bank+.127*variation);
    } else if(k.x==2.) {
        c=mix(vec3(.553,.452,.282),vec3(.844,.745,.504),variation*.35+.65*land);
        c+=vec3(.125,.146,.120)*smoothstep(.43,.91,dot(edges,wet));
    } else if(k.x==3.) {
        // Road connections only sample discovered neighbors.
        vec2 horiz=vec2(road(l),road(r)),vert=vec2(road(u),road(d));
        float across=length(local-vec2(clamp(local.x,-.5*horiz.x,.5*horiz.y),0.));
        float along=length(local-vec2(0.,clamp(local.y,-.5*vert.x,.5*vert.y)));
        float offset=min(along,across);
        vec3 asphalt=vec3(.34,.392,.403)+.05*variation;
        asphalt+=vec3(.32,.257,.142)*(1.-smoothstep(.019,.019+aa,offset))
                 *step(.34,fract((p.x+p.y)*2.));
        asphalt+=.145*(1.-smoothstep(.015,.015+aa,abs(offset-.303)));
        c=mix(c,asphalt,1.-smoothstep(.31,.36+aa,offset));
    } else if(k.x==4.) {
        float face=noise(p*2.18+land);
        c=vec3(.378,.363,.318)+.19*face-.12*step(.51,face);
        c+=.085*(1.-smoothstep(.01,.085,abs(face-.51)));
    } else if(k.x==5.) {
        vec2 tree=fract(p*3.)-.5;
        float height=grain(floor(p*3.));
        c=vec3(.055,.145,.122);
        c+=vec3(.09,.236,.103)*(.55+.45*height)*(1.-smoothstep(.27,.49,length(tree)))
           *(1.-dot(tree,vec2(.47,.72)));
    } else if(k.x==6.) {
        vec2 gem=abs(fract(p*3.)-.5);
        float facet=grain(floor(p*3.));
        c=vec3(.074,.393,.374)+vec3(.33,.51,.425)*(.5+.52*facet)
          *(1.-smoothstep(.29,.49,gem.x+gem.y*.82));
    }
    float region=floor(k.w*.25);
    k.w=mod(k.w,4.);
    if(region==5. && k.x!=3. && k.x!=6.){
        if(k.x==1.)c*=vec3(.73,.91,1.15);
        else if(k.x==5.)c=mix(c,vec3(.39,.59,.66),.65);
        else c=mix(c,vec3(.74,.83,.90),.68+.19*variation);
    }else if(k.x==0.){
        if(region==1. && min(p.x,64.-p.x)>16.)c=mix(c,vec3(.48,.5,.5),.64);
        if(region==2.)c*=vec3(.76,1.14,1.06);
        if(region==6.)c=mix(c,vec3(.77,.62,.23),grain(floor(p/vec2(6.,4.)))*.71);
    }else if(region==4. && k.x==2.)c*=vec3(1.12,.89,.67);
    c*=1.+ridge+.07*salt;
    if(k.w==1.) c=vec3(.91,.70,.34);
    if(k.w==2.) c=mix(vec3(.45,.19,.14),vec3(.86,.46,.20),step(.54,fract((p.x+p.y)*2.)));
    if(k.y==1.) c=mix(unknown,c,.42);
    color=vec4(c,1.);
}
