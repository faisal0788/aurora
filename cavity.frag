#version 120
// Opposing depth samples sum to zero on an uninterrupted sloped surface.
// Scale the kernel with magnification, and fade across large depth jumps.
uniform sampler2D layer,depthField,owners;
uniform vec2 radius,texel;
uniform vec3 reconstruction;
uniform float range,quality,snowAmount;
varying vec2 location;
uniform sampler2D lastColor,lastDepth;
uniform vec4 temporal,weather,exhaust[4];
uniform int jets,columns;
uniform vec2 towardSun,fieldSize;
uniform vec4 plumes[3];
uniform vec2 plumeDrift;
// March the short visible chord, stopping where opaque geometry cuts
// the volume. Coordinate z increases towards the viewer.
vec3 columnLight(vec3 background,float z,vec4 volume){
    vec2 d=(location-volume.xy)*fieldSize/volume.z;
    if(dot(d,d)>5.)return background;
    float depth=((.5-z)*range-volume.w)*radius.x*fieldSize.x/volume.z;
    if(depth>=1.)return background;
    float opacity=0.,light=0.;
    for(int j=0;j<6;j++){
        float h=.84-float(j)/3.;
        if(h<depth)break;
        vec3 p=vec3(d,h);
        float rise=dot(d,plumeDrift)/max(1.,dot(plumeDrift,plumeDrift));
        p.xy-=plumeDrift*rise*.49;
        p.x+=.14*sin(4.*p.y+1.6*h-weather.w*2.43);
        float r=dot(p,p)+.11*sin(6.*p.x-4.*p.y+5.*h+weather.w*3.);
        float density=max(0.,1.-r)*.153;
        light+=density*(1.-opacity)*(.26+.53*h-.16*p.x+.18*r);
        opacity+=density*(1.-opacity);
    }
    return background*(1.-opacity)+vec3(.174,.158,.141)*opacity+vec3(.23,.218,.2)*light*(1.-weather.y);
}
// Alternate the reconstruction kernel, not the projection used for commands.
// Current and previous subpixel samples straddle the output centre. Suppress
// history at reveals, occlusion boundaries, moving subjects and camera cuts.
vec3 resolve(vec4 centre,float z){
    if(temporal.x<.5||all(lessThan(location,temporal.zw)))return centre.rgb;
    float oldZ=texture2D(lastDepth,location).r;
    if(abs(z-oldZ)*range>.21)return centre.rgb;
    vec4 last=texture2D(lastColor,location);
    vec3 delta=abs(centre.rgb-last.rgb);
    float motion=max(delta.r,max(delta.g,delta.b));
    if(motion>.11||abs(centre.a-last.a)>.012)return centre.rgb;
    vec2 sweep=texel*vec2(.217,.132)*(2.*temporal.y-1.);
    vec3 a=texture2D(layer,location+sweep).rgb;
    vec3 b=texture2D(layer,location-sweep).rgb;
    vec3 prev=texture2D(lastColor,location-sweep).rgb;
    vec3 lo=min(centre.rgb,min(a,b)),hi=max(centre.rgb,max(a,b));
    vec3 paired=.5*(a+clamp(prev,lo,hi));
    float contrast=dot(hi-lo,vec3(.3,.55,.15));
    return mix(centre.rgb,paired,(1.-smoothstep(.024,.11,motion))*smoothstep(.024,.135,contrast)*.79);
}
// Never project a foreground silhouette onto a different mesh. Sample IDs
// with the same nearest filter as depth, independent of antialiased colour.
vec2 owner;
bool belongs(vec2 p){
    return weather.x<.5||all(equal(texture2D(owners,p).rg,owner));
}
// The normal 2x bilinear read already averages four subpixels. Suppress
// an isolated specular spark without blending across neighbouring pixels.
vec3 modelAA(vec3 centre,bool ground){
    if(reconstruction.z<=0.||ground)return centre;
    vec2 s=reconstruction.xy;
    if(s.x==0.)return centre;
    vec2 t=vec2(s.x,-s.y);
    vec4 a=texture2D(layer,location+s),b=texture2D(layer,location-s);
    vec4 c=texture2D(layer,location+t),d=texture2D(layer,location-t);
    if(min(min(a.a,b.a),min(c.a,d.a))<.999)return centre;
    vec4 l=vec4(.25,.65,.10,0.);
    vec4 y=vec4(dot(l,a),dot(l,b),dot(l,c),dot(l,d));
    float peak=max(max(y.x,y.y),max(y.z,y.w));
    float spark=smoothstep(.17,.56,peak-(dot(y,vec4(1.))-peak)/3.);
    vec4 w=1./(1.+2.24*y);
    vec3 rgb=(w.x*a.rgb+w.y*b.rgb+w.z*c.rgb+w.w*d.rgb)/dot(w,vec4(1.));
    return mix(centre,rgb,reconstruction.z*spark);
}
float horizon(vec2 p,float z,float r){
    float dh=(z-texture2D(depthField,p).r)*range;
    return dh*inversesqrt(dh*dh+r*r)*(1.-smoothstep(3.8*r,10.*r,abs(dh)));
}
void main(){
    vec4 c=texture2D(layer,location);
    if(c.a<.02||quality<.5){gl_FragColor=c;return;}
    float z=texture2D(depthField,location).r;
    owner=weather.x>.5?texture2D(owners,location).rg:vec2(0.);
    bool ground=weather.x>.5&&all(equal(owner,vec2(0.)));
    if(weather.x>.5){
        c.rgb=resolve(c,z);
        if(c.a>.999)c.rgb=modelAA(c.rgb,ground);
        for(int i=0;i<jets;i++){
            vec4 jet=exhaust[i];
            vec2 d=(location-jet.xy)*fieldSize/jet.z;
            float k=1.-dot(d,d);
            if(k<=0.||z<jet.w)continue;
            vec2 warp=vec2(sin(17.*d.y-28.*weather.w),cos(21.*d.x+17.*weather.w));
            vec2 tap=location+texel*warp*k*k*1.75;
            vec4 displaced=texture2D(layer,tap);
            if(belongs(tap)&&displaced.a>=c.a&&texture2D(depthField,tap).r>=jet.w)c.rgb=mix(c.rgb,displaced.rgb,k*.74);
        }
    }
    // At close zoom, keep both kernels local to the visible surface.
    // Otherwise a missing tap can repeat the edge of a nearby object.
    float scale=weather.x>.5?1./max(1.,radius.x*fieldSize.x):1.;
    float sum=0.,edge=0.;
    // Land already receives contact and cast shadows in world space.
    if(!ground&&z<.998){
        for(int j=0;j<8;j++){
            float a=float(j)*2.39996;
            float r=.76+float(j)*float(j)*.127;
            vec2 off=vec2(cos(a),sin(a))*radius*(r*scale);
            // Reject both sides together to keep steep slopes balanced.
            if(!belongs(location+off)||!belongs(location-off))continue;
            float occlusion=horizon(location+off,z,r*scale)+horizon(location-off,z,r*scale);
            // Weight near samples most, so shade gathers in creases and at
            // contact points and does not form a band around a silhouette.
            sum+=max(0.,occlusion-.16)*(1.8/(1.+.55*r*r));
            edge+=max(0.,-occlusion-.42)*(1.-smoothstep(1.,4.,r));
        }
        // Depth is sampled at a single point. Reduce the contribution of
        // subpixel creases to avoid popping between light and dark.
        float ao=(1.-exp(-.277*sum))*(1.-.54*reconstruction.z);
        // Cool indirect light remains in creases. Preserve colour in
        // very deep cavities where high-contrast contours can look inked.
        c.rgb*=1.-min(.76,ao)*vec3(.82,.797,.711);
        c.rgb+=min(.036,.026*edge)*(1.-ao)*(1.-.43*reconstruction.z);
    }
    // Keep the illustrated contour in portraits and the flat view only.
    if(weather.x<.5&&z<.998){
        vec2 dx=vec2(texel.x,0.),dy=vec2(0.,texel.y);
        float back=max(max(texture2D(depthField,location+dx).r,texture2D(depthField,location-dx).r),
                       max(texture2D(depthField,location+dy).r,texture2D(depthField,location-dy).r));
        float contour=smoothstep(3.6,10.,(back-z)*range);
        c.rgb=mix(c.rgb,vec3(.031,.052,.084),.31*contour);
    }
    if(weather.x>.5&&z<.998){
        // Short self-shadowing samples follow the world-space sun direction.
        float flux=1.;
        if(!ground){
            float transmission=1.;
            flux=0.;
            for(int i=1;i<=5;i++){
                float stepLength=float(i)*1.6*scale;
                vec2 tap=clamp(location+towardSun*(radius.x*fieldSize.x*stepLength),texel,1.-texel);
                if(belongs(tap)){
                    float above=(z-texture2D(depthField,tap).r)*range;
                    transmission*=1.-.59*smoothstep(.39,.91,above/stepLength);
                }
                flux+=transmission*.2;
            }
        }
        float haze=.012+.033*weather.z+.022*smoothstep(-175.,465.,(z-.5)*range);
        vec3 air=mix(vec3(.77,.816,.873),vec3(.142,.222,.341),weather.y);
        c.rgb=mix(c.rgb,air,haze*(.52+.48*flux));
        c.rgb+=vec3(.026,.02,.009)*(flux-.68)*(1.-weather.y);
        c.rgb+=.071*c.rgb*(1.-c.rgb)*(2.*c.rgb-1.);
    }
    for(int j=0;j<columns;j++)c.rgb=columnLight(c.rgb,z,plumes[j]);
    // Grade the resolved world only. The sidebar, health bars, pick IDs
    // and offscreen history never pass through this display transform.
    if(weather.x>.5&&z<.998){
        float l=dot(c.rgb,vec3(.253,.659,.088));
        float dark=smoothstep(.026,.21,l)*(1.-smoothstep(.21,.56,l));
        float light=smoothstep(.34,.85,l);
        float dusk=1.-abs(2.*weather.y-1.);
        float day=1.-weather.y;
        float rain=weather.z;
        vec3 tint=mix(vec3(-.010,.009,.026),vec3(.002,.018,.037),weather.y)*dark;
        tint+=vec3(.048,.013,-.025)*light*day*(1.-rain)*(1.-.84*snowAmount);
        tint+=vec3(.036,.002,-.019)*dusk*light;
        // A smooth S curve retains shadow detail and avoids hard white
        // clipping on snow. Keep the foreground more colourful than land.
        float sat=ground?.90-.065*rain:1.085-.034*rain;
        float y=l+.27*l*(1.-l)*(2.*l-1.)+.021*dark;
        y-=.044*snowAmount*light;
        vec3 result=y+sat*(c.rgb-l)+tint;
        vec3 peak=max(result-.87,vec3(0.));
        c.rgb=max(vec3(0.),result-peak*peak/(.17+peak));
    }
    gl_FragColor=c;
}
