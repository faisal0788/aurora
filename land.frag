#version 120
uniform sampler2D earth,concrete,sun,veil,groundColor,groundPlan,surfaceFrame;
uniform sampler2D relief,grain,mirror;
uniform vec2 mirrorScale;
uniform int sourceCount;
uniform vec4 sources[12];
uniform vec3 veilRect;
uniform vec2 view;
uniform vec4 basis,climate;
uniform float clockTime;
varying vec3 world,info;
varying vec4 biome;
uniform vec4 airPlane;
varying vec3 airCoord;
varying vec2 shade,sunUV;
float hash(vec2 p){
    vec3 a=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
    a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
    // The sampler interpolates a fixed, world-space lattice. A smooth
    // easing curve at the cell edges keeps gradients continuous.
    vec2 f=fract(p);f=f*f*(3.-2.*f);
    return texture2D(grain,(floor(p)+f+.5)/1024.).r;
}
// Interpolate the four *amounts*, never timestamps. A long explored
// neighbour (stamp -1) must not cancel an adjacent cell's reveal.
float revealAt(vec2 cell){
    float start=texture2D(veil,cell*veilRect.z).g;
    return start>0.?1.-smoothstep(.025,.67,clockTime-start):0.;
}
float revealMist(vec2 cell){
    vec2 root=floor(cell-.5)+.5;
    vec2 t=smoothstep(vec2(0.),vec2(1.),cell-root);
    float top=mix(revealAt(root),revealAt(root+vec2(1.,0.)),t.x);
    float bottom=mix(revealAt(root+vec2(0.,1.)),revealAt(root+vec2(1.)),t.x);
    return mix(top,bottom,t.y);
}
uniform float revealUntil;
vec3 tile(vec2 p,vec2 sheet){
    vec2 t=.5-.5*abs(mod(p,2.)-1.);
    return texture2D(earth,t*.982+.0045+sheet*.5).rgb;
}
vec3 ocean(vec2 p,float wet,float edge,vec3 sand){
    float t=clockTime;
    vec2 d=vec2(.56,.83);
    float swell=noise(.014*p+t*.034);
    vec2 warp=vec2(noise(p*.023+t*.05),noise(p*.034-t*.039))-.5;
    p+=warp*10.;
    float a=dot(p,d)*.21+t*1.2+noise(p*.053+t*.09)*5.+swell*6.1;
    float b=dot(p,vec2(-.91,.42))*.19+t*1.34+noise(p*.042-t*.072)*6.2;
    vec2 ripple=vec2(.78*p.x-.62*p.y,.62*p.x+.78*p.y);
    float surface=noise(ripple*vec2(.075,.29)+d*t*.54)+.51*noise(ripple*vec2(.23,.82)-d*t*.89);
    vec2 slope=vec2(cos(a+surface*3.3),cos(b+surface*4.2))*.122+warp*.136;
    slope+=vec2(noise(p*.72-t*.56),noise(p*.49+t*.62))*.21-.105;
    vec3 n=normalize(vec3(slope,1.));
    vec3 v=vec3(basis.y*basis.w,basis.x*basis.w,basis.z);
    float sky=pow(1.-clamp(dot(v,n),0.,1.),3.);
    float spark=pow(max(0.,dot(n,normalize(v+vec3(.43,-.79,.44)))),100.);
    // The first few cells form a submerged shelf. Use the same coordinate
    // field for wave refraction and the moving light on the bottom.
    float depth=max(0.,-info.y+.39*(swell-.5)+.18*(surface-.75));
    float shoal=1.-smoothstep(.55,4.6,depth);
    vec3 sea=mix(vec3(.071,.224,.302),vec3(.154,.521,.493),shoal);
    if(shoal>.01){
        vec2 reef=p*.096+warp*.83;
        float line=sin(reef.x+.52*t+sin(reef.y*1.3))+
            .74*cos(reef.y-.39*t+.93*sin(reef.x+surface*.44));
        float caustic=1.-smoothstep(.015,.29,abs(line));
        sea+=vec3(.102,.134,.096)*shoal*(caustic*.71+.49*swell);
        sea=mix(sea,sand*vec3(.644,.913,.794),.44*(1.-smoothstep(.42,1.3,depth)));
    }
    sea+=vec3(.074,.139,.127)*(swell-.44);
    sea+=vec3(.38,.49,.55)*(.17*surface+.75*sky-.062);
    float glitter=pow(max(.0,dot(n,normalize(vec3(.13,-.26,.96)))),82.);
    sea+=glitter*glitter*vec3(.72,.69,.58)*(.12+.57*sky);
    sea+=.12*vec3(.85,.89,.91)*smoothstep(.86,1.24,surface)*swell;
    float wash=.447+.047*sin(t*1.75+edge*5.)+.062*(surface-.72);
    float foam=(1.-smoothstep(.0,.142,abs(wet-wash-.057)))*smoothstep(.21,1.07,surface);
    float backwash=1.-smoothstep(.011,.097,abs(depth-1.06-.123*sin(t*1.7+edge*4.)-.13*warp.x));
    foam+=.52*backwash*smoothstep(.59,1.21,surface);
    // Breakers travel towards the shore along depth contours. In open
    // water avoid the second set of waves altogether.
    if(shoal>.015){
        float front=depth*.674+.21*t+.13*edge+.044*surface;
        float curl=fract(front);
        float crest=1.-smoothstep(.022,.133,abs(curl-.41));
        float bubbles=noise(p*.292+.36*warp+vec2(.042,-.069)*t);
        foam+=crest*shoal*smoothstep(.26,.72,bubbles)*.74;
        sea+=vec3(.017,.044,.05)*shoal*sin(6.283*front);
    }
    vec3 c=mix(sand*.83,sea,smoothstep(wash-.027,.77,wet));
    // Break the surge into strands of foam. The second front washes
    // back across the wet sand at half the speed of the main swell.
    float lace=noise(ripple*vec2(.19,.083)+vec2(.03,-.22)*t+warp);
    float crest=wet-wash+.052*sin(dot(p,vec2(.08,.17))+.74*t);
    float fringe=1.-smoothstep(.012,.079,abs(crest+.095+.041*sin(t*.92+swell*8.)));
    float foamMask=.49+.42*smoothstep(.19,.73,lace);
    foam=(foam*.69+.32*fringe)*foamMask;
    // Wind drives short waves on top of the longer incoming swell.
    float runup=wet-wash+.034*sin(a+.8*t)+.019*sin(b*2.);
    float edgeFoam=1.-smoothstep(.008,.05,abs(runup+.036));
    foam+=edgeFoam*shoal*smoothstep(.31,.74,lace)*(.36+.29*climate.y);
    c*=1.-.11*shoal*smoothstep(.08,.23,-runup);
    float rippleLight=smoothstep(.37,.85,lace)*(.14+.31*sky);
    c+=vec3(.036,.045,.048)*(surface-.64)*(.83+sky);
    if(climate.w>.5){
        // Nearshore swell steepens as it crosses the shelf. Analytic
        // crests follow the depth field rather than a fixed screen axis.
        float phase=depth*4.82+1.42*t+1.17*edge+1.51*warp.x+.54*surface;
        float roller=smoothstep(.54,.99,sin(phase))*shoal;
        float fizz=noise(ripple*vec2(.39,.61)+vec2(.25,-.45)*t);
        foam+=roller*foamMask*smoothstep(.24,.76,fizz)*.48;
        c+=vec3(.021,.051,.06)*cos(phase)*shoal;
        vec3 reflectedSky=reflect(-v,n);
        float band=smoothstep(-.12,.46,reflectedSky.z);
        c=mix(c,mix(vec3(.35,.52,.56),vec3(.58,.71,.79),band),
              (.037+.33*sky)*smoothstep(.49,.91,wet));
        if(mirrorScale.x>0.&&wet>.49){
            vec2 base=gl_FragCoord.xy*mirrorScale;
            vec2 bend=vec2(dot(slope,basis.xy*vec2(1.,-1.)),dot(slope,basis.yx));
            vec2 uv=base+bend*vec2(.013,.035)*(.63+sky+.31*roller);
            vec2 stepUV=vec2(.001,.0019)*(.7+surface);
            vec4 model=.50*texture2D(mirror,uv)+.25*(texture2D(mirror,uv+stepUV)+texture2D(mirror,uv-stepUV));
            float fresnel=(.44+.34*sky)*smoothstep(.49,.91,wet)*(1.-.68*min(1.,foam));
            c+=fresnel*(model.rgb*vec3(.74,.87,.91)-model.a*c);
        }
    }
    return c+foam*vec3(.79,.815,.77)+vec3(1.,.976,.89)*spark*rippleLight;
}
// Use the live cell values, never a timer based on the blast animation.
// Keep pavement, road paint and shadow detail under the luminous mist.
vec3 fallout(vec3 c,vec2 p,float level){
    float t=clockTime;
    float a=noise(p*.027+vec2(-.21,.094)*t);
    float b=noise(p*.056+vec2(.129,-.20)*t+a*1.54);
    float wisp=smoothstep(.39,.84,a*.62+b*.38);
    float edge=.5+.5*cos(19.*level-2.38*t+3.*a);
    float power=sqrt(level)*(.84+.11*edge+.23*(a-.5));
    float value=dot(c,vec3(.26,.59,.15));
    vec3 tint=vec3(.115,1.,.056)*(.21+value*.94);
    vec3 haze=vec3(.29,1.,.055)*(.09+.34*wisp+.093*edge);
    return mix(c,tint,.73*power)+power*(haze+vec3(.18,.06,.012)*level*level);
}
float litSample(vec2 uv){
    vec3 color=texture2D(surfaceFrame,uv).rgb;
    return smoothstep(.014,.065,max(max(color.r,color.g),color.b));
}
// Recover the map's actual wear and paint in native projected space.
// The terrain cache already removed foreground actors. Reject overlays,
// saturated UI colors and lighting outside the asphalt material.
vec2 roadInk(vec2 at){
    vec4 sampleColor=texture2D(surfaceFrame,at);
    vec3 rgb=sampleColor.rgb;
    float light=smoothstep(.32,.50,rgb.r)*smoothstep(.238,.425,rgb.g);
    float warm=smoothstep(.112,.245,rgb.g-rgb.b);
    float pigment=1.-smoothstep(.68,.85,rgb.g);
    pigment*=smoothstep(-.036,.024,rgb.r-rgb.g)*(1.-smoothstep(.18,.28,rgb.r-rgb.g));
    pigment*=1.-smoothstep(.08,.18,sampleColor.a);
    return vec2(light*pigment,warm);
}
float street(vec4 sw){
    float l=dot(sw.rgb,vec3(.27,.60,.13));
    return sw.a*(1.-smoothstep(.305,.46,l))*(1.-smoothstep(.083,.155,abs(sw.g-sw.b)));
}
// All sizes below are in map space. Widen thin marks at a distance and fade
// small features instead of letting them scintillate through a camera turn.
float stripe(float d,float width,float aa){
    return 1.-smoothstep(width-.45*aa,width+.55*aa,abs(d));
}
vec3 pavers(vec3 tint,vec2 g,float brick,float wear,float chips,float aa){
    vec2 span=mix(vec2(21.2132),vec2(10.6066,5.3033),brick);
    vec2 uv=g/span;
    uv.x+=brick*.5*mod(floor(uv.y),2.);
    vec2 v=fract(uv)-.5;
    vec2 edge=(.5-abs(v))*span;
    float d=min(edge.x,edge.y);
    float tone=hash(floor(uv));
    float relief=mix(.529,.32,brick);
    float cut=stripe(d,relief*(.52+.67*chips),aa);
    float bevel=stripe(d-relief,.44,aa);
    float side=edge.x<edge.y?sign(v.x):-sign(v.y);
    // Offset hairline fractures on occasional worn slabs.
    float fissure=abs(v.x+.39*v.y+.058*(chips-.5)+.14*(wear-.5));
    float split=stripe(fissure*span.x,.19,aa)*smoothstep(.72,.93,tone)
        *smoothstep(.27,.63,abs(v.y)+.3*wear)*(1.-brick);
    float fade=1.-smoothstep(.86,2.42,aa);
    return tint*(.88+.166*tone+.12*(wear-.5)+.12*(chips-.4)
         +fade*(.092*side*bevel-.247*cut-.375*split));
}
// Broken stone flecks with an offset contact shadow, also used on the foreshore.
vec3 gravel(vec3 c,vec2 p,float amount,float aa){
    vec2 u=p/7.67;
    vec2 id=floor(u);
    float seed=hash(id),r=.058+.113*hash(id+17.);
    vec2 q=fract(u)-.5+.48*(vec2(hash(id+2.),hash(id+3.))-.5);
    q.y+=q.x*(seed-.5);
    q.y*=1.38;
    float width=.089*aa;
    float stone=1.-smoothstep(r-width,r+width,length(q));
    float shadow=1.-smoothstep(.77*r,2.*r+width,length(q-vec2(-.045,.069)));
    float weight=amount*smoothstep(.27,.37,seed)*(1.-smoothstep(.7,2.,aa));
    float rim=1.-smoothstep(-.05,.075,dot(q,vec2(-.61,.78)));
    vec3 chip=mix(vec3(.292,.256,.21),vec3(.87,.803,.668),rim*.71+seed*.26);
    return mix(c*(1.-weight*shadow*.35),chip,weight*stone);
}
vec3 tarmac(vec2 g,float patch,float chips,float fine,float wet){
    float tar=noise(g*.11);
    vec3 c=mix(vec3(.225,.239,.273),vec3(.32,.317,.327),.77*patch+.23*tar);
    c+=.064*(chips-.5)+.099*(fine-.5)+.035*(tar-.5);
    float stain=smoothstep(.6,.83,.56*patch+.44*tar);
    // Offset repairs, faded binder and broken seams at map scale.
    vec2 slabs=(g+vec2(11.,5.))/vec2(53.,37.);
    vec2 cell=floor(slabs),dv=abs(fract(slabs)-.5);
    float old=hash(cell);
    float patchEdge=smoothstep(.463,.49,max(dv.x,dv.y));
    float patchAge=smoothstep(.73,.88,old)*(1.-patchEdge);
    float cracks=abs(fract((g.x+.42*g.y+3.6*tar+chips)*.026)-.5);
    float split=(1.-smoothstep(.002,.019,cracks))*smoothstep(.44,.72,old*.44+.56*tar);
    c=mix(c,vec3(.339,.332,.318)*(.84+.29*chips),.43*patchAge);
    c*=1.-.115*split-.135*stain-.23*wet;
    return c+vec3(.063,.048,.022)*smoothstep(.60,.89,patch+.1*chips)+wet*vec3(.027,.04,.052);
}
vec3 streetPaint(vec2 tile,vec2 g,vec2 plan,float patch,float speck,float fine,float aa){
    float kind=plan.x;
    float paint=clamp(.735+.39*(fine-.5)+.52*(speck-.5)+.38*(patch-.51),.12,.94);
    vec3 chalk=vec3(.945,.887,.703);
    vec3 road=tarmac(g,patch,speck,fine,climate.y);
    if(kind==3.||kind==4.){
        // Urban parking is 7 x 4 cells, with alternating rows or columns.
        vec2 q=kind==3.?tile.xy:tile.yx;
        float row=kind==3.?floor(plan.y/7.):mod(plan.y,4.);
        float across=fract(q.y)+row;
        float bay=abs(fract(q.x*2.)-.5)*21.213;
        float end=min(abs(across-.08),min(abs(across-2.),abs(across-3.92)))*42.4264;
        float lines=max(stripe(end,.69,aa),stripe(bay,.54,aa)*(1.-smoothstep(11.4,12.1,end)));
        road*=1.-.16*smoothstep(3.,7.,end)*(1.-smoothstep(10.,17.,end));
        return mix(road,chalk,lines*paint*.82);
    }
    vec3 walk=pavers(vec3(.715,.664,.592),g,0.,patch,speck,aa);
    if(kind>=11.&&kind<=15.){
        // Three-by-three crossroads. Continue pavement along the closed
        // side of a T and keep the central turning box clear of paint.
        vec2 q=(vec2(mod(plan.y,3.),floor(plan.y/3.))+fract(tile)-1.5)*42.4264;
        float rim=kind==12.?-q.y:kind==13.?q.x:kind==14.?q.y:kind==15.?-q.x:-100.;
        float curb=max(min(abs(q.x),abs(q.y)),rim);
        float lane=max(abs(q.x),abs(q.y)),across=min(abs(q.x),abs(q.y));
        float stop=stripe(lane-59.5,.88,aa)*(1.-smoothstep(47.,48.,across));
        float dash=stripe(lane-51.,3.55,aa)*stripe(mod(across,6.1)-3.,1.21,aa);
        road=mix(road,chalk,max(stop,dash)*paint*.69);
        return mix(road,walk,smoothstep(51.-aa,51.+aa,curb));
    }
    bool crosswise=kind==2.||kind==8.||kind==19.;
    bool feeder=kind==9.||kind==10.||kind==16.||kind==17.;
    bool avenue=kind==1.||kind==2.||feeder;
    float across=fract(crosswise?tile.x:tile.y);
    float lateral=across+plan.y;
    float middle=avenue?1.5:1.;
    float width=avenue?51.85:kind>=18.?37.8:20.73;
    if(kind==8.)lateral=across+mod(plan.y,2.);
    if(feeder){
        crosswise=kind>=16.;
        float cols=kind==17.?5.:4.;
        vec2 q=vec2(mod(plan.y,cols),floor(plan.y/cols))+fract(tile);
        if(crosswise)q=q.yx;
        lateral=q.y-(kind==16.?0.:1.);
        bool inlet=kind==10.||kind==17.||(kind==9.?lateral<1.5:lateral>1.5);
        float alongEdge=abs(q.x-2.)*42.4264;
        float offset=abs(lateral-1.5)*42.4264;
        if(inlet&&alongEdge<31.&&offset>42.){
            float closed=smoothstep(20.-aa,20.+aa,alongEdge);
            float line=stripe(alongEdge,.78,aa)+stripe(alongEdge-17.8,.61,aa);
            float limit=stripe(offset-56.4,.86,aa);
            float edge=smoothstep(51.-aa,51.+aa,offset);
            vec3 color=alongEdge<3.?vec3(1.,.71,.139):chalk;
            vec3 entry=mix(road,color,paint*max(limit,clamp(line,0.,1.)*smoothstep(57.,60.,offset)));
            return mix(entry,walk,closed*edge);
        }
    }
    float along=crosswise?g.y:g.x;
    float d=abs(lateral-middle)*42.4264;
    float gap=width-d;
    float dash=1.-smoothstep(11.-aa,11.+aa,abs(mod(along+6.,33.)-16.5));
    float path=abs(mod(d+12.95,25.9)-12.95);
    road*=1.-.114*stripe(path-7.83,2.88,1.65)-.09*smoothstep(width-6.,width,d);
    // Worn wheel paths, scattered pale aggregate and broken asphalt edges.
    float laneGrain=noise(vec2(along*.012,d*.38));
    float polished=stripe(path-7.83,2.62,1.49);
    road+=vec3(.046,.041,.034)*(laneGrain-.5)*polished;
    road+=vec3(.087,.099,.127)*polished*climate.y*smoothstep(.48,.85,patch+.14*laneGrain);
    float grit=1.-smoothstep(.0,6.8,gap+.91*(speck-.5));
    road=gravel(road,g,grit*.83,aa);
    paint*=.86+.14*smoothstep(.36,.68,speck+.18*laneGrain);
    float marks=avenue?stripe(d-26.,.68,aa)*dash:0.;
    marks=max(marks,stripe(gap-2.33,.62,aa));
    road=mix(road,chalk,paint*marks);
    float center=avenue?stripe(d-1.32,.64,aa):stripe(d,.76,aa);
    if(kind>=18.)center*=dash;
    road=mix(road,vec3(1.,.701,.142),center*paint);

    // Recessed drain covers at intervals along the gutter.
    float drain=mod(along+(lateral>middle?0.:84.85),169.706)-28.;
    float cover=stripe(drain,5.21,aa)*stripe(gap-2.46,1.93,aa);
    float slots=stripe(mod(drain+.84,1.68)-.84,.41,aa)*stripe(drain,4.43,aa);
    road=mix(road,vec3(.322,.322,.298)*(.94-.71*slots),cover);
    float joint=stripe(mod(along,10.607)-5.3,.38,aa);
    float curb=1.-smoothstep(1.74,2.23,-gap);
    vec3 lip=vec3(.796,.751,.658)*(.91+.12*speck-.28*joint);
    walk=mix(walk,lip,curb);
    road*=1.-.31*stripe(gap-.52,.78,aa);
    return mix(walk,road,smoothstep(-aa*.48,aa*.48,gap));
}
// Broad cloud cover in the same coordinates on buildings, trees and ground.
float cloudCover(vec2 p,float t){
    vec2 q=p*vec2(.009,.013)+t*vec2(.067,-.038);
    float a=sin(q.x+.42*sin(q.y))+cos(q.y-.32*cos(q.x));
    return smoothstep(-.38,1.39,a+.32*sin(2.7*q.x-2.3*q.y));
}
void main(){
    vec2 p=world.xy,grid=vec2(p.x+p.y,p.y-p.x)*.7071068;
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    vec3 v=vec3(basis.y*basis.w,basis.x*basis.w,basis.z);
    if(dot(n,v)<0.)n=-n;
    vec3 light=normalize(vec3(1.30,-1.652,1.));
    float s=info.z;
    vec2 cell=vec2(p.x+p.y,p.y-p.x)/60.-veilRect.xy;
    // Match the host shroud sprite's lower edge (about one logical
    // pixel below its cell anchor). Geometry and visibility are unchanged.
    float mask=texture2D(veil,(cell-vec2(.039))*veilRect.z).r;
    // Even the maximum boundary perturbation (.071) cannot open this
    // region. Reject it before shading water, terrain and soft shadows.
    if(mask<.30||info.x<=.015)discard;
    vec3 shadow=vec3(0.);
    if(climate.w>.5&&all(lessThan(abs(sunUV-.5),vec2(.497)))){
        shadow=texture2D(sun,sunUV).rgb;
        float shadeAmount=0.;
        // Symmetric atlas taps soften high silhouettes more than feet.
        // The green channel is the separate, unshifted contact layer.
        float heightFade=smoothstep(.006,.18,shadow.r);
        vec2 spread=vec2(1./3072.,1./2048.)*mix(1.08,4.9,heightFade);
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            vec2 tap=sunUV+spread*vec2(float(i),float(j));
            float weight=(i==0?2.:1.)*(j==0?2.:1.);
            shadeAmount+=weight*smoothstep(.0005,.008,texture2D(sun,tap).r);
        }
        shadow.r=shadeAmount/16.;
    }
    // Project each terrain fragment itself, including ramps, beaches and
    // bridge decks. No conversion through the camera or guessed ground height.
    if(climate.w>.5&&airPlane.w>0.&&all(lessThan(abs(airCoord.xy-.5),vec2(.498)))){
        float amount=0.;
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            vec2 tap=airCoord.xy+vec2(float(i),float(j))*vec2(1.35,.90)/3072.;
            float dz=texture2D(sun,tap).a*1024.-airCoord.z;
            float weight=(i==0?2.:1.)*(j==0?2.:1.);
            amount+=weight*smoothstep(.2,2.4,dz)*(1.-.32*smoothstep(40.,245.,dz));
        }
        shadow.r=max(shadow.r,amount/16.);
    }
    float large=noise(p*.009),small=noise(p*.062),speck=noise(p*.32);
    float patch=.55*large+.30*small+.15*speck;
    float ragged=.32*(small-.5)+.18*(speck-.5);
    vec2 uv=p*.0043+.015*small;
    vec2 rot=mat2(.82,-.573,.573,.82)*uv;
    vec3 c;
    float aa=clamp(.82*max(length(dFdx(grid)),length(dFdy(grid))),.13,2.5);
    if(s<.5){
        vec3 grass=tile(uv,vec2(0))*.69+tile(rot*.57,vec2(0))*.31;
        vec3 sand=tile(rot,vec2(1,0));
        vec3 stone=tile(uv*1.4,vec2(0,1));
        // Establish broad sunlit meadows before adding any blade detail.
        float soil=noise(p*.014+vec2(.37,4.5)+.26*large);
        float pigment=dot(grass,vec3(.27,.58,.15));
        float warmPool=smoothstep(.25,.79,.57*soil+.43*large);
        grass=mix(vec3(.258,.361,.166),vec3(.562,.564,.271),warmPool);
        grass*=.83+.51*pigment+.13*(small-.5);
        grass=mix(grass,sand*.83,smoothstep(.67,.92,patch)*.47);
        c=mix(grass,mix(vec3(.62,.59,.53),stone,.39),smoothstep(.08,.93,biome.z+ragged));
        c=mix(c,sand*.90,smoothstep(.08,.86,biome.x+ragged));
        float road=smoothstep(.36,.68,biome.w+.32*ragged);
        float fine=mix(.5,noise(p*1.27),1.-smoothstep(.71,1.6,aa));
        float turf=(1.-smoothstep(.05,.72,biome.x+biome.z))*(1.-road);
        float pavedArea=smoothstep(.29,.79,biome.z)*(1.-road);
        float redBrick=0.,snowCover=0.;
        if(road>.01){
            vec3 stone=texture2D(concrete,abs(fract(grid/153.)-.5)*.978+vec2(.507,.005)).rgb;
            float l=dot(stone,vec3(.27,.55,.18))-.42;
            vec3 asphalt=vec3(.306,.294,.307)*(.80+.23*patch+.13*speck+.26*l);
            asphalt+=.105*(1.-smoothstep(.014,.13,abs(biome.w-.61+.21*ragged)));
            asphalt*=1.-.12*smoothstep(.67,.98,noise(grid*vec2(.19,.012)));
            c=mix(c,asphalt,road);
        }
        vec2 tileId=vec2(p.x+p.y,p.y-p.x)/60.;
        vec2 tc=(tileId-veilRect.xy)*veilRect.z;
        vec2 plan=floor(texture2D(groundPlan,tc).rg*255.+.5);
        vec4 sw=texture2D(groundColor,tc);
        if(sw.a>.01&&biome.y<.25){
            sw.rgb/=sw.a;
            float strength=smoothstep(.12,.85,sw.a);
            float warm=smoothstep(.049,.126,sw.r-sw.g)*smoothstep(.33,.59,sw.r);
            float warmStone=smoothstep(.225,.341,sw.r-sw.g)*(1.-smoothstep(.43,.62,sw.g));
            float snow=smoothstep(.64,.85,min(sw.b,sw.g));
            snowCover=strength*snow;
            float lane=street(sw)*smoothstep(.15,.55,biome.w);
            float age=.72+.22*large+.22*small+.20*speck;
            vec3 mineral=vec3(.712,.616,.51);
            vec3 brick=vec3(.747,.358,.211);
            vec3 court=mix(mineral,brick,warmStone)*age;
            court+=.32*(stone-vec3(.45));
            vec3 dry=mix(sand*.96,court,max(warmStone,smoothstep(.018,.44,biome.z)));
            // Grass on this theater has a sunlit ochre cast. Retain
            // the cached local hue without flattening the blade detail.
            float meadow=smoothstep(.093,.172,sw.g-sw.b)*(1.-warm)*(1.-lane);
            turf=mix(turf,meadow*(1.-lane),strength);
            redBrick=warmStone;
            pavedArea=max(pavedArea,strength*warmStone*(1.-meadow));
            float shadeLuma=dot(c,vec3(.27,.60,.13));
            vec3 blades=mix(c*vec3(.96,1.02,.93),sw.rgb*(.50+1.00*shadeLuma),.51);
            blades+=vec3(.029,.026,.025);
            c=mix(c,blades,meadow*strength);
            c=mix(c,dry,warm*strength);
            c=mix(c,vec3(.83,.866,.91)*(.8+.17*patch+.08*speck),snow*strength);
            // Paving, dirt, sand and rock take the original map's own colour
            // with fine surface grain added, so every patch the original
            // shows is present here in the same place.
            {
                float grainLuma=clamp(dot(stone,vec3(.27,.60,.13))/.40,.72,1.28);
                // Add joints once in the map-aligned paving pass below.
                float stoneMix=mix(.25,.57,smoothstep(.24,.73,info.y));
                vec3 own=sw.rgb*mix(1.,grainLuma,stoneMix)*(.924+.096*small+.053*speck);
                c=mix(c,own,strength*(1.-meadow)*.88);
            }
            if(lane>.05&&plan.x<.5){
                vec3 asphalt=vec3(.287,.275,.284)*(.83+.19*small+.10*speck+.09*patch);
                vec2 at=vec2(shade.x,1.-shade.y);
                if(at.x>.0&&at.y>.0&&at.x*view.x<view.x-168.&&at.y*view.y<view.y-32.){
                    vec2 paint=roadInk(at);
                    float wear=.78+.18*speck;
                    vec3 pigment=mix(vec3(.67,.605,.531),vec3(.934,.686,.284),paint.y);
                    asphalt=mix(asphalt,pigment,wear*paint.x*smoothstep(.66,.98,lane));
                }
                c=mix(c,asphalt,lane*strength);
            }
        }
        if(plan.x==5.||plan.x==6.){
            redBrick=plan.x==6.?1.:0.;pavedArea=1.;turf=0.;
        }
        if(pavedArea>.016&&(plan.x<.5||plan.x==5.||plan.x==6.)){
            vec3 tint=mix(c,vec3(.686,.638,.553),.29*(1.-redBrick));
            c=mix(c,pavers(tint,grid,redBrick,small,speck,aa),pavedArea*(1.-snowCover));
        }
        if(turf>.012&&plan.x<.5){
            // Worn areas collect along the grass margins. Keep coverage
            // map-locked and fade small blade highlights at distant zoom.
            vec2 blades=vec2(.877*p.x+.48*p.y,-.48*p.x+.877*p.y);
            float tuft=noise(blades*vec2(.4,.157)+.85*small);
            float dry=smoothstep(.54,.84,.46*soil+.54*patch+.093*(tuft-.5));
            float grain=1.-smoothstep(.56,1.58,aa);
            float margin=1.-smoothstep(.02,.49,min(turf,1.));
            float path=smoothstep(.58,.76,.43*soil+.38*small+.19*speck+.18*margin);
            vec3 field=mix(c,grass,.47);
            field=mix(field,vec3(.615,.553,.324),dry*.54);
            vec3 earthColor=mix(vec3(.368,.278,.182),vec3(.677,.554,.37),.6*small+.4*fine);
            field=mix(field,earthColor,path*(.44+.46*margin));
            field*=1.+.121*(tuft-.51)+.08*(speck-.5)+grain*.103*(fine-.5);
            if(climate.w>.5&&grain>.01){
                // Align grass with the same moving front as the bent
                // geometry. Only high frequencies fade with pixel size.
                vec2 dir=blades*vec2(.71,.125);
                float gust=sin(dot(p,vec2(.037,.049))-2.46*clockTime);
                float rake=noise(dir+vec2(.4*tuft+.089*gust,.03*gust));
                float edge=noise(dir+vec2(.22,.01)+vec2(.4*tuft+.089*gust,.03*gust));
                field*=1.+grain*(rake-edge)*.42;
                float litter=smoothstep(.77,.93,rake*.71+tuft*.29);
                field+=grain*litter*mix(vec3(.092,.105,.04),vec3(.21,.15,.073),dry);
            }
            float seed=smoothstep(.717,.88,.58*tuft+.42*fine);
            field+=vec3(.134,.121,.055)*seed*grain;
            if(path>.19)field=gravel(field,p,path*.64,aa);
            // Directional blades and clipped dry patches. Fade fine detail
            // with pixel footprint to keep it still at strategy zoom.
            float swath=noise(blades*vec2(.037,.012)+.7*soil);
            float matting=smoothstep(.28,.77,mix(patch,swath,.62)+.22*(tuft-.5));
            vec3 meadow=mix(vec3(.196,.343,.114),vec3(.583,.582,.215),matting);
            float sward=1.-smoothstep(.22,.70,path);
            field=mix(field,meadow*(.83+.27*pigment+.14*speck),.45*sward);
            float fiber=noise(blades*vec2(.29,.68)+swath*1.8+vec2(0.,.17*small));
            float rake=(smoothstep(.45,.79,fiber)-smoothstep(.27,.62,tuft)*.49);
            field*=1.+(.20*rake+.088*(fine-.5))*grain*sward;
            field+=vec3(.061,.052,.026)*smoothstep(.45,.75,swath)*sward;
            c=mix(c,field,turf*(1.-snowCover));
        }
        // Soil pushed up against a slab forms a broken dark seam, then
        // a band of dry aggregate. Preserve painted lanes and intact pads.
        if(biome.z>.06&&biome.z<.93&&plan.x<.5&&biome.y<.14){
            float edge=biome.z+.31*ragged+.061*(fine-.5);
            float border=smoothstep(.10,.4,edge)*(1.-smoothstep(.46,.74,edge));
            float grit=smoothstep(.38,.83,speck+.23*(soil-.5));
            float shelter=border*(1.-snowCover)*(1.-road);
            vec3 soilEdge=mix(vec3(.292,.231,.144),vec3(.649,.584,.48),grit);
            soilEdge=mix(soilEdge,grass*.81,smoothstep(.49,.73,patch)*(1.-grit));
            c=mix(c,soilEdge,shelter*.54);
            c*=1.-.18*shelter*(1.-smoothstep(.016,.083,abs(edge-.51)));
            c=gravel(c,p,.56*shelter,aa);
        }
        if(road>.02&&plan.x<.5){
            float shoulder=smoothstep(.32,.53,biome.w)*(1.-smoothstep(.55,.69,biome.w));
            vec3 gravelEdge=mix(vec3(.597,.486,.343),vec3(.705,.653,.553),biome.z);
            c=mix(c,tarmac(grid,patch,speck,fine,climate.y),road*(sw.a<.05?.96:.18));
            c=mix(c,gravelEdge*(.82+.29*speck+.18*(fine-.5)),shoulder*.86);
            c=gravel(c,p,shoulder,aa);
        }
        if((plan.x>0.&&plan.x<5.)||plan.x>=7.){
            c=mix(streetPaint(tileId,grid,plan,patch,speck,fine,aa),c,snowCover*.76);
        }
        // Broken granular shoulders, including mapped multi-cell road pieces.
        float verge=1.-smoothstep(.045,.229,abs(biome.w-.43+.17*ragged));
        c=mix(c,vec3(.495,.429,.335)*(.71+.45*speck+.23*fine),verge*.46*(1.-snowCover));
        float rockFace=smoothstep(.24,.56,info.y+.5*ragged);
        if(rockFace>.001){
            vec2 r=vec2((p.x+((abs(n.x-n.y)<.1)?-p.y:p.y))*.68,world.z);
            vec3 rock=tile(r*.008+noise(r*.024)*.074,vec2(0,1));
            // A continuous mineral band runs around each exposed ledge.
            float vein=noise(p*.036+world.z*.039);
            float level=(world.z+vein*3.3+speck*.81)*.174;
            float seam=1.-smoothstep(.021,.203,abs(fract(level)-.5));
            float bed=hash(vec2(floor(level+.5),17.));
            rock*=mix(vec3(.797,.712,.645),vec3(1.23,1.14,.93),bed);
            rock*=.91+.24*vein-.274*seam+.146*(fine-.5);
            rock+=vec3(.193,.166,.131)*smoothstep(.55,.96,n.z)*vein;
            // Darken toward the foot and lift the lip so the break reads as height.
            rock*=.78+.3*smoothstep(.0,1.,fract(world.z/69.282+.02));
            // Faults cross several strata. Put warm light on the exposed lip.
            float fissure=fract((r.x+4.1*vein+.18*r.y)*.047);
            float aperture=smoothstep(.34,.72,small+.24*(vein-.5));
            rock*=1.-.38*aperture*(1.-smoothstep(.008,.062,abs(fissure-.5)));
            rock+=vec3(.12,.102,.063)*seam*aperture*smoothstep(.24,.73,n.z);
            // Lichens on shaded shelves, honey-coloured fracture edges.
            float crevice=smoothstep(.28,.79,noise(r*vec2(.064,.19)+vein*.48));
            float ledge=smoothstep(.19,.87,n.z)*smoothstep(.26,.66,vein);
            rock*=.83+.27*crevice+.17*n.z;
            rock=mix(rock,vec3(.278,.332,.115)*(.43+.85*small+.39*speck),
                     ledge*(1.-snowCover)*.76);
            rock+=vec3(.094,.061,.028)*smoothstep(.65,.92,crevice)*seam;
            // Crumbled stone at the base, dry exposed edges above.
            float baseMix=(1.-smoothstep(.23,.80,rockFace))*(1.-snowCover);
            float ledgeLight=smoothstep(.35,.82,n.z)*smoothstep(.25,.7,vein);
            vec3 talus=mix(vec3(.247,.192,.126),vec3(.614,.551,.426),speck);
            c=mix(c,talus,baseMix*rockFace*(.52+.36*small));
            rock*=.94+.116*ledgeLight+.053*crevice;
            rock=gravel(rock,p,.81*baseMix,aa);
            c=mix(c,rock,rockFace);
        }
        float shore=biome.y+ragged*.48;
        if(biome.x>.1&&shore<.8){
            float tide=sin(.59*grid.y+2.8*small+large*10.+.24*speck);
            vec3 beach=mix(sand*vec3(1.18,1.14,1.03),vec3(.96,.831,.564),.48);
            float ribs=sin(dot(p,vec2(.552,.297))+5.9*small+speck*1.23);
            beach*=.927+.081*small+.11*(fine-.5)+.044*tide+
                .042*ribs*(1.-smoothstep(.65,1.8,aa))*smoothstep(.28,.64,large);
            beach+=vec3(.044,.036,.023)*smoothstep(.64,.89,speck);
            float tideLine=shore+.096*(small-.51)+.047*(speck-.5);
            // The last wave leaves a thin glint as the wash recedes.
            float runup=.029*sin(.83*clockTime+large*7.+p.x*.024+p.y*.011);
            float damp=smoothstep(-.035,.245,tideLine+runup);
            float film=1.-smoothstep(.012,.066,abs(tideLine+runup-.18));
            beach+=film*vec3(.083,.103,.102)*smoothstep(.21,.71,small);
            beach=mix(beach,beach*vec3(.77,.83,.90)+vec3(.047,.053,.068),damp);
            beach*=1.-.13*(1.-smoothstep(.008,.057,abs(tideLine-.115)));
            beach*=1.-.28*smoothstep(.065,.46,shore+.075*speck);
            beach=gravel(beach,p,.64*smoothstep(.33,.67,small+.23*(large-.5)),aa);
            float line=biome.x+ragged+.14*(small-.5)+.05*(fine-.5);
            float wrack=smoothstep(.21,.4,line)*(1.-smoothstep(.39,.58,line));
            c=mix(c,beach,smoothstep(.12,.77,line));
            c*=1.-.21*wrack*smoothstep(.35,.71,patch);
            c=mix(c,vec3(.341,.298,.184)*(.79+.48*speck),
                wrack*smoothstep(.57,.79,small+.16*(fine-.5))*.57);
        }
        if(shore>.22)c=mix(c,ocean(p,shore,small,c),smoothstep(.22,.39,shore));
        c=mix(c,vec3(.774,.804,.82)*(.88+small*.2),climate.z*.38*(1.-smoothstep(.16,.49,shore)));
        c*=.62+.66*max(0.,dot(n,light));
    }else if(s<1.5){
        vec2 r=vec2((p.x+((abs(n.x-n.y)<.1)?-p.y:p.y))*.68,world.z);
        vec3 rock=tile(r*.008+noise(r*.024)*.074,vec2(0,1));
        float strata=.69+.38*noise(r*vec2(.09,.064));
        float shadeRock=.56+.47*smoothstep(.0,11.,mod(world.z+3.,69.282));
        c=rock*vec3(1.04,.99,.92)*strata*shadeRock*(.55+.69*max(0.,dot(n,light)))*(.66+.49*noise(r*vec2(.027,.13)));
    }else if(s<4.5){
        vec2 g=abs(fract(grid/42.4264)-.5);
        c=(s<2.5?vec3(.38,.36,.336):s<3.5?vec3(.24,.228,.19):vec3(.68,.63,.53));
        c*=.69+.39*small+.2*speck-.27*smoothstep(.476,.498,max(g.x,g.y));
    }else if(s>13.5){
        if(s<15.5){
            vec2 root=vec2(biome.x+biome.y,biome.y-biome.x)/60.;
            vec4 sw=texture2D(groundColor,(root-veilRect.xy)*veilRect.z);
            if(info.y<=1.&&sw.a>.4&&(sw.g-sw.b<.071||sw.r-sw.g>.034))discard;
            if(shadow.b>.54)discard;
            vec3 tip=mix(vec3(.421,.559,.228),vec3(.82,.724,.339),info.y);
            c=mix(vec3(.175,.248,.096),tip,biome.w);
            if(info.y<0.){
                vec3 leaf=mix(vec3(.238,.411,.111),vec3(.57,.623,.172),-info.y);
                c=mix(vec3(.086,.137,.049),leaf,smoothstep(-.03,.94,biome.w));
                c+=vec3(.072,.078,.02)*smoothstep(.66,.97,n.z);
            }
            if(s>14.5)c=info.y>.887?vec3(1.,.73,.069):vec3(1.,.966,.746);
            c*=.82+.27*max(0.,dot(n,light));
        }else{
            c=mix(vec3(.508,.423,.35),vec3(.767,.698,.553),info.y);
            c*=.566+.81*max(0.,dot(n,light));
        }
        c=mix(c,vec3(.81,.874,.96),climate.z*.81);
    }else if(s>6.5){
        // Crates, walls, sandbags and fences standing on the cell.
        float top=step(.9,info.y),lit=.50+.62*max(0.,dot(n,light));
        float wear=.82+.30*noise(world.xy*.55+world.z*.9);
        if(s<7.5){
            float planks=.86+.14*step(.5,fract(world.z*.31));
            c=vec3(.63,.46,.25)*planks*(.85+.3*noise(world.xy*vec2(1.9,.4)+world.z*3.));
            c=mix(c,vec3(.74,.58,.34),info.y);
        }else if(s<8.5){
            float course=.90+.10*step(.12,fract(world.z*.22));
            c=mix(vec3(.60,.61,.60),vec3(.80,.81,.79),top)*course;
        }else if(s<9.5){
            float course=.86+.14*step(.14,fract(world.z*.25));
            c=mix(vec3(.47,.22,.17),vec3(.33,.31,.30),top)*course;
        }else if(s<10.5){
            c=mix(vec3(.36,.27,.45),vec3(.62,.52,.72),top);
        }else if(s<11.5){
            float bag=.80+.20*step(.2,fract(world.z*.36+floor((world.x+world.y)*.11)*.5));
            c=vec3(.66,.58,.40)*bag;
        }else c=mix(vec3(.17,.16,.15),vec3(.34,.33,.31),info.y);
        c*=lit*wear;
    }else{
        c=s<5.5?mix(vec3(.57,.367,.069),vec3(1.,.879,.34),info.y):
            mix(vec3(.075,.39,.72),vec3(.64,.18,.47),info.y);
        bool gem=s>=5.5;
        vec3 base;
        if(gem){
            // Each stone is one of five jewel colours.
            float pick=fract(info.y*7.31);
            base=pick<.2?vec3(.05,.30,.95):pick<.4?vec3(.85,.06,.20):pick<.6?vec3(.05,.72,.36):
                 pick<.8?vec3(.62,.14,.86):vec3(.95,.97,1.);
        }else base=mix(vec3(.66,.43,.07),vec3(.98,.78,.22),info.y);
        float facet=max(0.,dot(n,light));
        vec3 h=normalize(v+light);
        float spec=pow(max(0.,dot(n,h)),gem?60.:22.);
        float fres=pow(1.-max(0.,dot(n,v)),2.5);
        if(gem){
            // Light entering a stone comes back out coloured: lit facets are
            // bright, the facets turned away stay deep but never black.
            c=base*(.30+1.25*facet)+base*base*.25;
            c+=mix(base,vec3(1.),.6)*fres*.55;
            c+=vec3(1.)*spec*1.9;
        }else{
            // Gold: the highlight keeps the metal's own colour.
            c=base*(.28+1.05*facet);
            c+=vec3(1.,.86,.46)*spec*1.25+vec3(.55,.40,.12)*fres*.5;
            c*=.86+.22*noise(world.xy*1.7+world.z*2.1);
        }
        float tw=noise(world.xy*.9+vec2(clockTime*1.7,-clockTime*1.1)+world.z*2.3);
        float glint=smoothstep(.80,.93,tw)*smoothstep(.15,.6,facet+spec);
        c+=(gem?vec3(1.):vec3(1.,.93,.66))*glint*(gem?1.25:.85);
    }
    if(s<.5&&biome.y<.12){
        float wear=shadow.b*(1.-.59*max(biome.w,biome.z));
        float ashes=smoothstep(.42,.76,shadow.b);
        c*=1.-wear*vec3(.58,.77,.78);
        float track=(1.-ashes)*smoothstep(.045,.36,wear);
        float lip=(1.-ashes)*smoothstep(.08,.19,wear)*(1.-smoothstep(.19,.29,wear));
        vec3 earth=mix(vec3(.232,.158,.091),vec3(.594,.422,.228),smoothstep(.14,.74,biome.x));
        earth=mix(earth,vec3(.347,.419,.513),climate.z);
        c=mix(c,earth*(.83+speck*.47),track*(.44+.26*climate.y));
        c+=lip*mix(vec3(.087,.065,.033),vec3(.235,.24,.25),climate.z);
        float rimAsh=smoothstep(.22,.47,shadow.b)*(1.-smoothstep(.45,.76,shadow.b));
        // Dust gives way to darker damp soil in rain and to slush in snow.
        c=mix(c,mix(vec3(.493,.374,.236),vec3(.262,.193,.147),climate.y),
              rimAsh*(.25+.33*small)*(1.-climate.z));
        c*=1.-ashes*.14*smoothstep(.27,.74,speck+.13*small);
        c=mix(c,vec3(.112,.092,.073)*(.57+.72*speck+.34*small),ashes*.85);
        c+=vec3(.092,.059,.021)*smoothstep(.22,.64,shadow.b)*(1.-ashes)*speck;
        // Map-locked fragments stay in the scar mask as dust disperses.
        if(shadow.b>.21){
            vec2 debris=grid*.23;
            float id=hash(floor(debris));
            vec2 chip=fract(debris)-.5;
            chip.x+=chip.y*(id-.5);
            float rim=max(abs(chip.x)*1.36,abs(chip.y)+.32*chip.x);
            float chips=(1.-smoothstep(.18,.31,rim))*smoothstep(.28,.74,id)*smoothstep(.21,.57,wear);
            vec3 rock=mix(vec3(.079,.067,.055),vec3(.52,.49,.425),smoothstep(-.11,.05,chip.x-chip.y));
            c=mix(c,rock, chips*.76);
        }
    }
    // Separate blue-grey pavement and grass from saturated team colours.
    // Keep markings, beaches, water, ore, snow and the reveal mask intact.
    if(s<.5&&biome.y<.12&&climate.z<.5){
        float paved=smoothstep(.23,.81,biome.z);
        float grass=smoothstep(.037,.142,c.g-c.b)*(1.-paved);
        vec3 mineral=vec3(dot(c,vec3(.28,.59,.13)));
        vec3 stone=mix(c,mineral*vec3(.964,1.,1.041),.65);
        c=mix(c,stone,.78*paved);
        c=mix(c,c*vec3(.896,1.002,.99)+vec3(.008,.014,.035),grass*.81);
    }
    // Hold back noisy terrain midtones at field zoom. Leave ores, paint,
    // cliff faces, water and fully revealed contact cues independent.
    if(s<.5&&biome.y<.12){
        float terrainLuma=dot(c,vec3(.26,.65,.09));
        float pale=smoothstep(.57,.93,terrainLuma);
        float ochre=smoothstep(.052,.19,c.r-c.b)*smoothstep(.28,.58,terrainLuma);
        vec3 sandTone=vec3(1.026,.988,.923);
        c*=mix(vec3(.959,.97,.984),sandTone,ochre*(1.-pale));
        c=mix(c,c*vec3(.952,.978,1.016),pale);
    }
    c*=1.-.54*shadow.g;
    // Cool, coloured shade keeps small units visible against a road.
    c*=mix(vec3(1.051,1.024,.969),vec3(.573,.638,.747),shadow.r);
    c=mix(vec3(dot(c,vec3(.27,.60,.13))),c,s<.5?.97:1.045);
    c*=mix(vec3(1),vec3(.69,.76,.82),climate.y);
    // The seed and ring radius are in terrain coordinates. The ripple
    // vanishes before the cell boundary and before subpixel aliasing.
    if(climate.w>.5&&climate.y>.02&&aa<1.65){
        float cover=s>.5?1.:smoothstep(.15,.62,biome.z+biome.w+.52*shadow.b)
                                *smoothstep(.45,.74,.34*small+.66*large);
        if(cover>.015){
            vec2 patch=p/13.;
            float seed=hash(floor(patch));
            float age=fract(clockTime*(1.39+seed*.8)+seed*47.);
            vec2 origin=vec2(.33+.34*seed,.33+.34*fract(seed*17.));
            float gap=abs(length(fract(patch)-origin)-age*.286)*13.;
            float ring=(1.-smoothstep(.046,.26+.77*aa,gap))*(1.-age);
            c+=vec3(.28,.34,.38)*ring*cover*climate.y*(1.-smoothstep(.46,1.65,aa));
        }
    }
    c*=mix(vec3(1),vec3(1.19,.80,.57),smoothstep(0.,.51,climate.x));
    c*=mix(vec3(1),vec3(.203,.38,.70),smoothstep(.51,1.,climate.x));
    float cloud=noise(.0027*p+vec2(.017,-.009)*clockTime)*.75+.25*large;
    if(climate.w>.5)c*=1.-vec3(.103,.081,.055)*cloudCover(p,clockTime)*(1.-climate.x);
    float skylight=smoothstep(.21,.74,cloud+.084*(small-.5));
    c*=mix(vec3(.819,.872,.935),vec3(1.145,1.10,1.027),skylight);
    if(s<.5&&biome.y<.16){
        float damp=climate.y*smoothstep(.45,.74,.34*small+.66*large);
        float horizon=pow(max(.0,1.-dot(n,v)),3.);
        if(damp>.001){
            float pool=damp*smoothstep(.15,.62,biome.z+biome.w+.52*shadow.b);
            vec2 wave=vec2(noise(p*.28+clockTime*.43),noise(p*.38-clockTime*.51))-.5;
            vec3 wetN=normalize(n+vec3(wave*.13,0.));
            vec3 refl=reflect(-v,wetN);
            float sky=smoothstep(-.12,.65,refl.z);
            vec3 env=mix(vec3(.29,.297,.282),vec3(.42,.589,.758),sky);
            float highlight=pow(max(.0,dot(refl,light)),56.);
            env+=vec3(1.,.89,.66)*highlight;
            c=mix(c,env*(1.-.79*climate.x),pool*(.19+.59*horizon)*(1.-.65*shadow.r));
        }
    }
    if(climate.w>.5){
        vec3 bank=texture2D(relief,cell*veilRect.z).rgb;
        float above=max(0.,world.z-bank.r*736.122);
        float lee=smoothstep(.02,1.65,bank.g*10.625-above/17.32);
        c*=1.-vec3(.38,.317,.218)*lee*(1.-.78*climate.x);
        c*=1.-.61*bank.b*(1.-smoothstep(1.,24.,above));
        vec3 radiance=vec3(0.);
        for(int i=0;i<sourceCount;i++){
            vec4 lamp=sources[2*i];
            vec3 d=lamp.xyz-world;
            float rr=dot(d,d);
            float w=max(0.,1.-rr*lamp.w);
            float incidence=max(0.,dot(n,d)*inversesqrt(rr+1.));
            radiance+=sources[2*i+1].rgb*w*w*(.42+.58*incidence);
        }
        c+=min(vec3(1.),radiance)*(.26+c*.73)*(1.+climate.x);
    }
    vec3 tileState=texture2D(veil,(floor(cell)+.5)*veilRect.z).rgb;
    bool opening=clockTime>0.&&clockTime<revealUntil;
    if(tileState.b>0.){
        // Feather only the inside of the affected boundary. Filtered light
        // from an adjacent tile cannot mark an unaffected tile as hazardous.
        vec2 rad=texture2D(veil,cell*veilRect.z).ba;
        c=mix(c,fallout(c,p,rad.x),smoothstep(.49,.95,rad.y));
    }
    float opacity=1.,mist=0.;
    float bloom=opening?revealMist(cell):0.;
    if(mask<.97||info.x<.28||bloom>.001){
        float drift=noise(p*.029+vec2(.054,-.028)*clockTime)-.5;
        // The host cell mask alone determines what geometry is revealed.
        // In the narrow fade band, bound the change to a fraction of one
        // cell. Five taps prevent isolated dark sprite pixels punching holes.
        float edgeMask=mask+.021*drift+.011*(large-.5);
        vec2 local=vec2(shade.x,1.-shade.y);
        if(mask>.29&&mask<.77&&local.x>0.&&local.y>0.&&
           local.x*view.x<view.x-168.&&local.y*view.y<view.y-32.){
            vec2 d=vec2(2./view.x,0.),e=vec2(0.,1.6/view.y);
            float visible=.2*(litSample(local)+litSample(local+d)+litSample(local-d)
                +litSample(local+e)+litSample(local-e));
            // Constrain only the transition band. Suppress isolated
            // light beyond the original scalloped edge without sampling
            // the sidebar, and keep the original fully open cells intact.
            float edgeWeight=1.-smoothstep(.57,.77,mask);
            edgeMask+=edgeWeight*(.104*(visible-.5)-.018*(1.-visible));
        }
        // Ease the illuminated side without increasing the explored area.
        float edge=smoothstep(.382,.750,edgeMask);
        edge*=edge*edge*(edge*(edge*6.-15.)+10.)*.26+.74;
        // Shade the revealed side only. Never brighten a closed mask or
        // postpone the host's re-shrouding decision.
        opacity=edge*smoothstep(.015,.28,info.x);
        mist=bloom*smoothstep(.35,.83,mask);
        float curl=noise(p*.046+vec2(.11,.024)*clockTime);
        float tendril=noise(p*.025+curl*.54-vec2(.083,.037)*clockTime);
        mist*=.68+.46*tendril;
        opacity*=1.-.37*mist;
        c=mix(c,vec3(.109,.163,.19)*(.54+.55*curl),mist*(.31+.46*curl));
        float rim=(1.-smoothstep(.50,.89,edgeMask))*edge;
        c+=rim*vec3(.047,.084,.093)*(.54+.76*curl);
        // Let bright facets catch light at the lit side of a partial cell.
        // The opacity stays zero wherever the terrain mask is closed.
        if(s>4.5&&s<13.5)opacity=sqrt(opacity);
        // Unlit ground is built but never drawn, so nothing shows through the shroud.
        if(opacity<.004)discard;
    }
    c=mix(vec3(.008,.014,.019),c,opacity*(1.-.28*mist));
    gl_FragData[0]=vec4(c,1.);
    // shade is the perspective-correct native projection of this exact
    // triangle. Encode two signed 14-bit coordinates in four UNORM bytes.
    vec2 native=floor(clamp(vec2(shade.x,1.-shade.y)*view+8192.,0.,16383.));
    gl_FragData[1]=vec4(mod(native,256.),floor(native/256.)+vec2(0.,128.))/255.;
}
