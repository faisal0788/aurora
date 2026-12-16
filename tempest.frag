#version 120
// Map-space volumes, rendered into a separate premultiplied RGBA layer.
varying vec2 tc;
varying vec4 ink;
uniform sampler2D depthField,noiseMap;
uniform vec4 view,basis,lens,window,origin,strikes[6];
uniform float strength;
uniform int mode;
float sat(float t){return clamp(t,0.,1.);}
float sq(float x){return x*x;}
float densityNoise(vec3 p){
    vec3 b=floor(p),u=fract(p);
    u=u*u*(3.-2.*u);
    vec2 uv=b.xy+vec2(17.,37.)*b.z+u.xy;
    vec2 n=texture2D(noiseMap,(uv+.5)/256.).rg;
    return mix(n.x,n.y,u.z);
}
float billows(vec3 p){
    float a=densityNoise(p);p=vec3(p.y,-p.z,p.x)*2.09+9.4;
    a+=.52*densityNoise(p);p=vec3(p.z,-p.x,p.y)*2.04+6.8;
    a+=.25*densityNoise(p);p=vec3(p.y,p.x,-p.z)*2.11-1.8;
    a+=.125*densityNoise(p);
    if(lens.z>.5)a+=.065*densityNoise(p*2.27);
    return a-.96;
}
float viewDepth(vec2 uv){
    float nd=(.5-texture2D(depthField,uv).r)*8192.;
    return nd/max(.08,1.+nd*lens.y);
}
void ribbon(){
    float dep=viewDepth((gl_FragCoord.xy-window.xy)/window.zw);
    float a=ink.r*smoothstep(-1.,2.,tc.y-dep);
    if(ink.b>.5){
        vec2 d=vec2(2.*tc.x,2.*ink.g-1.);
        float r2=dot(d,d);
        vec3 light=vec3(.25,.91,.031)*.57*exp(-3.2*r2)+vec3(.86,1.,.28)*exp(-29.*r2);
        gl_FragColor=vec4(light*a,0.);
        return;
    }
    float d=abs(tc.x);
    vec3 rim=ink.g>.5?vec3(1.,.31,.035):vec3(.22,.46,1.);
    vec3 core=ink.g>.5?vec3(1.,.77,.21):vec3(1.16,1.26,1.5);
    float width=ink.g>.5?.45:.196;
    vec3 light=core*(1.-smoothstep(.012,width,d))+rim*(.55*exp(-d*3.9)+.21*exp(-d*10.));
    gl_FragColor=vec4(light*a,0.);
}
vec2 clipVolume(vec3 ro,vec3 rd,vec3 center,vec3 size,float ground){
    vec3 r=(ro-center)/size,d=rd/size;
    float b=dot(r,d),a=dot(d,d);
    float discriminant=b*b-a*(dot(r,r)-1.);
    if(discriminant<0.)return vec2(0.);
    float chord=sqrt(discriminant);
    return vec2((-b+chord)/a,max((-b-chord)/a,ground));
}
void integrate(inout vec4 volume,vec3 tint,float extinction){
    float weight=(1.-volume.a)*(1.-exp(-max(extinction,0.)));
    volume+=vec4(tint,1.)*weight;
}
vec3 thermal(float heat){
    vec3 c=mix(vec3(.14,.075,.078),vec3(.77,.105,.025),smoothstep(.02,.44,heat));
    c=mix(c,vec3(1.24,.42,.037),smoothstep(.33,.66,heat));
    c=mix(c,vec3(1.48,1.03,.24),smoothstep(.59,.9,heat));
    return mix(c,vec3(1.65,1.39,1.14),smoothstep(.89,1.27,heat));
}
vec4 eruption(vec3 ro,vec3 rd,float ground,float t,float jitter){
    float form=1.-exp(-3.5*t),cool=smoothstep(.65,5.5,t);
    float lift=1.-exp(-.48*t);
    float high=15.+form*83.+lift*210.;
    float r=11.+form*59.+lift*78.;
    float rolling=smoothstep(.16,1.24,t);
    vec3 cap=vec3(t*3.,-t*1.65,high);
    vec3 base=ro+rd*ground;
    float range=length(base.xy);
    float shock=22.+495.*(1.-exp(-1.27*t));
    float edge=6.+t*19.;
    float halo=exp(-sq((range-shock)/edge));
    float blast=exp(-t*2.3),light=exp(-t*.67);
    float height=exp(-max(base.z,0.)*.0125);
    float near=exp(-dot(base.xy,base.xy)/85000.);
    float pulse=exp(-sq((t-.13)*6.));
    float phase=1.-smoothstep(5.3,8.46,t);
    // Wash the visible surfaces in warm light and leave a soft, broken
    // dust front on the ground. Nothing samples colour beneath the fog.
    vec3 glow=vec3(1.,.45,.113)*(near*(.38*light+blast*.56)+pulse*.23);
    if(range<620.){
        float streak=densityNoise(base*.091-vec3(0.,t*1.9,t));
        float broken=halo*(.43+.67*streak);
        float lip=exp(-sq((range-shock)/(3.+t*2.7)));
        float wake=exp(-sq((range-shock*.87)/(edge*1.7)));
        glow+=(vec3(1.,.56,.19)*broken+vec3(1.,.9,.52)*lip+
              vec3(.57,.32,.15)*wake*streak)*height*exp(-.94*t);
        glow+=vec3(.97,.24,.04)*exp(-sq(range/143.))*exp(-t*.34)*(.42+.17*streak);
    }
    if(texture2D(depthField,tc).r>=.99999)glow=vec3(0.);
    vec3 centerRay=ro+rd*(dot(cap-ro,rd)/dot(rd,rd));
    float glare=exp(-dot(centerRay-cap,centerRay-cap)/(r*r*2.1));
    glow+=vec3(1.,.36,.042)*glare*(.39*light+.71*blast);
    vec4 vol=vec4(0.);
    float extent=max(128.,r*1.63);
    vec2 segment=clipVolume(ro,rd,vec3(cap.xy*.5,high*.56),
        vec3(extent*1.23,extent*1.23,high*.69+r*.93),ground);
    if(segment.x>segment.y){
        float stepSize=(segment.x-segment.y)/(lens.z>.5?52.:32.);
        float depth=segment.x-jitter*stepSize;
        for(int i=0;i<52;i++){
            if(depth<=segment.y||vol.a>.991)break;
            vec3 p=ro+rd*depth;
            depth-=stepSize;
            if(p.z<.15)continue;
            float h=p.z/high;
            vec3 q=p-cap;
            float d=length(q.xy);
            float capY=q.z/(r*(.73-.33*rolling));
            float torus=length(vec2((d/r-.64)/.405,capY+.115))-1.;
            float dome=length(vec2(d/r,(capY-.32)*1.23))-.87;
            float crown=mix(length(q)/r-1.,min(dome,torus*.67),rolling);
            vec2 drift=cap.xy*sat(h)+vec2(sin(h*9.-t),cos(h*7.+t))*(r*.068);
            float shaft=length(p.xy-drift);
            float column=shaft/(r*(.227+.22*sq(2.*h-1.)+.15*exp(-p.z*.042)))-1.;
            column=max(column,(h-.93)*4.);
            float skirt=length(vec2((length(p.xy)-r*.91)/(r*.53),p.z/(r*.32)))-1.;
            if(crown>.37&&column>.65&&skirt>.42)continue;
            vec3 move=p*.031;
            if(crown<column&&crown<skirt){
                move=(q+vec3(0.,0.,high*.22))*.034;
                move.xy*=1.+.12*sin(capY*2.4+t*1.64);
                move.z-=t*.76+.43*sin(4.2*d/r+t);
            }else move.z-=1.95*t;
            float turb=billows(move);
            float bell=sin(atan(q.y,q.x)*10.+.58*t+1.12*sin(capY*3.));
            float puff=densityNoise(move*.61+vec3(.2,.13,.08)*t);
            turb+=.31*(puff-.48)+.113*bell*rolling*sat(d/r);
            float body=min(crown,min(column*.51,skirt*.67+.11));
            float dens=sat((.052-body+turb*.44-.174*cool)*4.15);
            if(dens<.006)continue;
            float underside=sat(.46-.54*capY);
            float shade=densityNoise(move+vec3(-.32,.18,.46));
            float hot=(1.11+.19*underside-.42*sat(d/r)-.43*turb-.33*shade);
            hot+=.62*blast+.084*sin(2.*capY+t*3.);
            hot-=cool*.89+.128*t;
            float seam=exp(-sq((capY+.51+.51*turb)*1.76))*rolling*sat(d/r*2.);
            hot+=seam*.38;
            if(column<min(skirt,crown)){
                hot+=.215-.18*cool+.15*sin(h*11.+t);
            }else if(skirt<min(crown,column)){
                hot-=.39+.24*t;
                dens*=.42*(1.-smoothstep(1.,4.4,t));
            }
            float sunlight=sat(.48-.48*q.x/r+.31*clamp(capY,-1.,1.)+1.06*(turb-shade+.46));
            if(column<crown)sunlight=sat(.42-.74*(p.x-drift.x)/r+.67*(turb-shade+.45));
            vec3 soot=mix(vec3(.09,.054,.081),vec3(.64,.557,.471),sunlight);
            soot+=vec3(.39,.115,.036)*underside*(1.-cool)*(.47+.51*dens);
            if(skirt<min(column,crown))soot=mix(vec3(.27,.15,.11),vec3(.72,.55,.37),sunlight);
            vec3 col=mix(soot,thermal(hot),smoothstep(.005,.34,hot));
            col+=vec3(.59,.105,.022)*seam*(1.-smoothstep(1.35,4.65,t));
            col+=vec3(.31,.13,.022)*(1.-cool)*sat(1.-dens)*light;
            integrate(vol,col,stepSize*.088*dens*(.2+.8*form)*phase);
        }
    }
    vol.rgb+=glow*(1.-.88*vol.a)*phase;
    vol.rgb+=vec3(1.,.87,.53)*pulse*.29;
    return vol*(1.-smoothstep(6.05,8.42,t));
}
float ionLight(vec3 p,float radius){
    float lum=0.;
    for(int i=0;i<6;i++){
        vec3 a=p-strikes[i].xyz;
        lum+=strikes[i].w*exp(-dot(a,a)/(radius*radius));
    }
    return lum;
}
vec4 tempest(vec3 ro,vec3 rd,float ground,float t,float jitter){
    vec3 surface=ro+rd*ground;
    float lum=ionLight(surface,143.);
    float warm=ionLight(surface,47.);
    float ripple=0.;
    for(int i=0;i<6;i++){
        float rad=length(surface.xy-strikes[i].xy);
        ripple+=exp(-sq((rad-69.*(1.-strikes[i].w))/3.8))*strikes[i].w;
    }
    float s=1.-smoothstep(0.,680.,length(surface.xy));
    float flash=0.;
    for(int i=0;i<6;i++)flash=max(flash,strikes[i].w);
    vec4 field=vec4(vec3(.019,.039,.10)*(.81+.82*s),.29+.24*s);
    field.rgb+=vec3(.13,.23,.65)*lum+vec3(.42,.78,1.)*warm+vec3(.046,.061,.119)*flash;
    field.a*=1.-.71*sat(lum);
    field.rgb+=vec3(.23,.54,.92)*ripple*exp(-abs(surface.z)*.045);
    vec4 vol=vec4(0.);
    vec2 segment=clipVolume(ro,rd,vec3(0.,0.,268.),vec3(397.,343.,118.),ground);
    if(segment.x>segment.y){
        float stepSize=(segment.x-segment.y)/(lens.z>.5?40.:25.);
        float depth=segment.x-jitter*stepSize;
        for(int i=0;i<40;i++){
            if(depth<=segment.y||vol.a>.987)break;
            vec3 p=ro+rd*depth;
            depth-=stepSize;
            float edge=length(p.xy/vec2(301.,221.));
            float body=length(vec2(edge,(p.z-268.)/69.));
            if(body>1.33)continue;
            vec3 flow=p*.021+vec3(-.225*t,.17*t,t*.082);
            flow.x+=.53*sin(flow.y*.84+.64*t);
            float f=billows(flow);
            float den=sat((.95-body+f*.56)*3.42);
            if(den<=.001)continue;
            float light=ionLight(p-vec3(0.,0.,248.),125.);
            float rim=sat(.56+(p.z-237.)*.0095-p.x*.0017+.79*(f-densityNoise(flow+vec3(-.51,.11,.44))));
            vec3 clouds=mix(vec3(.049,.053,.128),vec3(.33,.405,.58),rim);
            clouds+=vec3(.32,.124,.62)*sat(light*1.34+flash*.082);
            clouds+=vec3(.21,.59,1.15)*light*light*(1.24-f);
            integrate(vol,clouds,stepSize*.033*den*strength);
        }
    }
    // Short diagonal rain streaks in map space, with thin blue highlights.
    vec2 uv=(view.xy*vec2(tc.x,1.-tc.y)-view.zw)/lens.x;
    uv.x+=uv.y*.27;
    vec2 a=uv/vec2(3.4,34.)-vec2(0.,t*13.);
    float drop=texture2D(noiseMap,(floor(a)+.5)/256.).b;
    float rain=smoothstep(.916,.996,drop)*(1.-smoothstep(.025,.136,abs(fract(a.x)-.5)))
              *sat(1.-abs(fract(a.y)-.51)*3.25);
    field.rgb+=rain*vec3(.23,.33,.41)*(.85+lum);
    // Only the cloud itself may overhang an unlit map boundary.
    if(texture2D(depthField,tc).r>=.99999)field=vec4(0.);
    vol*=.915*smoothstep(0.,.41,strength);
    return vol+field*(1.-vol.a)*strength;
}
// Local prop coordinates. The origin is the sprite anchor. This silhouette
// and its vapour travel together through the same lens as the terrain.
float descentField(vec3 p){
    float r=length(p.xy);
    float body=max(r-(8.5-.066*max(0.,-p.z-18.)-.011*sq(max(0.,-p.z-19.))),abs(p.z+2.)-39.);
    vec2 q=abs(p.xy);
    body-=.36*(1.-smoothstep(.72,1.05,min(abs(p.z-19.),abs(p.z+17.5))));
    float blade=max(min(q.x,q.y)-.85,max(max(q.x,q.y)-min(15.7,5.2+.56*(p.z-15.)),abs(p.z-29.)-11.));
    return min(body,blade);
}
vec3 descentPaint(vec3 p,vec3 eye){
    vec2 d=vec2(.10,0.);
    vec3 n=normalize(vec3(descentField(p+d.xyy)-descentField(p-d.xyy),
                          descentField(p+d.yxy)-descentField(p-d.yxy),
                          descentField(p+d.yyx)-descentField(p-d.yyx)));
    vec3 sun=normalize(vec3(-.66,.46,.72));
    vec3 scarlet=vec3(.92,.084,.044),inkBlue=vec3(.11,.14,.18);
    float z=p.z,r=length(p.xy),a=atan(p.y,p.x);
    vec3 coat=vec3(.95,.934,.843);
    if(z< -18.||abs(z-12.)<1.7||z>26.)coat=scarlet;
    if(abs(z+18.)<1.15||abs(z-19.)<3.||z>34.||r>8.75)coat=inkBlue;
    if(r>12.3)coat=scarlet;
    float lightBand=abs(z-20.6);
    if(lightBand<.38||abs(z+16.7)<.34||abs(z-31.)<1.)coat=vec3(.44,.46,.48);
    float seam=abs(fract(a*1.90986+.5)-.5);
    if(r<8.9&&seam<.016)coat*=.70;
    if(min(abs(z-15.),abs(z+15.6))<.25&&seam<.057)coat=vec3(.25);
    if(z>23.6&&z<29.9&&r<8.6&&fract(a*5.093)<.58)coat*=.47;
    if(abs(z+13.)<.36||abs(z-8.)<.32||abs(z-23.5)<.28)coat*=.46;
    if(abs(z+14.4)<.63)coat=scarlet;
    if(abs(z-19.)<1.85 && sin(8.*a+.54*z)>.06)coat=vec3(.94,.63,.08);
    // Repeating red insignia around the ivory band.
    vec2 badge=vec2(mod(a+1.047198,2.094395)-1.047198,(z+2.)/8.5);
    float sector=mod(atan(badge.x,badge.y)+.62832,1.256637)-.62832;
    if(length(badge)*cos(abs(sector)-1.256637)<.221)coat=scarlet;
    coat*=.93+.122*(densityNoise(p*3.)-.5)+.14*(densityNoise(p*.43)-.5);
    float lit=sat(dot(n,sun)),edge=pow(1.-sat(dot(n,eye)),3.);
    float glint=pow(sat(dot(n,normalize(eye+sun))),32.);
    return coat*(vec3(.35,.38,.46)+lit*vec3(.83,.77,.64))
          +.48*glint+edge*vec3(.24,.29,.37)+vec3(1.,.33,.06)*smoothstep(32.,40.,z)*.63;
}
vec4 descent(vec3 ro,vec3 rd,float ground,float t,float jitter){
    vec2 nearFar=clipVolume(ro,rd,vec3(0.),vec3(24.,24.,58.),ground);
    vec4 paint=vec4(0.);
    if(nearFar.x>nearFar.y){
        float at=nearFar.x;
        for(int i=0;i<50;i++){
            if(at<nearFar.y)break;
            vec3 p=ro+rd*at;
            float dist=descentField(p);
            if(dist<.085){paint=vec4(descentPaint(p,normalize(rd)),1.);ground=at;break;}
            at-=max(.08,dist*.67)/length(rd);
        }
    }
    vec2 range=clipVolume(ro,rd,vec3(0.,0.,131.),vec3(56.,56.,112.),ground);
    if(range.x<=range.y)return paint;
    float stepSize=(range.x-range.y)/24.;
    float at=range.x-stepSize*jitter;
    vec4 trail=vec4(0.);
    for(int i=0;i<24;i++){
        vec3 p=ro+rd*at;
        at-=stepSize;
        float h=p.z-37.;
        if(h<=0.)continue;
        p.x+=.045*h;
        float r=length(p.xy),w=6.+.138*h;
        if(r>2.1*w+6.)continue;
        vec3 flow=vec3(p.xy,p.z-t*83.)*.092;
        float f=densityNoise(flow)+.46*densityNoise(flow*2.31)-.72;
        float glow=exp(-.5*sq(r/(7.+h*.07))-.046*h);
        float core=exp(-.62*sq(r/4.)-.065*h);
        float haze=sat(1.-r/w+.76*f)*smoothstep(6.,32.,h)*(1.-smoothstep(81.,185.,h));
        vec3 c=mix(vec3(.30,.31,.35),vec3(.98,.944,.85),sat(.59+f-p.x/w*.41));
        trail.rgb+=(1.-trail.a)*stepSize*(vec3(1.,.31,.052)*glow*.123+vec3(1.,.94,.6)*core*.29);
        integrate(trail,c,stepSize*(haze*.094+.073*glow));
    }
    return trail+(1.-trail.a)*paint;
}
void main(){
    if(mode==5){
        float f=max(0.,1.-dot(tc,tc));
        float alpha=ink.a*f*f*f;
        gl_FragColor=vec4(ink.rgb*alpha,alpha);
        return;
    }
    if(mode==3){ribbon();return;}
    vec2 uv=vec2(tc.x,1.-tc.y);
    vec2 pixel=(uv*view.xy-view.zw)/lens.x;
    vec3 side=vec3(basis.x,-basis.y,0.);
    vec3 up=vec3(basis.y*basis.z,basis.x*basis.z,-basis.w);
    vec3 front=vec3(basis.y*basis.w,basis.x*basis.w,basis.z);
    vec3 plane=side*pixel.x+up*pixel.y;
    vec3 ro=plane-origin.xyz;
    vec3 rd=front-plane*lens.y;
    float ground=viewDepth(tc);
    float jitter=.21+.58*texture2D(noiseMap,gl_FragCoord.xy/256.).b;
    if(mode==4){gl_FragColor=descent(ro,rd,ground,origin.w,jitter);return;}
    if(mode==1)gl_FragColor=eruption(ro,rd,ground,origin.w,jitter);
    else gl_FragColor=tempest(ro,rd,ground,origin.w,jitter);
}
