// Color atlas quadrants are sampled with mirrored coordinates. Keep
// derivatives continuous within each tile and leave a border at mip edges.
R"(#version 120
uniform float clock,field,quality;
uniform sampler2D chart,atlas,habitat;
uniform vec2 eyeDir;
varying vec3 v;
varying vec4 tone;
const vec2 extent=vec2(64.,44.);
float hash(vec2 p){
 vec3 a=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
 a+=dot(a,a.yzx+33.33);
 return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
 vec2 f=fract(p),i=floor(p); f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1.,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
vec3 material(vec2 p,vec2 quadrant){
 vec2 uv=abs(fract(p*.5)-.5)*.962+.0095;
 return texture2D(atlas,uv+quadrant*.5).rgb;
}
float grain(vec3 a){return dot(a,vec3(.27,.56,.17));}
vec3 cliff(vec3 p){
 vec2 q=vec2(p.x*.63+p.y*.42,p.z*1.26-p.y*.22);
 vec3 rock=material(q*.28,vec2(0,1));
 vec3 cap=material(p.xy*.24,vec2(0,1));
 float upward=abs(normalize(cross(dFdx(p),dFdy(p))).z);
 float strata=noise(q*vec2(2.,17.))*.16+.91;
 vec3 stone=mix(rock,cap,smoothstep(.5,.98,upward));
 vec3 face=tone.rgb*(.37+1.36*stone)*strata*(.69+.39*smoothstep(.04,.92,p.z));
 float moss=smoothstep(.4,.74,noise(p.xy*2.)+.15*upward)*smoothstep(.45,1.,p.z);
 return face*mix(vec3(1.),vec3(.76,.99,.53),moss);
}
vec3 water(vec2 p,vec3 sand,float sea,float depth,float n){
 vec2 wind=vec2(.88,.47);
 vec2 q=vec2(dot(p,wind),dot(p,vec2(-wind.y,wind.x)));
 float t=clock;
 float swell=noise(q*vec2(1.7,5.9)+vec2(t*.42,-t*.77)+n);
 float wave=noise(q*vec2(4.6,18.)+vec2(-t*.63,t*1.54)+swell*2.1);
 float glint=noise(q*vec2(8.1,27.)+vec2(t,-t*1.81)+swell*1.7);
 float d=clamp(depth+.16*(n-.5),0.,1.);
 vec3 blue=mix(vec3(.125,.728,.655),vec3(.022,.235,.355),sqrt(d));
 blue+=vec3(.11,.195,.208)*(.79*swell+.77*wave+.54*glint-1.);
 float shine=.37+.63*pow(abs(dot(eyeDir,wind)),3.);
 blue+=vec3(1.,.99,.92)*smoothstep(.65,.91,.49*wave+.51*glint)*shine*.67;
 if(skyField.w>1.5){
  // Small wind-aligned glints sit above display white. Direct sun in
  // the reflection direction has a larger, warmer specular response.
  float fleck=smoothstep(.72,.918,.53*wave+.47*glint);
  blue+=vec3(1.,.958,.821)*fleck*(.33+.85*skyView.z);
  blue*=vec3(.945,.962,1.037);
 }
 float breaker=clamp(sea+(.47-wave)*.28,0.,1.);
 float foam=(1.-smoothstep(.06,.29,abs(breaker-.455)))*(.4+.64*glint);
 foam+=smoothstep(.71,.92,wave)*.5*(1.-d);
 blue=mix(blue,vec3(.91,1.,.97),clamp(foam,0.,1.));
 return mix(sand,blue,smoothstep(.21,.46,sea));
}
vec3 earth(vec2 p){
 float n=noise(.53*p)*.53+noise(2.3*p)*.32+noise(9.*p)*.15;
 vec2 jitter=vec2(noise(p*1.3),noise(p*1.2+6.))-.5;
 vec3 mask=texture2D(chart,(p+jitter*.24)/extent).rgb;
 vec4 area=texture2D(habitat,p/extent);
 vec2 q=mat2(.81,-.586,.586,.81)*p;
 vec3 turf=material(p*.13+jitter*.011,vec2(0));
 vec3 patch=material(q*.215,vec2(0));
 vec3 dirt=material(q*.138,vec2(1,0));
 float l=grain(dirt)-.55;
 float tufts=.68*grain(turf)+.32*grain(patch);
 vec3 grass=mix(vec3(.202,.346,.172),vec3(.64,.676,.304),smoothstep(.17,.82,n));
 grass*=mix(vec3(1.),.48+.84*mix(turf,patch,.29)+.68*tufts,quality);
 vec3 sand=vec3(.855,.743,.541)*(.84+.28*n+.64*l+.18*(tufts-.32));
 float beach=smoothstep(.01,.8,mask.g+mask.b+(tufts-.355)*.49);
 float sea=mask.b+sin(clock*1.53+p.x*1.23+p.y*1.72+n*4.)*.058;
 float damp=smoothstep(.025,.33,mask.b);
 vec3 ground=mix(grass,sand*(1.-.255*damp),beach);
 // Scree, shadow under canopies, scuffed ore beds.
 float debris=clamp(area.g*.8+area.b*.83,0.,1.);
 ground=mix(ground,dirt*vec3(.82,.87,.89),smoothstep(.08,.95,debris+.31*(n-.51)));
 ground*=1.-.41*area.g-.12*area.b;
 // Desaturate concrete and cut fine joints on the same world grid as buildings.
 float foundation=smoothstep(.28,.68,area.a+.3*(n-.5));
 vec2 seam=abs(fract(p)-.5);
 float joint=smoothstep(.467,.497,max(seam.x,seam.y));
 float slab=.39+.1*hash(floor(p))+.083*n+.35*l-.112*joint;
 ground=mix(ground,vec3(1.,.99,.925)*slab,foundation);
 if(skyField.w>1.5){
  // Sand turns darker near the wet edge and picks up the pale sky.
  float shore=damp*(1.-smoothstep(.22,.53,sea));
  ground=mix(ground,ground*vec3(.84,.93,1.04)+vec3(.028,.059,.084),shore);
  // Porous paving and tufts catch the light on their sun-facing edges.
  float relief=mix(tufts,grain(dirt),max(foundation,beach));
  vec2 gradient=vec2(dFdx(relief),dFdy(relief));
  vec2 dx=dFdx(p),dy=dFdy(p);
  vec2 key=vec2(.702,-.892);
  vec2 axis=vec2(dot(dx,key),dot(dy,key))/max(.0001,length(dx));
  float strength=mix(.69,.33,max(beach,foundation));
  ground*=1.-clamp(dot(gradient,axis)*strength,-.102,.102);
  ground*=mix(vec3(.963,1.,.967),vec3(1.02,.993,.94),n);
 }
 if(mask.r>.12){
  vec2 uv=p/extent;
  vec2 a=vec2(1./64.,0.), b=vec2(0.,1./44.);
  vec2 ends=vec2(texture2D(chart,uv+a).r+texture2D(chart,uv-a).r,
                 texture2D(chart,uv+b).r+texture2D(chart,uv-b).r);
  bool horizontal=ends.x>ends.y;
  float across=horizontal?p.y:p.x,along=horizontal?p.x:p.y;
  float off=abs(fract(across)-.5);
  float paint=(1.-smoothstep(.0,.034,.5-off))*step(fract(along*.67),.56);
  float curb=1.-smoothstep(.008,.034,abs(off-.28));
  vec3 asphalt=vec3(.265,.294,.311)*(.87+.25*n+.75*l+.14*(tufts-.38));
  asphalt+=(.26+.84*noise(p*24.))*(paint*vec3(.59,.454,.13)+curb*.084);
  ground=mix(ground,asphalt,smoothstep(.28,.62,mask.r));
 }
 if(mask.b>.0)ground=water(p,ground,sea,area.r,n);
 return ground;
}
void main(){
 vec3 c=tone.rgb;
 if(field>.5)c=earth(v.xy);
 else if(field<-.5&&tone.a>.99&&quality>.5)c=cliff(v);
 else c*=.97+.06*noise(v.xy*36.+v.z*43.)*quality;
 float fog=texture2D(chart,v.xy/extent).a;
 if(skyField.w>.5 && (field!=0. || tone.a>.99) && fog>.02){
  vec3 n=vec3(0.,0.,1.);
  if(field<.5){
   vec3 surface=cross(dFdy(v),dFdx(v));
   n=surface*inversesqrt(max(1.e-20,dot(surface,surface)));
  }
  float lit=sunVisibility(v)*daylight(v);
  vec3 key=mix(vec3(.532,.637,.783),vec3(1.075,1.015,.932),lit);
  c*=key;
  if(field<.5)c*=.89+.19*max(0.,dot(n,normalize(vec3(.702,-.892,1.))))*lit;
  c+=combatLight(v,n)*(.72+.66*c)*smoothstep(.44,.91,fog);
  c=airlight(c,v);
 }
 vec3 dark=vec3(.021,.044,.069);
 vec3 shaded=mix(dark,c*vec3(.46,.56,.66),smoothstep(.02,.42,fog));
 gl_FragColor=vec4(mix(shaded,c,smoothstep(.43,.99,fog)),tone.a);
})"
