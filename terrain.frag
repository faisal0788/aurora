#version 120
// Input is the final visible field. Alpha is a temporary material mask.
uniform sampler2D source,earth,sunlight,concrete;
uniform vec3 lens;
uniform vec4 climate;
uniform float shadowed;
vec2 sampleUV;
float eclipse(vec2 point){
    if(shadowed<.5)return 0.;
    vec2 p=vec2(point.x,1.-point.y);
    vec2 e=vec2(1./3072.,1./2048.);
    float h=texture2D(sunlight,p).r;
    float r=1.2+min(8.,h*24.);
    float shadow=0.;
    for(int j=0;j<9;j++){
        float f=float(j);
        vec2 g=vec2(cos(f*2.39996),sin(f*2.39996));
        shadow+=smoothstep(.0002,.006,texture2D(sunlight,p+sqrt(f/8.)*g*e*r).r);
    }
    return shadow/9.;
}
uniform float textured;
vec3 materialAt(vec2 p,vec2 tile){
    vec2 t=.5-.5*abs(mod(p,2.)-1.);
    return texture2D(earth,t*.982+.0045+tile*.5).rgb;
}
uniform vec2 size,offset;
uniform float time,detail;
varying vec2 uv,roughNormal;
vec4 at(vec2 delta){return texture2D(source,sampleUV+delta/size);}
float lum(vec3 c){return dot(c,vec3(.26,.62,.12));}
float hash(vec2 p){vec3 n=fract(p.xyx*vec3(.1031,.11369,.13787)); n+=dot(n,n.yzx+19.19); return fract((n.x+n.y)*n.z);}
float noise(vec2 p){
    vec2 a=floor(p),u=fract(p);
    u=u*u*(3.-2.*u);
    return mix(mix(hash(a),hash(a+vec2(1,0)),u.x),mix(hash(a+vec2(0,1)),hash(a+1.),u.x),u.y);
}
float metal(vec4 s){return smoothstep(.55,.95,s.a);}
float heat(vec3 c){return smoothstep(.83,1.,c.r)*smoothstep(.30,.72,c.g)*(1.-smoothstep(.2,.55,c.b));}
float liquid(vec3 c){
    // The native water ramp is dithered. Judge the neighbourhood rather
    // than treating each gray-blue palette entry as a separate material.
    return smoothstep(.005,.043,c.b-c.r)*smoothstep(-.025,.024,c.b-c.g)
         *smoothstep(.103,.196,c.g)*(1.-smoothstep(.38,.54,c.r));
}
vec3 filtered(vec3 c, vec3 a,vec3 b,vec3 d,vec3 e){
    vec4 l=vec4(lum(a),lum(b),lum(d),lum(e));
    vec4 wt=1./(1.+130.*(l-lum(c))*(l-lum(c)));
    return (1.35*c+a*wt.x+b*wt.y+d*wt.z+e*wt.w)/(1.35+dot(wt,vec4(1.)));
}
void main(){
    vec2 screen=uv*size;
    vec2 pix=screen/lens.z+lens.xy;
    if(screen.x>=size.x-168.||screen.y>=size.y-32.)pix=screen;
    sampleUV=pix/size;
    vec2 world=pix+offset;
    vec4 raw=at(vec2(0));vec3 src=raw.rgb;
    // Refinish the console rails in gunmetal. Preserve the radar, live
    // production tiles, numbers, cursor, tooltips and bottom command icons.
    if(pix.x>=size.x-168.||pix.y>=size.y-32.){
        float x=pix.x-size.x+168.,y=pix.y;
        bool cutout=(y<19.&&x>10.&&x<158.)||(y>40.&&y<161.&&x>10.&&x<158.);
        float hi=max(max(src.r,src.g),src.b),lo=min(min(src.r,src.g),src.b);
        bool bank=y>226.&&y<size.y-52.&&x>21.&&x<146.;
        if(!cutout && (hi-lo<.18 || hi<.12) && hi<.92 && (!bank || hi<.065)){
            vec3 graphite=vec3(.045,.074,.125)+vec3(.24,.29,.36)*lum(src);
            if(bank){
                vec2 q=mod(vec2(x-21.,y-227.),vec2(62.,50.));
                graphite+=.016*vec3((50.-q.y)/50.);
            }
            src=mix(src,graphite,.87);
        }
        gl_FragColor=vec4(src,1.);return;
    }
    if(dot(src,src)<.0002){gl_FragColor=vec4(src,1);return;}
    // Guard bright primary cursor strokes, outlines and selection strips.
    if((src.g>.92 && max(src.b,src.r)<.04)||min(min(src.r,src.g),src.b)>.99){gl_FragColor=vec4(src,1);return;}
    float unit=metal(raw);
    vec4 l=at(vec2(-1,0)),r=at(vec2(1,0)),u=at(vec2(0,-1)),d=at(vec2(0,1));
    vec3 mean=(l.rgb+r.rgb+u.rgb+d.rgb)*.25;
    vec3 soft=filtered(src,l.rgb,r.rgb,u.rgb,d.rgb);
    if(detail>1.5 && unit<.05){
        vec2 dir=(step(vec2(.5),fract(pix))-.5)*2.;
        vec3 a=at(vec2(dir.x,0)).rgb,b=at(vec2(0,dir.y)).rgb,z=at(dir).rgb;
        float span=length(a-b);
        vec3 diagonal=mix((a+b)*.5,src,smoothstep(.05,.37,span));
        soft=mix(soft,mix((a+b)*.40+z*.20,diagonal,smoothstep(.09,.33,length(z-src))),.47);
    }
    vec3 c=mix(soft,src,.36+unit*.47);
    vec3 base=c;
    vec3 lagoon=vec3(0.);
    float farLight=0.,occlusion=0.,embers=0.,water=0.;
    for(int j=0;j<8;++j){
        float angle=float(j)*.785398;
        vec2 ray=vec2(cos(angle),sin(angle));
        vec4 nearS=at(ray*3.0+vec2(0.,-1.8));
        vec4 farS=at(ray*7.+vec2(-2.,-5.));
        farLight+=lum(farS.rgb);
        occlusion+=.4*metal(nearS)+.6*metal(farS);
        embers+=heat(nearS.rgb)*(1.-metal(nearS))*.7+heat(farS.rgb)*(1.-metal(farS))*.3;
        lagoon+=nearS.rgb+farS.rgb;
        water+=.5*(liquid(farS.rgb)+liquid(nearS.rgb));
    }
    // Break up tiled ground with map-locked pigment and moving cloud shade.
    vec2 p=world*vec2(1.,1.7);
    float f=noise(p*.011)*.5+noise(p*.036)*.32+noise(p*.085)*.18;
    float grass=smoothstep(.046,.21,mean.g-mean.b)*smoothstep(-.09,.02,mean.g-mean.r)*(1.-unit);
    float light=noise(p*.0026+vec2(time*.021,-time*.012))*.70+noise(p*.006+time*.028)*.30;
    float ground=lum(c);
    vec3 turf=mix(vec3(.44,.72,.57),vec3(.92,.90,.54),smoothstep(.22,.78,f));
    vec3 sod=mix(ground*turf,c,.25)*(.73+.30*f);
    float wind=noise(p*.16+vec2(sin(time*1.4+p.y*.08)*.35,0.));
    sod*=1.+(wind-.5)*.083;
    c=mix(c,sod,grass);
    // World-space atlas. Orthogonal frequencies and mirrored edges avoid seams.
    if(textured>.5 && unit<.5){
        vec2 texpos=p*.0041+noise(p*.019)*.024;
        vec2 rot=mat2(.82,-.573,.573,.82)*texpos;
        vec3 lawn=materialAt(texpos,vec2(0,0))*.71+materialAt(rot*.62,vec2(0,0))*.29;
        float earthy=smoothstep(.008,.12,mean.g-mean.b)*smoothstep(-.144,.016,mean.g-mean.r);
        float dry=smoothstep(.055,.172,mean.r-mean.b)*smoothstep(.014,.143,mean.r-mean.g);
        float stone=(1.-smoothstep(.014,.123,length(mean.rg-mean.gb)))*smoothstep(.13,.36,ground);
        float snow=stone*smoothstep(.71,.91,ground);
        vec3 sand=materialAt(rot*.93,vec2(1,0));
        vec3 scree=materialAt(texpos*1.4,vec2(0,1));
        vec3 frost=materialAt(rot*.67,vec2(1,1));
        vec3 pasture=lawn*vec3(.79,.976,1.14)+vec3(.006,.031,.045);
        vec3 flora=mix(pasture,sand*.78,smoothstep(.71,.89,f)*.56);
        flora*=clamp(lum(mean)*1.69+.33,.52,1.32);
        vec3 dark=flora*vec3(.6,.89,.89);
        flora=mix(dark,flora,smoothstep(.21,.71,f));
        float contrast=smoothstep(.04,.30,length(src-mean));
        float keep=1.-contrast*.71;
        vec3 turfBase=mix(flora,ground*vec3(.8,.9,.56),.27);
        c=mix(c,turfBase,earthy*.86*keep);
        c=mix(c,sand*(.43+lum(mean)*.86),dry*.65*keep);
        c=mix(c,scree*(.41+lum(mean)*1.34),stone*.43*keep);
        c=mix(c,frost*(.51+lum(mean)*.57),snow*.69*keep);
        // Prefilter the host's low-resolution palette before choosing a
        // surface. Keep high-frequency detail in world coordinates.
        vec3 avg=.5*mean+.125*(at(vec2(2,1)).rgb+at(vec2(-2,-1)).rgb+at(vec2(1,-2)).rgb+at(vec2(-1,2)).rgb);
        float vegetation=smoothstep(.009,.078,avg.g-avg.b)*smoothstep(-.06,.012,avg.g-avg.r);
        float local=lum(avg);
        float openLand=smoothstep(.09,.24,local)*(1.-smoothstep(.64,.85,local));
        float contour=1.-smoothstep(.122,.284,length(src-avg));
        float field=vegetation*openLand*contour;
        float small=noise(p*.37);
        float shade=noise(p*.073+.093*noise(p*.15));
        float clump=smoothstep(.19,.81,.73*f+.19*shade+.08*small);
        vec3 meadow=mix(vec3(.19,.21,.112),vec3(.574,.521,.295),clump);
        vec3 chaff=materialAt(.0066*p+vec2(.1,.05)*f,vec2(.0));
        float blade=lum(lawn)*.55+.45*lum(chaff);
        meadow*=clamp(.103+blade*2.52,.38,1.79);
        meadow=mix(meadow,meadow*(.55+1.1*local),.58);
        float dryTuft=smoothstep(.61,.76,clump*.72+small*.13+.15*shade);
        meadow=mix(meadow,sand*vec3(.82,.83,.72),.57*dryTuft);
        meadow+=vec3(.18,.157,.063)*smoothstep(.46,.72,lum(chaff));
        c=mix(c,meadow,field*.945);
        if(shadowed>.5){
        }
    }
    // Blue surface ripples need blue neighbours, so small team markings survive.
    vec3 surfColor=(mean*4.+src+at(vec2(2,2)).rgb+at(vec2(-2,2)).rgb+
                    at(vec2(-2,-2)).rgb+at(vec2(2,-2)).rgb)/9.;
    // Asphalt is also blue-gray. Separate it from water with a wider
    // neighbourhood and require the blue tint to persist across it.
    vec3 extent=.55*surfColor+(.45/16.)*lagoon;
    float ramp=smoothstep(.042,.067,extent.b-extent.r)*smoothstep(.026,.046,extent.b-extent.g);
    float ocean=liquid(surfColor)*smoothstep(3.55,5.26,water)*(1.-unit)*ramp;
    ocean*=1.-smoothstep(.12,.25,length(src-surfColor));
    ocean*=1.-smoothstep(.24,.34,abs(src.r-src.g))*(1.-smoothstep(.32,.54,src.g));
    if(ocean>.01){
        // Intersecting wave trains stretch along the sun's reflection.
        // Broad ripples set the normals. Capillary waves break the glints.
        vec2 axis=vec2(.717,.697), ortho=vec2(-axis.y,axis.x);
        vec2 xy=world*vec2(1.,1.74);
        vec2 v=vec2(dot(xy,axis),dot(xy,ortho));
        float e=noise(v*.046+time*.14);
        float h=noise(v*vec2(.12,.225)+time*vec2(.09,.63)+.71*e);
        float s=noise(v*vec2(.234,.66)+time*vec2(.25,1.23)+.32*h);
        float b=noise(v*vec2(.53,1.25)+vec2(.31,1.85)*time);
        float wave=.36*e+.38*h+.19*s+.07*b;
        // Derive shallows from the visible shore. The distance samples
        // stay fixed to this map, including when zoomed.
        float coast=0.;
        for(int j=0;j<8;j++){
            float a=float(j)*.785398;
            vec2 ray=vec2(cos(a),sin(a)*.5);
            vec3 dry1=at(ray*17.).rgb,dry2=at(ray*35.).rgb;
            coast+=.62*smoothstep(.029,.145,dry1.r-dry1.b)+.38*smoothstep(.029,.145,dry2.r-dry2.b);
        }
        float shallows=smoothstep(.05,3.28,coast);
        float bank=max(smoothstep(.26,.67,lum(surfColor)),shallows*.85);
        float glitter=smoothstep(.65,.84,.29*e+.36*h+.23*s+.12*b);
        vec3 deep=mix(vec3(.223,.333,.385),vec3(.437,.664,.632),bank);
        deep=mix(deep,vec3(.71,.77,.708),smoothstep(.58,.78,ground));
        vec3 ripples=deep+vec3(.39,.34,.31)*(wave-.48)+vec3(.127,.135,.147)*(h-.31);
        ripples+=vec3(.89,.842,.744)*glitter*(.72+.29*e);
        float shore=max(1.-smoothstep(3.06,6.54,water),.45*shallows);
        float drift=sin(time*1.97-.026*world.x+.57*e);
        float surf=smoothstep(.43,.72,wave+.28*shore+.125*drift);
        float front=abs(lum(surfColor)+shallows*.20-(.468+.062*drift+.03*s));
        float lace=(1.-smoothstep(.012,.087,front))*smoothstep(.32,.7,.57*h+.43*b);
        ripples+=vec3(.363,.315,.267)*lace;
        ripples=mix(ripples,vec3(.93,.906,.818),surf*smoothstep(.13,.92,shore)*.91);
        c=mix(c,ripples,ocean);
    }
    // Grazing light on the displaced terrain, plus a cool highlight on waves.
    float slope=dot(roughNormal,vec2(.083,.071));
    c*=1.+slope*(.68*grass+.76*ocean);
    c+=vec3(.046,.055,.067)*ocean*pow(max(0.,dot(roughNormal,vec2(.34,.64))),6.);
    float edge=clamp((lum(src)-lum(mean))*.20,-.052,.052);
    float ao=clamp((ground-farLight*.125)*.22,-.08,.052);
    c+=vec3(edge*(1.-grass*.83)+ao)*(1.-ocean);
    c*=mix(vec3(.74,.82,.97),vec3(1.12,1.07,.94),smoothstep(.19,.82,light));
    c*=1.-.058*occlusion*(1.-unit);
    // Reconstruct the high-resolution vehicle samples at the actual screen
    // position. Preserve unit edges, health bars and occlusion from the host.
    if(detail>1.5 && unit>.5){
        vec2 st=pix*detail-.5, f=fract(st);
        vec2 t=(floor(st)+.5)/detail-pix;
        vec4 q=mix(mix(at(t),at(t+vec2(.5,0)),f.x),
                   mix(at(t+vec2(0,.5)),at(t+vec2(.5)),f.x),f.y);
        base=mix(base,q.rgb,.84*smoothstep(.60,.95,q.a));
    }
    // Neutral paint in daylight and a narrow edge highlight.
    float rim=clamp(1.-.45*metal(u)-.35*metal(l)-.20*metal(at(vec2(-2,-2))),0.,1.);
    vec3 hull=base*vec3(.989,1.,.978)+.46*edge+rim*vec3(.085,.088,.073)+.067*(lum(u.rgb)-lum(d.rgb));
    hull*=.95+.086*light;
    hull-=.26*max(vec3(0.),hull-.71);
    c=mix(c,hull,unit);
    vec3 film=mix(vec3(.038,.055,.083),vec3(1.03,1.01,.96),clamp(c*1.09-.054,0.,1.));
    c=mix(c,film,.77);
    c+=vec3(1.,.39,.095)*min(.54,embers*.075+heat(src)*.33)*(1.-unit*.84);
    float nite=climate.x;
    float dusk=1.-smoothstep(.04,.5,abs(nite-.52));
    vec3 tint=mix(vec3(1.),vec3(.42,.54,.78),nite);
    c*=tint*mix(vec3(1.),vec3(1.14,.846,.74),dusk);
    float occl=eclipse(sampleUV);
    c*=mix(vec3(1.),vec3(.477,.504,.585),occl*(1.-.33*climate.y));
    c*=1.-.11*climate.y;
    if(shadowed>.5){
        float contact=texture2D(sunlight,vec2(sampleUV.x,1.-sampleUV.y)).g;
        c*=1.-min(.99,contact)*vec3(.79,.77,.715);
    }
    if(ocean>.05){
        vec2 dp=vec2(.02*sin(pix.y*1.2+time*1.6),.032*cos(pix.x*.3-time));
        float foam=smoothstep(.58,.88,noise(p*vec2(.18,.48)+dp+time*.54));
        c+=vec3(.16,.163,.174)*foam*ocean*(.32+.66*light)*(.75-.43*nite);
        float silver=smoothstep(.76,.98,noise(p*vec2(.042,.31)+vec2(time*.36,time*.53)));
        c+=vec3(.74,.86,.97)*silver*ocean*.234;
    }
    if(climate.y>.01){
        float wet=smoothstep(.6,.9,noise(p*.048)+.1*noise(p*.47));
        c+=climate.y*wet*vec3(.074,.095,.114)*(1.-unit);
    }
    if(climate.z>.1){
        float cover=smoothstep(.17,.68,noise(p*.016)+.22*wind-.72*abs(slope));
        vec3 frost=materialAt(p*.0035,vec2(1.,1.))*.64+vec3(.17,.19,.22);
        if(textured<.5)frost=vec3(.67,.71,.76);
        c=mix(c,frost*tint*(.85+.2*light),(.11+.62*cover)*(.29+.71*grass)*(1.-unit)*(1.-ocean)*(1.-occl*.66));
    }
    float fog=smoothstep(.37,.96,light)*(.071+.084*climate.y);
    c=mix(c,vec3(.68,.75,.83)*tint,fog);
    float warmth=.055*(1.-nite)*(1.-ocean*.62);
    c=mix(c,vec3(.824,.724,.613),warmth);
    gl_FragColor=vec4(c,1.);
}
