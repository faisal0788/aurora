// Color atlas quadrants are sampled with mirrored coordinates. Keep
// derivatives continuous within each tile and leave a border at mip edges.
R"(#version 120
uniform float clock,field,quality,aridity,biome;
uniform sampler2D chart,atlas,habitat,seaMirror,hullPressure,coastDistance;
uniform vec4 seaBox;
uniform float coastDetail;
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
// The country goes on past the playable border. Fold the authored tiles
// back on themselves so shores and roads continue instead of ending in a void.
vec2 fold(vec2 p){return extent-abs(extent-abs(p));}
float grain(vec3 a){return dot(a,vec3(.27,.56,.17));}
vec3 cliff(vec3 p){
 vec2 q=vec2(p.x*.63+p.y*.42,p.z*1.26-p.y*.22);
 vec3 rock=material(q*.28,vec2(0,1));
 // Break up the mirrored cap pattern with a second, oblique exposure.
 vec2 skew=mat2(.83,-.56,.56,.83)*p.xy;
 float bed=noise(skew*.57);
 vec3 cap=mix(material(p.xy*.24,vec2(0,1)),material(skew*.37+bed*.082,vec2(0,1)),.25+.51*bed);
 float upward=abs(normalize(cross(dFdx(p),dFdy(p))).z);
 float strata=noise(q*vec2(2.,17.))*.21+.875;
 float joint=fract(.85*q.x+1.71*q.y+.25*bed+.46*grain(rock));
 strata*=.92+.14*smoothstep(.09,.46,joint);
 // Surface-parallel iron seams and bleached capstone fractures.
 float groove=smoothstep(.25,.50,grain(cap))*(1.-smoothstep(.049,.14,abs(joint-.52)));
 strata*=1.+.135*groove;
 vec3 stone=mix(rock,cap,smoothstep(.5,.98,upward));
 vec3 face=tone.rgb*(.37+1.36*stone)*strata*(.69+.39*smoothstep(.04,.92,p.z));
 float moss=smoothstep(.42,.78,noise(p.xy*.98)+.13*upward)*smoothstep(.6,1.4,p.z);
 float dry=max(0.,aridity);
 float seam=noise(skew*vec2(.61,1.87)+.39*p.z);
 float oxide=smoothstep(.29,.68,.61*bed+.39*seam);
 vec3 basalt=mix(vec3(.48,.481,.513),vec3(1.09,.75,.571),oxide);
 face*=mix(vec3(1.),basalt,dry);
 face*=.93+.11*bed+.052*noise(q*vec2(.87,32.)+bed);
 if(biome==5.){
  float snow=smoothstep(.42,.83,upward+.19*bed-.08);
  return mix(face*vec3(.72,.88,1.12),vec3(.76,.88,.97)*(.86+.26*grain(cap)),snow);
 }
 if(biome==4.)return face*vec3(1.21,.91,.65)*(.92+.17*strata);
 return face*mix(vec3(1.),vec3(.735,.850,.600),.82*moss*(1.-dry));
}
// Wave slopes are anchored in world metres. Filter the shorter capillaries
// as the camera pulls out so the sun path does not break into moving pixels.
vec3 water(vec2 p,vec3 sand,float sea,float depth,float n){
 vec2 wind=vec2(.884,.467), crosswind=vec2(-wind.y,wind.x);
 vec2 q=vec2(dot(p,wind),dot(p,crosswind));
 float t=clock;
 float qualityMask=step(1.5,skyField.w);
 float footprint=max(length(dFdx(p)),length(dFdy(p)));
 float fine=(1.-smoothstep(.024,.102,footprint))*coastDetail;
 float broad=noise(q*vec2(.47,.89)+vec2(-.047,.17)*t+n*.72);
 // Crests lie across the wind and are only a little longer than they are
 // apart. Stretching the noise further reads as motion blur, not water.
 vec2 bend=vec2(broad,noise(q*.63+17.))*1.5;
 float swell=noise(q*vec2(2.55,1.62)+vec2(-t*.62,t*.13)+bend);
 float wave=noise(mat2(.94,.34,-.34,.94)*q*vec2(6.7,4.7)+vec2(-t*1.17,t*.31)+swell*1.3+bend);
 float glint=.5;
 if(coastDetail>.0)glint=mix(.5,noise(mat2(.91,-.41,.41,.91)*q*vec2(15.6,11.4)+vec2(-t*1.7,t*.6)+wave*1.2+swell),fine);
 float d=clamp(depth+.087*(n-.5)+.052*(broad-.44),0.,1.);
 // A sandy floor remains visible through the shallow rim. The red
 // wavelengths disappear first as the optical path through water grows.
 vec3 bed=sand*vec3(.51,.99,1.12);
 float lightNet=abs((swell-.5)+.64*(wave-.5)+.21*sin(dot(p,vec2(5.,7.))-.9*t));
 bed+=vec3(.054,.109,.082)*(1.-smoothstep(.015,.1,lightNet))*qualityMask*fine;
 vec3 lagoon=mix(vec3(.070,.470,.468),vec3(.018,.132,.205),smoothstep(.04,.86,d));
 vec3 blue=mix(lagoon,bed,vec3(.54,.80,.95)*exp2(-vec3(25.,13.5,8.6)*(d+.028)));
 blue+=vec3(.048,.134,.136)*(broad-.5);
 // Render moving boats and nearby visible structures into a planar
 // reflection target. Disturb it with a signed wake at the waterline.
 vec2 uv=.5+(p-seaBox.xy)*seaBox.z;
 vec3 bow=vec3(0.);
 vec2 slope=wind*(.25*(swell-.5)+.27*(wave-.5)+.13*(glint-.5))
           +crosswind*(.12*(broad-.5)+.11*(wave-.5)+.13*(glint-.5));
 // Cross two moving wave trains in deeper water. The longer fronts
 // rise steeply on their lee side and tear into scattered whitecaps.
 float gale=weather.w;
 float caps=0.;
 if(gale>.001){
  float height=clamp(.25+1.24*d,.15,1.);
  float first=2.47*q.x-.92*q.y-2.94*t+2.13*broad+.46*swell;
  float second=2.91*q.x+1.88*q.y-3.93*t+1.31*swell;
  float a=sin(first),b=sin(second);
  float crest=.58*a+.31*b+.41*(wave-.5)+.26*(swell-.5);
  float steep=gale*height;
  slope*=1.+.83*steep;
  slope+=steep*(wind*(.145*cos(first)+.094*cos(second))+crosswind*(.063*a-.107*b));
  caps=steep*smoothstep(.44,.89,crest)*(.26+.76*glint)*smoothstep(.28,.62,swell+.33*(wave-.5));
  blue*=mix(vec3(1.),vec3(.55,.73,.88),steep);
  blue+=vec3(.058,.103,.11)*steep*(crest+.08);
 }
 vec4 reflection=vec4(0.);
 if(seaBox.z>0.){
  float visible=coastDetail*smoothstep(.44,.88,texture2D(chart,p/extent).a);
  bow=texture2D(hullPressure,uv).rgb*visible;
  float pressure=bow.r-bow.g;
  slope+=pressure*(.16*wind+.21*crosswind);
  reflection=texture2D(seaMirror,uv+seaBox.z*(slope*.56+.083*(broad-.5)));
  reflection*=visible;
 }
 vec2 key=mix(vec2(-.618,.785),-sunAxis.xy/max(.01,length(sunAxis.xy)),solar.z);
 float sunPath=pow(max(0.,dot(eyeDir,key)),3.);
 float angle=clamp(seaBox.w-dot(slope,eyeDir),.01,1.);
 float fresnel=.042+.958*pow(1.-angle,4.);
 float scatter=clamp(.5+1.88*dot(slope,key),0.,1.);
 vec3 sky=mix(vec3(.235,.452,.640),vec3(.690,.800,.880),scatter);
 if(coastDetail>.0){
  // Broad sky bands follow tilted swell normals. The stretched strip on
  // the sun-facing side also appears under an overcast sky, more weakly.
  float band=smoothstep(.43,.92,scatter+.38*(swell-.5));
  float ray=coastDetail*sunPath*(1.-.78*overcast());
  float glitter=band*(.48+.52*glint);
  blue*=mix(vec3(1.),vec3(.71,.91,.96),coastDetail*d);
  blue+=vec3(.085,.114,.137)*coastDetail*(glitter-.26);
  blue+=vec3(.19,.145,.094)*ray*glitter;
  sky+=vec3(.24,.18,.12)*ray*band;
 }
 blue=mix(blue,sky,.056+.79*fresnel);
 blue+=vec3(.082,.120,.140)*(scatter-.50);
 float coverage=clamp(.61+.44*fresnel+.095*(swell-.5),.4,.95);
 blue=blue*(1.-coverage*reflection.a)+coverage*reflection.rgb*vec3(.68,.87,.98);
 // Restrained specular response except in the direction of the sun.
 float sparkle=.43*wave+.35*glint+.22*swell;
 float crest=smoothstep(.71,.93,sparkle+.094*(scatter-.5));
 // Only facets that mirror the sun flash. Break them into short dashes at
 // pixel scale, or they merge into white streaks across open water.
 float facet=mix(.42,smoothstep(.40,.86,noise(q*vec2(33.,25.)+vec2(-t*2.6,t*1.1))),fine);
 blue+=vec3(1.,.956,.813)*crest*facet*(.10+sunPath*(.62+.26*qualityMask))*(.30+.70*fine);
 float pressureFoam=caps*(.59+.67*wave)+bow.b*(.42+.87*wave)+.14*bow.r;
 blue+=vec3(.056,.141,.169)*(bow.r-bow.g);
 // Parallel shore breaks travel up the depth gradient, shed irregular
 // foam, then dissolve into the soft moving edge on wet sand.
 float breakers=sea+.082*gale*sin(2.89*t+4.12*q.x+2.3*broad)+.15*(wave-.52)+.064*(glint-.5)+.06*(swell-.5);
 float swash=1.-smoothstep(.02,.23,abs(breakers-.392));
 float lace=smoothstep(.21,.71,.6*glint+.40*wave);
 float froth=(.31+.58*lace)*swash*(1.+.49*gale);
 float phase=depth*48.+sea*2.37+1.42*(broad-.5)+1.53*t+.62*gale*sin(2.94*t);
 float runup=smoothstep(.60,.998,sin(phase)+.31*(wave-.5));
 froth+=runup*smoothstep(.48,.83,sea)*(1.-smoothstep(.018,.232,d))
         *(.12+.52*lace)*smoothstep(.26,.64,swell);
 froth+=.31*smoothstep(.73,.97,wave)*smoothstep(.44,.7,glint)*(1.-d);
 if(biome==5.)blue=mix(blue,vec3(.075,.26,.46)+vec3(.41,.34,.28)*blue,.76);
 if(biome==1.)blue*=vec3(.85,.76,1.02);
 blue=mix(blue,vec3(.86,.935,.95),clamp(froth+pressureFoam,0.,.92));
 return mix(sand,blue,smoothstep(.18,.397,breakers));
}
// A continuous film dampens the rough aggregate. Water fills lower patches
// first, with a narrow saturated rim. The same planar target that reflects
// ships holds grounded roadside subjects on High and Ultra.
vec4 roadImage=vec4(0.);
vec3 rainFilm(vec3 base,vec2 p,float level,float roughness,float hard){
 float wet=weather.x;
 float film=step(1.5,skyField.w);
 float puddle=smoothstep(.612-.052*film,.698-.035*film,level-.52*(1.-wet))*hard;
 vec2 q=p-vec2(.13,.082)*climateDust.w;
 float chop=noise(q*6.9);
 float turbulence=weather.y*(.35+.65*weather.z);
 vec2 slope=vec2(chop-.5,roughness-.5)*(.028+.096*turbulence);
 // A droplet deflects both the reflected architecture and the pale
 // strip of sky. Filter the ring out as its diameter falls below a pixel.
 if(skyField.w>2.5 && puddle>.013 && turbulence>.01){
  vec2 point=mat2(.8,-.6,.6,.8)*p*4.1;
  vec2 tile=floor(point);
  float seed=hash(tile);
  float cycle=seed*7.71+climateDust.w*(.34+.66*seed);
  vec2 jitter=vec2(hash(tile+floor(cycle)),hash(tile-floor(cycle)-7.));
  vec2 offset=fract(point)-.5+.45*(jitter-.5);
  float age=fract(cycle)*2.3;
  float r=length(offset);
  float band=r-.027-age*.213;
  float alive=1.-smoothstep(.19,1.,age);
  float ripple=(1.-smoothstep(.009,.064,abs(band)))*alive*coastDetail*turbulence;
  slope+=offset/max(.025,r)*ripple*.061;
 }
 vec2 sight=-sunAxis.xy/max(.01,length(sunAxis.xy));
 float path=pow(max(0.,dot(eyeDir,sight)),5.);
 float angle=clamp(seaBox.w-dot(eyeDir,slope),0.,1.);
 float fresnel=.065+.87*pow(1.-angle,3.);
 float shimmer=smoothstep(.55,.85,.73*chop+.27*roughness);
 vec3 reflection=mix(vec3(.251,.398,.534),vec3(.655,.804,.892),.48+.47*path+.53*slope.y);
 reflection+=vec3(.48,.44,.38)*path*shimmer*(1.-.88*weather.w);
 if(seaBox.z>0. && hard>.01){
  vec2 uv=.5+(p-seaBox.xy+slope*(1.-.61*puddle))*seaBox.z;
  vec4 nearby=texture2D(seaMirror,uv);
  if(skyField.w>2.5){
   // Stretch reflections along the incidence direction where the film
   // breaks over coarse aggregate. Leave its core sharp.
   vec2 smear=eyeDir*seaBox.z*(.022+.076*roughness+.092*(1.-puddle));
   nearby=.64*nearby+.18*(texture2D(seaMirror,uv+smear)+texture2D(seaMirror,uv-smear));
  }
  float show=coastDetail*smoothstep(.44,.88,texture2D(chart,p/extent).a);
  // The mirror target already contains the sun and sky illumination.
  // Blend its premultiplied color after the receiving road was lit so
  // the reflected face does not acquire a second layer of rain and shade.
  float coverage=(.27*hard+.47*puddle+.13*fresnel)*show*wet;
  roadImage=nearby*coverage;
 }
 float rim=4.*puddle*(1.-puddle);
 vec3 soaked=base*vec3(.602,.663,.726)*(1.-.08*rim);
 soaked+=vec3(.033,.047,.071)*roughness;
 soaked+=vec3(.16,.161,.143)*shimmer*hard*(.17+.83*path);
 soaked=mix(soaked,reflection,clamp(puddle*(.45+.21*film+.24*fresnel)+hard*fresnel*.39,0.,.89));
 soaked+=vec3(.083,.119,.151)*rim*film*(.42+shimmer);
 return mix(base,soaked,wet);
}
vec3 earth(vec2 p){
 vec2 home=fold(p);
 vec4 soil=texture2D(coastDistance,home/extent);
 float n=soil.g;
 if(coastDetail>.0)n+=.13*coastDetail*(noise(9.*p)-.5);
 vec2 jitter=soil.ba-.5;
 vec3 mask=texture2D(chart,(home+jitter*.24)/extent).rgb;
 vec4 area=texture2D(habitat,home/extent);
 float coast=(soil.r-.5)*10.;
 coast+=.11*(n-.5)+.089*jitter.x;
 mask.b=clamp(.5+1.14*coast,0.,1.);
 vec2 q=mat2(.81,-.586,.586,.81)*p;
 vec3 turf=material(p*.13+jitter*.011,vec2(0));
 vec3 patch=material(q*.215,vec2(0));
 vec3 dirt=material(q*.138,vec2(1,0));
 float l=grain(dirt)-.55;
 // Anchor the finer grain to world coordinates. Fade detail out before
 // individual blades and gravel become subpixel during a camera move.
 float detail=coastDetail*(1.-smoothstep(.025,.073,max(fwidth(p).x,fwidth(p).y)));
 float grit=0.,blades=0.;
 if(detail>.001){
  grit=grain(material(q*.74,vec2(1.,0.)))-.55;
  blades=grain(material(p*vec2(.88,.57)+jitter*.019,vec2(0.)))-.37;
 }
 float tufts=.68*grain(turf)+.32*grain(patch)+detail*.36*blades;
 vec3 grass=mix(vec3(.236,.318,.170),vec3(.482,.520,.318),smoothstep(.12,.90,n));
 grass*=mix(vec3(1.),.39+1.09*mix(turf,patch,.29)+.68*tufts,quality);
 // Pockets of exposed loam follow the same sparse stands at all zooms.
 float loam=smoothstep(.64,.84,n+.30*jitter.x-.22*jitter.y+.26*(tufts-.37));
 grass=mix(grass,dirt*vec3(.978,.938,.79),loam*.61);
 grass*=1.+detail*clamp(.84*blades+.35*grit,-.13,.15);
 vec3 sand=vec3(.800,.722,.580)*(.84+.28*n+.64*l+.18*(tufts-.32));
 // Wind ripples flatten at the swash line. Filter the crests at distance.
 float phase=dot(p,vec2(21.,46.))+7.*n+3.2*jitter.x;
 float ripple=sin(phase)-.23*cos(2.*phase);
 sand*=1.+detail*clamp(.66*grit,-.09,.085);
 sand*=1.+.053*ripple*(1.-smoothstep(.7,2.7,fwidth(phase)));
 float heath=smoothstep(.25,.75,soil.g+.59*jitter.y);
 grass*=mix(vec3(.880,.965,1.06),vec3(1.012,.975,.930),heath);
 grass=mix(grass,grass*vec3(1.20,.874,.77)+vec3(.13,.048,.017),max(0.,aridity));
 grass*=mix(vec3(1.),vec3(.68,.95,1.24),max(0.,-aridity));
 float beach=smoothstep(.054,.82,mask.g+mask.b+(tufts-.38)*.93+.17*jitter.y);
 float sea=mask.b+sin(clock*1.26+p.x*.38+p.y*.53+n*1.8)*.068;
 float damp=smoothstep(-.86,-.18,coast+.17*jitter.y+.051*sin(clock*1.26+2.18*n));
 vec3 ground=mix(grass,sand*(1.-.38*damp),beach);
 // Region numbers match Region in sim.hpp. Work in map coordinates so
 // street paving, snow drifts and the crop rows stay fixed under rotation.
 if(biome==1.){
  vec2 q=min(home,extent-home);
  float curb=smoothstep(15.1,16.1,q.x)*smoothstep(4.,6.,q.y)*(1.-beach);
  vec2 edge=abs(fract(p*2.)-.5);
  float paving=.46+.08*hash(floor(p*2.))+.16*l-.09*smoothstep(.44,.49,max(edge.x,edge.y));
  ground=mix(ground,vec3(.99,1.,1.04)*paving,curb*.91);
 }else if(biome==2.){
  ground*=mix(vec3(.72,1.12,.94),vec3(1.08,1.10,1.14),beach);
 }else if(biome==3.){
  ground*=vec3(1.07,.93,.90);
 }else if(biome==4.){
  ground=mix(ground,vec3(.95,.655,.366)*(.82+.29*n+.23*l+.052*ripple*(1.-smoothstep(.7,2.7,fwidth(phase)))),beach*.79);
 }else if(biome==5.){
  float drift=.78+.22*n+.21*l+.09*tufts;
  ground=mix(vec3(.81,.91,.99)*drift,vec3(.46,.71,.82),beach*.58);
 }else if(biome==6.){
  vec2 q=p/vec2(6.,4.);
  float plot=hash(floor(q));
  vec2 edge=abs(fract(q)-.5);
  float fence=1.-smoothstep(.42,.5,max(edge.x,edge.y));
  float row=(plot>.5?p.y:p.x)*28.;
  float line=sin(row)*(1.-smoothstep(.6,2.8,fwidth(row)));
  vec3 crop=mix(vec3(.37,.55,.16),vec3(.89,.68,.25),plot)*(.84+.25*n+.12*line+.24*l);
  ground=mix(ground,crop,fence*(1.-beach)*.85);
 }
 // Scree, shadow under canopies, scuffed ore beds.
 float debris=clamp(area.g*.8+area.b*.83,0.,1.);
 ground=mix(ground,dirt*vec3(.82,.87,.89),smoothstep(.08,.95,debris+.31*(n-.51)));
 ground*=1.-.41*area.g-.12*area.b;
 // Desaturate concrete and cut fine joints on the same world grid as buildings.
 float foundation=smoothstep(.28,.68,area.a+.3*(n-.5));
 vec2 seam=abs(fract(p)-.5);
 float joint=smoothstep(.467,.497,max(seam.x,seam.y));
 float slab=.39+.08*hash(floor(p))+.086*n+.38*l-.112*joint;
 float grime=smoothstep(.54,.78,area.a*(.6+.42*n)-.24*l);
 slab*=1.-.18*grime;
 ground=mix(ground,vec3(1.,.99,.925)*slab,foundation);
 if(coastDetail>.0){
  // Sand turns darker near the wet edge and picks up the pale sky.
  float shore=damp*(1.-smoothstep(.22,.53,sea));
  ground=mix(ground,ground*vec3(.84,.93,1.04)+vec3(.028,.059,.084),shore);
  // Porous paving and tufts catch the light on their sun-facing edges.
  float relief=mix(tufts,grain(dirt),max(foundation,beach));
  vec2 gradient=vec2(dFdx(relief),dFdy(relief));
  vec2 dx=dFdx(p),dy=dFdy(p);
  vec2 key=sunAxis.xy;
  vec2 axis=vec2(dot(dx,key),dot(dy,key))/max(.0001,length(dx));
  float strength=mix(.85,.38,max(beach,foundation))*coastDetail;
  ground*=1.-clamp(dot(gradient,axis)*strength,-.102,.102);
  ground*=mix(vec3(.963,1.,.967),vec3(1.02,.993,.94),n);
 }
 float hard=foundation;
 float pooling=.49*n+.28*jitter.x+.19*jitter.y;
 if(mask.r>.015){
  vec2 uv=home/extent;
  vec2 a=vec2(1./64.,0.), b=vec2(0.,1./44.);
  vec2 ends=vec2(texture2D(chart,uv+a).r+texture2D(chart,uv-a).r,
                 texture2D(chart,uv+b).r+texture2D(chart,uv-b).r);
  bool horizontal=ends.x>ends.y;
  float across=horizontal?p.y:p.x,along=horizontal?p.x:p.y;
  float off=abs(fract(across)-.5);
  // The shoulder follows the interpolated road mask, including bends.
  float shoulder=smoothstep(.015,.43,mask.r+.19*(n-.5)+.09*l);
  ground=mix(ground,dirt*vec3(.89,.88,.8),shoulder*.73);
  float verge=texture2D(chart,uv).r;
  float track=.086*(1.-smoothstep(.041,.147,abs(off-.23)));
  float wear=smoothstep(.14,.52,n+.27*l+.21*(noise(p*23.)-.5));
  float stripe=(1.-smoothstep(.006,.027,.5-off))*smoothstep(.77,.99,verge);
  stripe*=(1.-smoothstep(.38,.42,fract(along*.42)))*wear;
  float curb=(1.-smoothstep(.008,.03,abs(verge-.68)))*wear;
  vec3 asphalt=vec3(.26,.278,.294)*(.92+.29*n+.91*l+.22*(tufts-.38)-track);
  asphalt*=1.+detail*clamp(.73*grit,-.11,.095);
  // Dust accumulated at the kerb and a sun-polished wheel band.
  float dust=.83*smoothstep(.31,.56,off+l*.19)*(1.-smoothstep(.64,.95,verge));
  asphalt=mix(asphalt,dirt*vec3(.69,.67,.63),dust);
  asphalt+=vec3(.048,.057,.066)*track*11.*smoothstep(.34,.72,n);
  // Saw-cut utility trenches run across individual lanes. The sealed
  // edges and patched asphalt stay fixed as the camera moves.
  float segment=floor(along*.31);
  float patchKey=hash(vec2(segment,floor(across)));
  float cut=abs(fract(along*.31)-.5)+jitter.y*.021;
  float seal=max(cut*5.4,off);
  float repair=smoothstep(.69,.74,patchKey)*(1.-smoothstep(.37,.43,seal));
  asphalt*=1.-repair*(.09+.22*smoothstep(.32,.38,seal));
  stripe*=1.-.82*repair;
  asphalt+=stripe*vec3(.57,.431,.12)+curb*vec3(.21,.208,.19);
  float coverage=smoothstep(.35,.62,mask.r+.055*l);
  hard=max(hard,coverage);
  pooling+=coverage*(.042+track*.59-.059*repair-.16*stripe);
  ground=mix(ground,asphalt,coverage);
 }
 if(weather.x>.001 && mask.b<1.){
  float gutter=.67*noise(p*vec2(1.19,.83))+.33*noise(4.8*p);
  float level=pooling+.42*gutter+.052+.062*hard;
  ground=rainFilm(ground,p,level,tufts,hard);
 }
 if(mask.b>.0)ground=water(p,ground,sea,mix(area.r,smoothstep(-.12,4.33,coast),.78),n);
 return ground;
}
void main(){
 vec3 c=tone.rgb;
 float opacity=tone.a;
 if(field<-.5 && tone.a>.449 && tone.a<.465 && tone.g>.16){
  // Keep grass and loose pebbles off paved edges and newly built pads.
  if(texture2D(habitat,v.xy/extent).a>.34 || texture2D(chart,v.xy/extent).r>.47)discard;
  opacity=.98;
 }
 if(field>.5)c=earth(v.xy);
 else if(field<-.5&&tone.a>.99&&quality>.5)c=cliff(v);
 else c*=.97+.06*noise(v.xy*36.+v.z*43.)*quality;
 float fog=texture2D(chart,v.xy/extent).a;
 if(field>.5){
  vec2 beyond=max(vec2(0.),max(-v.xy,v.xy-extent));
  fog*=1.-smoothstep(0.,9.,length(beyond));
 }
 if(skyField.w>.5 && (field!=0. || tone.a>.99) && fog>.02){
  vec3 n=vec3(0.,0.,1.);
  if(field<.5){
   vec3 surface=cross(dFdy(v),dFdx(v));
   n=surface*inversesqrt(max(1.e-20,dot(surface,surface)));
  }
  float lit=sunVisibility(v)*daylight(v);
  vec3 key=mix(vec3(.532,.637,.783),vec3(1.075,1.015,.932),lit);
  c*=key;
  if(field<.5)c*=.89+.19*max(0.,dot(n,normalize(sunAxis)))*lit;
  c=diffuseBounce(c,v,n,lit);
  c=fieldLight(c,v,n,lit,-1.+smoothstep(.44,.91,fog));
  c+=combatLight(v,n)*(.72+.66*c)*smoothstep(.44,.91,fog);
  c=c*(1.-roadImage.a)+roadImage.rgb*vec3(.74,.88,.96);
  c=airlight(c,v);
 }else if(solar.z>.5 && fog>.02) {
  c=fieldLight(c,v,vec3(0.,0.,1.),1.,-1.+smoothstep(.44,.91,fog));
 }
 // The low tiers skip depth compositing. Keep the same rolling banks over
 // the ground, with a cheaper two-scale density and no screen-space haze.
 if(skyField.w<1.5 && (climateDust.x+climateDust.y)>.001){
  vec2 flow=v.xy-vec2(.19,.12)*climateDust.w*(1.+3.8*climateDust.x);
  float density=smoothstep(.17,.78,.67*noise(flow*.24)+.33*noise(flow*.63));
  float haze=dot(climateDust.xy,vec2(.44,.47))*(.31+.69*density)*(1.-smoothstep(.0,1.45,v.z));
  vec3 air=mix(vec3(.663,.789,.842),vec3(.866,.559,.266),climateDust.x);
  c=mix(c,air*(1.-.63*climateDust.z),haze);
 }
 // The ore pass marks transmissive facets separately from opaque grit.
 if(field==0. && abs(tone.a-.965)<.0015)
  c+=vec3(.044,.30,.279)*smoothstep(.29,.86,c.g);
 vec3 dark=vec3(.021,.044,.069);
 vec3 shaded=mix(dark,c*vec3(.46,.56,.66),smoothstep(.02,.42,fog));
 gl_FragColor=vec4(mix(shaded,c,smoothstep(.43,.99,fog)),opacity);
})"
