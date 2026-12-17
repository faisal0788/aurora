#version 120
uniform vec3 paint,team,action;
varying float buildCut;
uniform vec2 hitCode;
uniform bool treeBatch;
varying vec3 treePick,treeRoot;
uniform vec3 lens;
uniform vec2 detailWeights;
uniform vec2 materialFilter; // source texels per display pixel, distant view weight
uniform vec4 pivot3,basis;
uniform float invDistance,waterZ;
uniform vec2 window3;
uniform vec3 worldAnchor;
uniform sampler2D sunlight,veil;
uniform vec3 veilRect;
uniform vec4 climate;
uniform float flash,shadowed,inspection,variation;
uniform vec2 aloft;
uniform vec4 airPlane;
varying vec3 airCoord;
varying vec2 shadowUV;
float visibility(float h){
    if(inspection>.5||shadowed<.5)return 1.;
    float sum=0.;
    vec2 p=vec2(1./3072.,1./2048.);
    bool sky=airPlane.w>0.&&all(lessThan(abs(airCoord.xy-.5),vec2(.499)));
    // Contact edges stay sharp. High casters spread their penumbra
    // over a larger footprint on the receiving surface.
    float gap=max(0.,texture2D(sunlight,shadowUV).r*320.-h);
    float penumbra=1.0+2.1*smoothstep(1.,44.,gap);
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        vec2 tap=p*vec2(float(x),float(y));
        float block=0.;
        if((aloft.x<=0.||airPlane.w==0.)&&all(lessThan(abs(shadowUV-.5),vec2(.498)))){
            float z=texture2D(sunlight,shadowUV+tap*penumbra).r*320.;
            block=smoothstep(1.55,3.4,z-h);
        }
        if(sky){
            float z=texture2D(sunlight,airCoord.xy+tap*.84).a*1024.;
            block=max(block,smoothstep(1.55,3.4,z-airCoord.z));
        }
        sum+=block;
    }
    return 1.-sum/9.;
}
uniform vec2 resolution,view,mapScroll;
uniform sampler2D field;
float nativeLight(vec2 at){
    vec3 rgb=texture2D(field,at/view).rgb;
    return smoothstep(.014,.071,max(max(rgb.r,rgb.g),rgb.b));
}
// Shared by the field, portrait and shadow passes. Many mesh slots
// use the same animation kind, but only some use the new finishes.
uniform vec2 modelKey;
#define kind modelKey.x
#define modelSlot modelKey.y
uniform float integrity,clockTime,shadow;
uniform sampler2D relief;
uniform int sourceCount;
uniform vec4 sources[12];
uniform vec4 drive;
uniform vec2 operation;
uniform sampler2D earth,facades;
varying vec3 N,L;
varying float mat,edge,height;
float hash(vec3 p){
    p=fract(p*.1031);p+=dot(p,p.yxz+33.33);return fract((p.x+p.y)*p.z);
}
float noise3(vec3 p){
    vec3 s=floor(p),a=fract(p);a=a*a*(3.-2.*a);
    float f=mix(mix(hash(s),hash(s+vec3(1,0,0)),a.x),
                mix(hash(s+vec3(0,1,0)),hash(s+vec3(1,1,0)),a.x),a.y);
    s.z+=1.;
    float g=mix(mix(hash(s),hash(s+vec3(1,0,0)),a.x),
                mix(hash(s+vec3(0,1,0)),hash(s+vec3(1,1,0)),a.x),a.y);
    return mix(f,g,a.z);
}
float luma(vec3 c){return dot(c,vec3(.27,.63,.10));}
// Broad cloud cover in the same coordinates on buildings, trees and ground.
float cloudCover(vec2 p,float t){
    vec2 q=p*vec2(.009,.013)+t*vec2(.067,-.038);
    float a=sin(q.x+.42*sin(q.y))+cos(q.y-.32*cos(q.x));
    return smoothstep(-.38,1.39,a+.32*sin(2.7*q.x-2.3*q.y));
}
void main(){
    vec2 idCode=treeBatch?treePick.xy:hitCode;
    float seedValue=treeBatch?treePick.z:variation;
    vec3 anchor=treeBatch?treeRoot:worldAnchor;
#define worldAnchor anchor
#define variation seedValue
    if(buildCut<0.||(kind>=30.&&kind<46.&&height<-.08))discard;
    float burnt=0.;
    if(kind>=50.&&kind<80.&&integrity<.50&&L.z>10.){
        vec2 seam=(L.xy-vec2(15.,-5.))*vec2(.82,1.);
        float chips=hash(floor(L*vec3(1.3,.59,.68)));
        float d=length(seam)+chips*3.4+2.*sin(floor(L.y)*2.54);
        float rim=12.*smoothstep(.0,.36,.50-integrity);
        if(L.z>18.&&d<rim&&fract((L.y+1.)*.16)>.07)discard;
        burnt=smoothstep(.0,.1,.50-integrity)*smoothstep(10.,19.,L.z)*(1.-smoothstep(rim,rim+9.,d));
    }
    if(kind>=80. && kind<82. && mat>25.5 && mat<27.5){
        float holes=hash(floor(L*1.3));
        if(drive.y>.0&&holes<.57*drive.y&&hash(floor(L*.57))<drive.y)discard;
        if(holes<.25 && hash(floor(L*.65))<.82)discard;
    }
    if(shadow>2.5){if(worldAnchor.z+height<waterZ-.35)discard;}
    else if(shadow>1.5){gl_FragData[0]=vec4(0.,0.,0.,airCoord.z/1024.);return;}
    else if(shadow>.5){gl_FragData[0]=vec4(clamp(height/320.,.006,1.),0.,0.,0.);return;}
    vec2 uv=gl_FragCoord.xy/resolution;uv.y=1.-uv.y;
    vec2 pix=uv*view;
    if(inspection<.5&&pivot3.w==0.){
    if(pix.x>view.x-168.||pix.y>view.y-32.)discard;
    uv=(pix/lens.z+lens.xy)/view;
    vec4 src=texture2D(field,uv);
    if(dot(src.rgb,src.rgb)<.00031 || (src.g>.91 && max(src.r,src.b)<.065)||(src.a<.02&&min(src.r,min(src.g,src.b))>.98))discard;
    }

    vec3 n=normalize(N);
    vec3 v=vec3(0,.866,.50);
    if(pivot3.w>0.&&inspection<.5)
        v=normalize(vec3(basis.y*basis.w,basis.x*basis.w,basis.z)-(worldAnchor-pivot3.xyz)*invDistance);
    if(dot(n,v)<0.)n=-n;
    float m=floor(mat+.5);
    vec3 q=L;
    bool site=kind>=50.&&kind<80.;
    bool foundry=site&&((modelSlot>=323.&&modelSlot<=362.)||(modelSlot>=374.&&modelSlot<=376.));
    bool human=kind>=30.&&kind<43.;
    bool squad=human&&((modelSlot>=200.&&modelSlot<=202.)||modelSlot==205.||
                       modelSlot==246.||modelSlot==247.);
    bool psiGlass=m==152.&&(modelSlot==115.||modelSlot==162.||modelSlot==163.||
                            modelSlot==218.||modelSlot==220.);
    bool industrial=m>=36.;
    bool glass=m==12.||m==25.||m==45.;
    bool marked=m==10.;
    bool body=kind<30.;
    bool clad=m<=3.||m==7.||m==20.||marked;
    bool alloy=m==4.||m==8.||m==17.||m==44.||m==49.;
    vec3 c=paint;
    // Filter surface detail by its projected footprint, including when
    // turning a small model edge-on. Coarse colour blocks stay intact.
    float pixelSpan=max(length(dFdx(L)),length(dFdy(L)))*materialFilter.x;
    float tactical=detailWeights.x;
    float regular=1.-detailWeights.y;
    float detailMask=(1.-smoothstep(.18,.75,pixelSpan))*(1.-.28*regular-.72*tactical);
    float grain=mix(.5,squad ? .28+.44*noise3(q*3.7) : hash(floor(q*3.)),detailMask);
    float patch=noise3(q*vec3(.21,.19,.143)+vec3(2.,14.,3.)+vec3(6.,4.,1.)*variation);
    float mottling=noise3(q*vec3(.56,.52,.35));
    float f=3.*(patch-.5)+1.5*(mottling-.5);
    float polish=.053;
    if(m<4.||m==20.){
        c*=.894+.236*smoothstep(.25,.84,patch);
        if(m==2.)c*=1.14;
        if(m==3.)c*=.63;
    }else if(m==4.||m==8.||m==17.){c=vec3(.445,.46,.46);polish=.32;}
    else if(m==5.||m==23.)c=vec3(.112,.106,.101);
    else if(m==6.)c=vec3(.21,.206,.19);
    else if(m==7.)c=paint*.69+vec3(.035,.031,.035);
    else if(m==9.||m==35.)c=vec3(.074,.09,.094);
    else if(m==10.){
        c=team;
        if(human)c=mix(team,vec3(.17,.20,.19),.36);
        if(body)c=mix(team,vec3(.06,.11,.16),.12);
    }
    else if(m==11.)c=vec3(.867,.844,.776);
    else if(m==12.||m==25.){
        c=vec3(.071,.154,.196)+vec3(.16,.23,.29)*smoothstep(.15,.84,fract(q.z*.125));
        polish=.48;
    }else if(m==13.)c=vec3(.78,.733,.56);
    else if(m==14.)c=vec3(.74,.119,.062);
    else if(m==15.||m==18.)c=vec3(.74,.48,.164);
    else if(m==16.||m==21.)c=vec3(.34,.32,.24);
    else if(m==19.)c=vec3(.14,.53,.69);
    else if(m==22.)c=vec3(.72,.49,.334);
    else if(m==24.)c=mix(vec3(.285,.302,.272),team,.14);
    else if(m==26.||m==27.)c=(m==26.?vec3(.161,.207,.086):vec3(.248,.277,.129))*(grain*.45+.80);
    else if(m==28.)c=vec3(.245,.174,.128);
    else if(m==29.)c=vec3(.56,.49,.42);
    else if(m==30.)c=vec3(.67,.636,.55);
    else if(m==31.)c=vec3(.364,.322,.286);
    else if(m==32.)c=vec3(.267,.293,.307);
    else if(m==36.)c=vec3(.709,.729,.747);
    else if(m==37.)c=vec3(.40,.383,.331);
    else if(m==38.)c=vec3(.36,.26,.182);
    else if(m==39.)c=vec3(.969,.583,.11);
    else if(m==40.)c=vec3(.909,.651,.252);
    else if(m==41.)c=vec3(.51,.515,.50);
    else if(m==42.)c=vec3(.203,.213,.237);
    else if(m==43.)c=vec3(.162,.214,.268);
    else if(m==44.)c=vec3(.491,.511,.535);
    else if(m==45.)c=vec3(.086,.15,.194);
    else if(m==46.)c=vec3(.38,.41,.384);
    else if(m==47.)c=vec3(.465,.505,.54);
    else if(m==48.)c=vec3(.11,.112,.127);
    else if(m==49.)c=vec3(.53,.514,.451);
    else if(m==50.)c=vec3(.228,.227,.21);
    else if(m>=201.&&m<=206.){
        float tone=mod(m-201.,3.);
        c=m<=203.?mix(vec3(.62,.28,.012),vec3(1.,.87,.19),tone*.5)
                 :mix(vec3(.18,.80,1.),vec3(1.,.29,.87),tone*.5);
        polish=.54;
    }
    // Architectural palette. Insert immediately before the material fallback.
    else if(m>=131. && m<=149.) {
        float along=abs(n.x)>abs(n.y)?q.y:q.x;
        float faceNoise=.93+.074*patch+.069*grain;
        if(m==131.)c=paint;
        if(m==132.||m==137.||m==143.||m==144.) {
            c=m==132.?paint:m==137.?vec3(.84,.795,.661):m==143.?vec3(.52,.493,.454):vec3(.546,.286,.169);
            vec2 uv=abs(n.z)>.61?q.xy:vec2(along,q.z);
            uv*=m==132.||m==144.?vec2(.76,1.86):vec2(.31,.6);
            uv.x+=mod(floor(uv.y),2.)*.5;
            vec2 groove=abs(fract(uv)-.5);
            float joint=smoothstep(.429,.488,max(groove.x,groove.y));
            float lod=1.-smoothstep(.21,1.16,materialFilter.x*max(fwidth(uv.x),fwidth(uv.y)));
            c*=.96+.084*hash(vec3(floor(uv),1.));
            c=mix(c,vec3(.71,.679,.61),.46*joint*lod);
        }
        if(m==133.)c=vec3(.882,.826,.679);
        if(m==134.||m==142.) {
            c=m==134.?vec3(.535,.211,.128):vec3(.21,.235,.253);
            float row=abs(n.x)>abs(n.y)?q.x:q.y;
            float f=1.-smoothstep(.26,1.15,materialFilter.x*fwidth(row));
            c*=1.-.18*f*smoothstep(.37,.48,abs(fract(row)-.5));
        }
        if(m==135.)c=mix(vec3(.175,.322,.278),vec3(.355,.516,.423),patch);
        if(m==136.)c=vec3(.821,.794,.737);
        if(m==138.)c=vec3(.30,.194,.124);
        if(m==139.||m==140.){
            c=m==139.?vec3(.102,.165,.20)+vec3(.113,.148,.175)*smoothstep(.0,.9,fract(q.z/7.)):vec3(.727,.588,.377);
            polish=.39;
            glass=true;
        }
        if(m==141.)c=vec3(.216,.207,.199);
        if(m==145.){c=vec3(.154,.416,.498)+.093*sin(2.3*length(q.xy)-clockTime*4.);polish=.45;}
        if(m==146.)c=vec3(.713,.584,.379);
        if(m==147.)c=vec3(.206,.274,.124);
        if(m==148.)c=vec3(.126,.227,.415);
        if(m==149.)c=vec3(.091,.103,.109);
        c*=faceNoise;
    }
    else c=vec3(.49,.48,.443);
    // Clothing, skin and pelts for the detailed infantry rigs.
    if(m>=64.&&m<96.){
        if(m==64.)c=vec3(82.,88.,62.)/255.; // OLIVE
        else if(m==65.)c=vec3(136.,123.,91.)/255.; // KHAKI
        else if(m==66.)c=vec3(71.,86.,90.)/255.; // FIELD
        else if(m==67.)c=vec3(208.,200.,178.)/255.; // CHALK
        else if(m==68.)c=vec3(52.,48.,71.)/255.; // INDIGO
        else if(m==69.)c=vec3(107.,57.,87.)/255.; // PLUM
        else if(m==70.)c=vec3(147.,50.,68.)/255.; // BERRY
        else if(m==71.)c=vec3(47.,119.,120.)/255.; // TEAL
        else if(m==72.)c=vec3(192.,155.,53.)/255.; // MUSTARD
        else if(m==73.)c=vec3(182.,207.,208.)/255.; // ICE
        else if(m==74.)c=vec3(121.,84.,160.)/255.; // VIOLET
        else if(m==75.)c=vec3(32.,33.,42.)/255.; // COAL
        else if(m==76.)c=vec3(178.,146.,98.)/255.; // FLAX
        else if(m==77.)c=vec3(96.,61.,42.)/255.; // BROWN
        else if(m==78.)c=vec3(56.,39.,29.)/255.; // COFFEE
        else if(m==79.)c=vec3(116.,117.,116.)/255.; // GREY
        else if(m==80.)c=vec3(212.,152.,119.)/255.; // FAIR
        else if(m==81.)c=vec3(179.,116.,80.)/255.; // TAN
        else if(m==82.)c=vec3(136.,80.,53.)/255.; // UMBER
        else if(m==83.)c=vec3(136.,113.,139.)/255.; // BRUTE
        else if(m==84.)c=vec3(70.,86.,52.)/255.; // MOSS
        else if(m==85.)c=vec3(156.,167.,168.)/255.; // FOG
        else if(m==86.)c=vec3(44.,57.,74.)/255.; // NAVY
        else if(m==87.)c=vec3(101.,38.,44.)/255.; // WINE
        else if(m==88.)c=vec3(151.,83.,54.)/255.; // COPPER
        else if(m==89.)c=vec3(83.,119.,150.)/255.; // BLUE
        else if(m==90.)c=vec3(144.,80.,62.)/255.; // RUST
        else if(m==91.)c=vec3(160.,120.,76.)/255.; // DUN
        else if(m==92.)c=vec3(53.,68.,54.)/255.; // FOREST
        else if(m==93.)c=vec3(122.,160.,145.)/255.; // SEAFOAM
        else if(m==94.)c=vec3(134.,195.,72.)/255.; // VIRID
        else if(m==95.)c=vec3(183.,109.,121.)/255.; // PINK
        c*=.975+.058*grain+.062*(patch-.5);
        if(m>=80.&&m<83.)c*=.935+.106*variation;
        if(human && (m<80. || m>83.)){
            float fabric=noise3(q*vec3(1.57,1.78,2.13)+variation*9.);
            c*=.88+.15*fabric+.09*mottling;
        }
    }
    // Fur runs back along the coat and down the legs. Filter fine
    // strands with distance so a camera pan cannot make them sparkle.
    bool pelt=kind==43.||modelSlot==222.||modelSlot==243.||modelSlot==254.;
    bool scales=modelSlot==223.||modelSlot==259.||modelSlot==260.;
    if((pelt||scales)&&m>=64.&&m<96.){
        float nearDetail=1.-smoothstep(.058,.36,pixelSpan);
        if(pelt){
            float leg=1.-smoothstep(2.7,6.,L.z);
            vec3 tuft=vec3(L.x+.35*L.z,L.y,L.z-.16*L.x);
            vec3 flow=mix(vec3(.93,5.5,6.8),vec3(5.7,6.3,1.17),leg);
            float strands=noise3(tuft*flow+1.65*mottling);
            c*=.935+.145*mottling+nearDetail*.349*(strands-.5);
            if(kind==43.&&m==91.)c*=vec3(1.15,1.02,.91);
            if(kind==43.&&m==67.)c*=vec3(1.04,1.087,1.147);
            if(modelSlot==243.&&m==73.)c*=vec3(1.16,1.075,1.024);
        }else{
            vec3 tiles=L*vec3(1.67,2.32,2.41)+.357*patch;
            tiles.x+=.5*mod(floor(tiles.z),2.);
            vec3 ridge=abs(fract(tiles)-.5);
            c*=1.+.22*(mottling-.44)-.117*nearDetail*smoothstep(.41,.5,max(ridge.x,ridge.z));
        }
    }
    if(squad){
        // Dye swatches and fatigue print stay fixed to the bind surface.
        // Use the same deterministic variation for face, neck and arms.
        if(m>=80.&&m<83.){
            float tone=fract(variation*7.31);
            // Warm cheeks and cool stubble below the cheekbones.
            float jaw=1.-smoothstep(19.85,20.78,L.z);
            c*=mix(vec3(1.04,.99,.97),vec3(.76,.81,.86),jaw*smoothstep(.14,.78,tone));
            c*=mix(vec3(1.09,1.07,1.03),vec3(.61,.49,.43),smoothstep(.32,.94,tone));
        }
        if((modelSlot==200.||modelSlot==205.)&&m==65.){
            float printValue=noise3(q*vec3(1.21,1.49,2.04)+variation*13.);
            float dye=printValue*.72+.28*mottling;
            vec3 cloth=mix(vec3(.22,.25,.19),vec3(.56,.53,.35),smoothstep(.379,.421,dye));
            cloth=mix(cloth,vec3(.79,.72,.51),smoothstep(.564,.61,dye));
            if(modelSlot==205.)cloth=cloth.bgr*vec3(.71,.74,.84);
            c=cloth*(.92+.13*grain);
        }
        if(m>=64.&&m<=69.){
            float crease=sin(L.z*4.8+L.y*1.64+L.x*.76+3.6*mottling);
            float detail=1.-smoothstep(.21,.79,materialFilter.x*fwidth(L.z));
            c*=1.+detail*(.086*crease-.112*smoothstep(.72,.99,crease));
        }
    }
    // Architectural finishes belong to the mesh. No world-space sliding.
    if(site&&m>=116.&&m<=130.){
        vec2 plane=abs(n.z)>.67?q.xy:vec2(q.x+q.y,q.z);
        float film=noise3(q*vec3(1.11,1.08,.09)+vec3(3.4,2.1,variation));
        float low=1.-smoothstep(2.4,11.7,q.z);
        if(m==116.||m==129.){
            c=m==116.?vec3(.623,.667,.712):vec3(.556,.512,.59);
            float seam=abs(fract(plane.x/3.72+.5)-.5);
            float pit=smoothstep(.62,.86,.37*film+.63*patch);
            c=mix(c,vec3(.294,.19,.129),pit*.52);
            c*=.96+.15*grain-.106*(1.-smoothstep(.0,.051,seam));
            polish=.219;alloy=true;
        }else if(m==117.){
            vec2 cell=plane/vec2(2.48,1.12);
            cell.x+=.5*mod(floor(cell.y),2.);
            vec2 joint=abs(fract(cell)-.5);
            float mortar=smoothstep(.426,.49,max(joint.x,joint.y));
            float brickHue=hash(vec3(floor(cell),variation));
            c=mix(vec3(.48,.278,.194),vec3(.645,.402,.307),brickHue);
            c=mix(c,vec3(.45,.421,.368),mortar*.82);
        }else if(m==118.||m==123.){
            c=m==118.?vec3(.577,.345,.238):vec3(.686,.512,.302);
            c=mix(c,vec3(.216,.32,.274),.45*smoothstep(.591,.849,.57*patch+.43*film));
            alloy=true;polish=.292;
        }else if(m==119.)c=vec3(.757,.685,.57);
        else if(m==120.)c=vec3(.19,.244,.303);
        else if(m==121.)c=vec3(.287,.218,.324);
        else if(m==122.||m==124.||m==126.||m==128.){
            c=m==122.?vec3(.116,.399,.293):m==124.?vec3(.592,.249,.658):
              m==126.?vec3(.103,.224,.313):vec3(.263,.617,.411);
            c*=.86+.24*patch+.069*sin(q.z*2.27);
            polish=.531;glass=true;
        }else if(m==125.)c=vec3(.173,.168,.18);
        else if(m==127.)c=vec3(.452,.429,.325);
        else c=vec3(.384,.327,.259);
        if(!glass){
            c*=1.-.21*low-.127*smoothstep(.58,.831,film);
            c=mix(c,vec3(.503,.465,.401),.23*smoothstep(.691,.87,grain*.6+patch*.4)*edge);
        }
    }

    // Keep the pigment before weathering. Broad colour shapes carry the
    // team and role at map scale, fine texture comes from the metal pass.
    if(m>=150.&&m<=152.){
        c=m==150.?vec3(.09,.4,.96):m==151.?vec3(.31,.81,.16):vec3(.024,.69,.425);
        if(psiGlass)c=vec3(.54,.148,.97);
        polish=.53;
        glass=true;
    }
    if(m==153.){c=vec3(.325,.102,.471);polish=.34;}
    if(m==154.){c=vec3(.986,.62,.083);polish=.47;alloy=true;}
    if(foundry){
        // Warm masonry and neutral steel carry the large surfaces.
        if(m==117.)c=c*vec3(1.043,1.182,1.216)+.049;
        if(m==118.)c=vec3(.578,.359,.226)*(.68+.54*patch);
        if(m==123.||m==154.)c=vec3(.773,.556,.28)*(.756+.37*mottling);
        if(m==121.||m==153.)c=vec3(.222,.211,.246)*(.696+.59*patch);
        if(m==129.)c=vec3(.49,.467,.417)*(.78+.44*patch);
        if(m==120.)c=vec3(.217,.223,.241)*(.73+.59*patch);
        if(m==116.)c*=vec3(1.08,1.035,.969);
        if(m==42.||m==44.)c*=vec3(1.05,1.,.937);
        if(m==15.)c=vec3(.895,.611,.285);
        if(m==122.||m==151.)c=vec3(.409,.523,.42);
        if(m==124.)c=vec3(.253,.227,.341);
        if(m==128.)c=vec3(.394,.621,.573);
        if(m==126.)c=vec3(.13,.168,.203);
        if(m==150.)c=vec3(.513,.61,.895);
    }
    vec3 enamel=c;
    if(marked)enamel=team;
    else if(site){
        if(m==116.||m==36.)enamel=vec3(.79,.837,.938);
        if(m==117.)enamel=mix(c,vec3(.786,.319,.175),.68);
        if(m==118.)enamel=vec3(.895,.466,.178);
        if(m==121.)enamel=vec3(.271,.096,.391);
        if(m==122.)enamel=vec3(.062,.807,.535);
        if(m==124.)enamel=vec3(.77,.193,.943);
        if(m==128.)enamel=vec3(.296,.973,.486);
        if(m==129.)enamel=vec3(.577,.323,.794);
        if(m==130.)enamel=vec3(.603,.289,.133);
        if(m==120.)enamel=vec3(.164,.227,.346);
        if(m==42.)enamel=vec3(.231,.28,.355);
        if(m==44.||m==49.)enamel=vec3(.59,.664,.767);
        if(m==37.)enamel=vec3(.46,.49,.423);
        if(m==50.)enamel=vec3(.237,.27,.299);
        if(m==41.)enamel=vec3(.68,.724,.747);
        if(m==39.||m==40.)enamel=vec3(1.,m==39.?.71:.847,.046);
        if(m==126.)enamel=vec3(.064,.51,.795);
        if(m==123.)enamel=vec3(.965,.608,.121);
        if(m==15.)enamel=vec3(1.,.49,.035);
    }else if(body&&clad){
        enamel=paint*vec3(1.22,1.23,1.26);
        if(m==2.)enamel*=1.18;
        if(m==3.||m==7.)enamel*=.68;
    }
    vec3 sun=normalize(vec3(.702,-.892,1.)),sky=normalize(vec3(.42,.86,.38));
    vec3 ambient=vec3(.57,.62,.69)+.20*n.z;
    vec3 light=ambient+vec3(.69,.649,.51)*max(0.,dot(n,sun))+.197*max(0.,dot(n,sky));
    float spec=pow(max(0.,dot(n,normalize(v+sun))),21.)+.57*pow(max(0.,dot(n,normalize(v+sky))),28.);
    float wear=clamp((foundry?.12:edge)*smoothstep(.37,.89,grain*.51+mottling*.49)*.66,0.,1.);
    if(m>=64.&&m<96.)wear*=.16;
    c=mix(c,vec3(.57,.548,.49),wear);
    c*=.943+.109*grain;
    if(site && !industrial){
        vec2 flatpos=q.xy;
        if(abs(n.z)<.55)flatpos=vec2(q.x+q.y,q.z);
        vec2 st=fract((flatpos+vec2(17.,8.))/vec2(47.,35.))*.47+.015;
        vec2 wall=fract((vec2(q.x+q.y,-q.z)+vec2(28.,32.))/vec2(54.,32.))*.467+.016;
        vec3 sheets=texture2D(facades,st).rgb;
        vec3 cement=texture2D(facades,st+vec2(.50,0.)).rgb;
        vec3 offices=texture2D(facades,wall+vec2(0.,.5)).rgb;
        vec3 plant=texture2D(facades,st+vec2(.50,.5)).rgb;
        if(m==31.)c=mix(c,sheets,.87);
        if(m==33.)c=mix(c,cement,.87);
        if(m==1.||m==2.||m==30.||m==29.){
            vec3 cladding=abs(n.z)>.56?plant:offices;
            c=mix(c,cladding*(.62+c*.79),.82);
        }
        if(m==35.)c=mix(c,sheets*.67,.55);
        if(m==14.)c*=.67+.25*cement;
        vec2 t=abs(fract(flatpos/vec2(33.,26.))-.5);
        float stone=texture2D(earth,vec2(.01,.506)+t*.973).r;
        float dirt=texture2D(earth,vec2(.51,.013)+abs(fract(flatpos*.023)-.5)*.93).r;
        vec2 panels=fract(flatpos/vec2(8.7,5.7));
        float joint=1.-smoothstep(.023,.09,min(panels.x,panels.y));
        if(m!=12. && m!=25. && m!=13. && m!=19.){
            c=c*(.62+.47*stone+.27*dirt);
            c*=1.-.22*joint;
            c*=1.-.176*(1.-smoothstep(.0,8.,q.z));
        }
        if(m==32.){
            c*=.91+.17*sin(q.y*1.9);
            c*=.46+.54*smoothstep(15.,36.,length(q.xy));
        }
        if(m==10.)c=mix(c,paint*.56,.065);
    }
    if(site&&industrial&&m<64.){
        vec2 pos=abs(n.z)>.58?q.xy:vec2(q.x+q.y,-q.z);
        vec2 tile=abs(fract(pos*vec2(.018,.019)+.17)-.5)*.966+.008;
        vec3 cement=texture2D(facades,tile+vec2(.5,0.)).rgb;
        float grime=luma(cement)-.49;
        float streak=noise3(q*vec3(2.08,2.08,.129)+vec3(1.,0.,9.));
        float blotch=noise3(q*.52);
        float damp=1.-smoothstep(2.6,8.,q.z);
        c*=.984+.51*grime+.22*(patch-.5)+.16*(grain-.48);
        if(m==36.){
            float seam=abs(fract((q.y+29.7)*1.36)-.5);
            float joint=1.-smoothstep(.02,.076,seam);
            float fall=smoothstep(18.,31.,q.z);
            float drip=(1.-fall)*smoothstep(.47,.84,streak);
            c*=.88+.13*fall-.065*joint-.21*drip;
            c=mix(c,vec3(.26,.175,.116),.43*smoothstep(.70,.91,streak)*smoothstep(.57,.8,blotch));
            if(q.y>10.435)c*=.73;
            polish=.2;
        }else if(m==37.||m==50.){
            vec2 slab=abs(fract((q.xy+vec2(.31,3.1))/vec2(6.1,5.38))-.5);
            float groove=smoothstep(.475,.5,max(slab.x,slab.y));
            float oil=1.-smoothstep(.21,.55,patch*.56+.28*blotch+.16*grain);
            c*=.96-.36*groove-.53*oil+.22*(mottling-.5);
        }else if(m==39.||m==40.){
            float chip=smoothstep(.62,.89,.49*grain+.51*streak);
            c=mix(c,vec3(.205,.149,.092),chip*.85);
            c*=.94+.15*(blotch-.5);
        }else if(m==41.){
            c*=.63+.41*smoothstep(.03,.86,fract((q.z-3.33)/.77+.5));
            c*=.74+.28*smoothstep(.0,3.5,13.-abs(q.x-10.));
            c*=.66+.33*smoothstep(2.,9.,q.z);
        }else if(m==47.)c*=.8+.17*step(.061,fract(pos.x*.85));
        if(m!=37.&&m!=50.&&m!=40.)c*=1.-(.2*streak+.23)*damp;
    }
    if(kind<46.&&(m<64.||m>=96.)){
        vec2 proj=abs(n.z)>.53?q.xy:vec2(q.x+q.y,-q.z);
        vec2 st=abs(fract(proj/vec2(31.,18.)+.23)-.5)*.948+.013;
        vec3 patina=texture2D(facades,st+vec2(.5,0.)).rgb;
        if(m!=13.&&m!=19.&&m!=12.&&m!=25.){
            c*=.714+.48*patina;
            if(marked)c=mix(c,paint*.66,.074);
            if(kind<30.){
                float dust=(1.-smoothstep(1.,8.5,q.z+.95*f))*(.074+.20*grain);
                if(clad){
                    float abrade=clamp(.65*edge+.56*mottling+.21*grain-.59,.0,.9);
                    c=mix(c,vec3(.46,.455,.383),abrade*.47);
                    float drip=noise3(q*vec3(.94,.94,.16));
                    c*=.903+.14*drip+.147*(mottling-.5);
                    if(!marked)c=mix(c,team*.79,kind<4.?.145:.088);
                }
                c=mix(c,vec3(.34,.269,.195),dust);
            }else if(kind<43.){
                float ao=(1.-smoothstep(.42,2.,abs(q.z-19.4)))*.4;
                c*=1.-ao;
                c*=.93+.07*sin(q.z*4.1+.42*sin(q.y*3.4)+q.x);
            }
        }
    }
    if(body&&kind<20.&&!glass&&m!=13.&&m!=19.){
        // Streaks and dried soil follow local panels, never the screen.
        vec3 mud=vec3(.292,.226,.162);
        float bleed=noise3(q*vec3(.55,.61,.142)+variation*7.);
        float spatter=smoothstep(.5,.83,.39*grain+.26*mottling+.35*bleed);
        float hem=1.-smoothstep(3.,10.7,q.z+f);
        float silt=hem*(.048+.19*patch+.63*spatter);
        c=mix(c,mud*(.69+.56*grain),silt);
        if(clad){
            float chipped=step(.81,.45*mottling+.55*grain);
            float leak=smoothstep(.59,.84,bleed)*(1.-smoothstep(.25,.79,abs(n.z)));
            c*=1.-leak*(.084+.23*grain);
            c=mix(c,vec3(.37,.284,.178),chipped*.35);
            c*=.951+.085*variation;
            if(m==3.||m==7.)c*=.86;
        }
    }
    if(human){
        c*=1.01+.165*variation;
        if(m==23.||m==5.)c=mix(c,vec3(.247,.199,.151),.16+.29*(1.-smoothstep(.5,3.5,q.z)));
        if(m==22.)c*=.88+.18*variation;
        if(m==10.&&q.z>21.)c=mix(c,vec3(.19,.21,.167),.35*mottling);
        if(m==24.||m==16.||m==21.||m==1.||m==3.){
            float weave=noise3(q*vec3(1.88,1.67,2.3)+variation*11.);
            c*=.77+.41*smoothstep(.395,.59,mottling*.44+.31*patch+.25*weave);
            c*=.87+.26*weave;
            c=mix(c,vec3(.343,.321,.25),.27*smoothstep(.49,.68,patch));
        }
    }
    // Local detail in the mesh coordinates remains stable as the camera
    // moves. Add broad dents and rolled-sheet striation to the reflection.
    if(kind<80.&&!glass){
        float w=m==36.?.039:body?.021:.011;
        vec3 wave=vec3(sin(dot(q,vec3(1.3,.87,.6))),sin(q.y*6.83),cos(q.x*2.76+q.y*.063));
        n=normalize(n+w*wave*(.76+.25*f));
    }
    float shade=visibility(height);
    float night=inspection>.5?0.:climate.x;
    float rain=inspection>.5?0.:climate.y;
    float dusk=max(0.,1.-abs(night-.52)*2.08);
    vec3 key=mix(vec3(1.,.79,.55),vec3(1.,.49,.205),dusk);
    key=mix(key,vec3(.25,.38,.72),pow(night,3.));
    float metalness=m==4.||m==8.||m==17.||m==7.? .71:m==1.||m==2.||m==10.? .28:0.;
    if(m==36.||m==41.||m==49.||m==44.)metalness=.64;
    if(m==39.||m==42.||m==43.)metalness=.25;
    if(body&&clad)metalness=.379;
    if(m==116.||m==118.||m==123.||m==129.)metalness=.47;
    float rough=clamp(.76-.64*polish-.32*metalness-.22*rain+.07*(grain-.5),.21,.91);
    if(m==36.)rough=.38+.146*mottling-.078*rain;
    if(body&&clad)rough=.443+.177*patch-.12*rain;
    if(human){rough=.89;metalness=0.;polish=.01;}
    bool tyre=body&&(m==5.||m==23.||m==6.);
    bool plateMetal=!human&&(alloy||m==36.||m==41.||m==42.);
    if(plateMetal)rough=clamp(rough+.24*(mottling-.42)+.10*(patch-.5),.22,.79);
    if(tyre){metalness=0.;rough=.91-.28*rain;polish=.016;}
    if(marked&&!human)rough=clamp(.50+.17*(patch-.56)-.18*rain,.25,.65);
    if(glass)rough=.15+.088*mottling;
    if(m>=80.&&m<83.){rough=.66;polish=.09;}
    if(pelt&&m>=64.&&m<96.){rough=.93-.21*rain;polish=.013;metalness=0.;}
    if(scales){rough=.58-.21*rain;polish=.128;}
    if(kind==44.&&m>=64.&&m<96.){rough=.48;polish=.21;}
    // Broaden very small highlights before integration at normal zoom.
    rough=mix(rough,max(rough,.41+.07*materialFilter.y),smoothstep(.18,.94,pixelSpan));
    // A broad reflection follows the main plane at normal distance.
    // Flakes and polished edges get their original response up close.
    rough=mix(rough,max(rough,.51+.18*tactical),regular*.72);
    polish*=1.-.18*regular-.47*tactical;
    vec3 H=normalize(v+sun);
    float NoV=max(.055,dot(n,v)),NoL=max(.0,dot(n,sun)),NoH=max(.0,dot(n,H));
    float a=rough*rough,a2=a*a,den=NoH*NoH*(a2-1.)+1.;
    float D=a2/(3.14159*den*den), k=(rough+1.)*(rough+1.)*.125;
    float G=(NoV/(NoV*(1.-k)+k))*(NoL/(NoL*(1.-k)+k));
    vec3 F0=mix(vec3(.043),max(.03*c,c*c),metalness);
    vec3 F=F0+(1.-F0)*pow(max(0.,1.-dot(H,v)),5.);
    vec3 glint=D*G*F/(4.*NoV*NoL+.001);
    vec3 skyLight=mix(vec3(.308,.355,.445),vec3(.143,.207,.336),night)*(.80+.37*n.z+.17*dot(n,sky));
    vec3 albedo=max(c*c,vec3(.0008));
    vec3 hdr=albedo*skyLight*.74+key*NoL*shade*(albedo*(1.-metalness*.42)*(1.-.62*F)+glint*1.56)*(2.05-.62*rain);
    // Broad sky, ground bounce and elongated horizon reflections. Painted
    // metal gets a wider and dimmer highlight than glass or bare sheet.
    vec3 refl=reflect(-v,n);
    float horizon=exp(-pow(abs(refl.z-.09)/(.14+.47*rough),2.));
    float blueSky=smoothstep(-.06,.68,refl.z);
    float grazing=pow(max(0.,1.-NoV),3.0);
    float strip=pow(max(0.,dot(refl,normalize(vec3(-.41,-.72,.56)))),5.);
    vec3 environment=vec3(.065,.058,.041)+vec3(.22,.309,.481)*blueSky+
                    vec3(.43,.47,.51)*horizon+vec3(1.,.937,.785)*strip;
    float coat=glass?.18:alloy?.093:m==36.?.177:body&&clad?.060:.012;
    // Broader wet reflections on brushed surfaces, tinted at grazing incidence.
    hdr+=environment*(.18*F*rain*(1.-rough)+coat+.18*grazing)*(.25+.75*shade)*(1.-.83*night)*(1.+.46*rain);
    hdr+=vec3(.106,.088,.047)*albedo*(1.-abs(n.z))*(1.-.85*night);
    hdr+=albedo*vec3(.09,.122,.159)*max(0.,dot(n,normalize(vec3(.5,.63,.14))))*(1.-.55*night);
    hdr+=vec3(.72,.86,1.)*spec*polish*(.36+.57*rain)*(.40+.6*shade)*(1.-.76*night);
    hdr=hdr*1.22/(.93+.36*hdr);
    c=sqrt(max(hdr,vec3(.0001)));
    c=max(vec3(.015),c*1.03-.028);
    c*=mix(.82,1.,smoothstep(.7,4.4,height));
    if(human&&glass)c=mix(c,vec3(.08,.116,.125),.49);
    if(marked)c=mix(c,team*(1.01-.37*night),human?.18:.265);
    if(body&&kind<20.&&!glass&&m!=13.&&m!=19.)c*=.76+.24*smoothstep(2.,9.,q.z);
    if(m==36.)c*=1.-.13*(1.-smoothstep(18.,28.,q.z));
    if(glass)c+=mix(vec3(.008,.031,.054),vec3(1.,.61,.25),night)*(.24+.67*step(.27,hash(floor(q/vec3(3.,3.,5.)))));
    if(kind>=50.&&kind<79.&&abs(n.z)<.5&&(m==1.||m==30.||m==29.)){
        vec2 u=vec2(q.x+q.y,q.z)/vec2(3.8,6.);
        float pane=step(.19,fract(u.x))*step(.4,fract(u.y))*step(.25,hash(vec3(floor(u),kind)));
        c+=vec3(.96,.59,.215)*night*pane*smoothstep(5.,9.,q.z);
    }
    // Painted lighting. Use softened steps to keep moving highlights stable.
    // Preserve wet reflections, damage, lamps and the snow layer separately.
    if(kind<80.){
        float ndl=dot(n,sun);
        float keyBand=smoothstep(-.09,.11,ndl)*.18+smoothstep(.41,.61,ndl)*.22;
        float upper=smoothstep(.52,.94,n.z);
        vec3 fill=vec3(.634,.701,.822)+vec3(.07,.066,.045)*n.z;
        vec3 direct=vec3(1.,.949,.782)*keyBand*(.12+.88*shade);
        vec3 coatColor=enamel*(fill+direct+.08*upper);
        float gloss=alloy||m==36.||m==41.?.19:marked?.14:glass?.27:.067;
        float ribbon=smoothstep(.72,.87,dot(n,normalize(vec3(.23,.36,.93))));
        float rim=smoothstep(.63,.94,1.-NoV);
        coatColor+=vec3(.84,.954,1.)*(gloss*ribbon+.105*rim+.041*edge);
        coatColor+=vec3(1.,.95,.79)*smoothstep(.22,.58,spec)*gloss;
        if(marked){
            // Shade the flanks through the team colour, keeping the
            // upper bevels lighter even on a saturated primary colour.
            float lift=smoothstep(2.,site?32.:15.,q.z);
            coatColor=coatColor*(.89+.105*lift)+team*(.108+.079*upper);
            coatColor+=vec3(.096,.128,.141)*lift*(.34+upper*.66);
        }
        // Dark seams and a restrained patina keep adjacent panels legible.
        coatColor*=.98+.062*(patch-.36)+.026*(grain-.5);
        if(site&&m==37.)coatColor*=.86+.19*mottling;
        if(site&&m==15.)coatColor+=vec3(.34,.185,.007)*(.88+.12*sin(clockTime*2.+variation*6.));
        float amount=marked?.78:human?.42:site&&m>=131.?.39:.59;
        if(plateMetal)amount=.36;
        if(tyre)amount=.23;
        if(glass)amount=.51;
        if(m==13.||m==19.)amount=.16;
        if(site&&(m==122.||m==124.||m==128.))amount=.61;
        if(site&&m==37.)amount=.6;
        if(site&&m==116.)amount=.63;
        // Preserve hard team markings and the light/dark breakup of the
        // hand-painted panels, but allow the underlying metal to show.
        bool lineVehicle=modelSlot==90.||modelSlot==91.||modelSlot==100.||modelSlot==101.||modelSlot==103.;
        // The same light response across the base, including its support
        // vehicles. Keep luminous machinery and personal fabrics separate.
        bool fieldMetal=(body&&kind<20.)||(site&&modelSlot>=300.&&modelSlot<377.);
        if(fieldMetal&&!glass&&m!=13.&&m!=19.&&m<150.){
            amount*=marked?.72:lineVehicle?.42:site?.48:.53;
            if(marked)coatColor=mix(coatColor,team*(.62+.39*upper+.13*shade),.44);
            if(clad||alloy||m==116.||m==39.||m==42.||m==117.){
                // Heat staining above the foundation and dust below the
                // raised panels. All sampling stays in object coordinates.
                float low=1.-smoothstep(1.,site?11.:9.,q.z);
                float runoff=low*(.39+.39*patch+.22*mottling);
                c=mix(c,vec3(.289,.224,.166)*(.31+.64*shade),.25*runoff*(1.-night));
                coatColor*=1.-.145*runoff;
                float wash=patch*.49+mottling*.35+grain*.16;
                float exposed=smoothstep(.51,.78,wash)*max(.18,edge);
                float weather=.93+.13*(wash-.45)+.07*(grain-.5);
                c*=weather;
                coatColor*=weather;
                c=mix(c,vec3(.62,.59,.51)*(.33+.50*shade),.24*exposed*(1.-night));
            }
        }
        if(foundry){
            if(marked)amount=.34;
            else if(m!=13.&&m!=15.)amount*=.108;
            else amount*=.57;
        }
        c=mix(c,coatColor,amount*(1.-.86*night)*(1.-.28*rain));
    }
    // Surface breakup for architecture. Object-space seams stay on the mesh
    // as the camera turns. Leave the remap bands clear at gameplay scale.
    if(foundry){
        vec2 plan=abs(n.z)>.674?q.xy:vec2(q.x+q.y,q.z);
        vec2 uvPanel=plan/vec2(5.34,3.45);
        float fine=1.-smoothstep(.17,.78,materialFilter.x*max(fwidth(uvPanel.x),fwidth(uvPanel.y)));
        float grime=noise3(q*vec3(1.02,.81,.087)+variation);
        float age=.45*patch+.25*mottling+.30*grime;
        float powder=smoothstep(.46,.88,age+.21*(1.-smoothstep(1.,10.,q.z)));
        bool copper=m==118.||m==123.||m==154.;
        bool steel=m==42.||m==44.||m==49.||m==116.||m==120.||m==121.||m==129.||m==125.;
        if(steel||copper||marked){
            vec2 joint=abs(fract(uvPanel+.5)-.5);
            float seam=1.-smoothstep(.011,.034,min(joint.x,joint.y));
            float plate=.86+.203*hash(vec3(floor(uvPanel),variation));
            float soiling=1.-.42*powder-.062*(.5-grain);
            if(steel){
                c*=mix(1.,plate*(1.-seam*.39),fine*.88);
                c*=soiling*vec3(1.045,1.009,.943);
            }else if(copper){
                c*=mix(1.,soiling,.75);
                c+=vec3(.108,.084,.043)*grazing*(1.-night);
            }else{
                c*=.928+.123*shade-.19*powder;
                c=mix(c,vec3(.612,.547,.417)*(.57+.43*shade),.48*fine*smoothstep(.57,.844,mottling*.45+grain*.34+age*.21)*(.5+.5*seam));
            }
            c+=vec3(.098,.094,.085)*(1.-night)*shade*(horizon*.54+spec*.48)*(.4+.7*grain);
        }
        if(m==117.||m==119.||m==33.||m==37.||m==46.){
            vec2 brick=plan/(m==117.?vec2(2.85,1.264):vec2(6.91,3.848));
            brick.x+=.5*mod(floor(brick.y),2.);
            vec2 bevel=fract(brick);
            float occlusion=smoothstep(.423,.495,max(abs(bevel.x-.5),abs(bevel.y-.5)));
            float face=hash(vec3(floor(brick),variation));
            c*=.96+.273*(age-.45)+.117*(grain-.431);
            c*=1.+fine*(.18*(face-.5)-.38*occlusion+.12*smoothstep(.39,.487,bevel.y-.5));
        }
        // The bind-pose occlusion bake occupies the edge attribute of these
        // models. Mask daylight, not the interior lighting in the windows.
        if(!glass&&m!=13.&&m!=15.&&m!=19.)
            c*=1.-(m==116.?.15:.364)*clamp((edge-.09)*1.16,0.,1.);
        float bounce=1.-.79*night;
        c*=1.+bounce*(marked?.105:glass?.047:.186);
        if(m==116.)c+=vec3(.157,.162,.183)*bounce*(.48+.52*shade);
        if(copper)c+=vec3(.095,.069,.021)*bounce*shade;
        if(m==33.||m==37.||m==49.)c+=vec3(.066,.06,.059)*bounce;
    }
    // Keep wear in bind space. Give the two iron finishes a dark base,
    // light edges and broken runs of exposed primer above the belt line.
    if(body&&(modelSlot==90.||modelSlot==91.)&&(clad||alloy||m==42.||m==6.)){
        float chips=noise3(q*vec3(1.62,1.81,2.99));
        float stain=noise3(q*vec3(.672,.91,.114));
        float dry=1.-.72*night;
        float seam=clamp(.83*edge+.17*(1.-abs(n.z)),0.,1.);
        float scuff=smoothstep(.62,.775,chips*.65+grain*.2+mottling*.15+.139*seam);
        float smudge=(1.-smoothstep(.19,.57,stain))*(1.-smoothstep(8.,16.,q.z));
        if(clad&&!marked){
            c*=modelSlot==90.?vec3(.79,.828,.875):vec3(.84,.836,.822);
            c+=vec3(.025,.018,.008)*smoothstep(.51,.86,patch)*dry;
        }
        c*=.927+.19*(stain-.45)+.104*(chips-.52);
        c=mix(c,vec3(.24,.158,.079)*dry,.42*smudge);
        vec3 steel=mix(vec3(.337,.219,.141),vec3(.771,.737,.64),smoothstep(.28,.73,stain));
        c=mix(c,steel*(.57+.39*shade)*dry,scuff*(.38+.28*seam));
        c+=vec3(.11,.106,.092)*grazing*dry;
    }
    if(body&&(modelSlot==101.||modelSlot==103.)&&(m==153.||m==154.||marked)){
        float day=1.-.65*night;
        float bevel=smoothstep(.47,.89,n.z);
        if(m==153.)c=c*vec3(.70,.75,.81)+vec3(.048,.056,.084)*bevel*day;
        if(m==154.)c=c*vec3(.93,.829,.71)+vec3(.29,.23,.14)*horizon*day;
        if(marked)c*=.843+.11*bevel;
        c+=vec3(.13,.133,.17)*grazing*day;
    }
    if(inspection<.5&&climate.z>.5&&m!=12.&&m!=25.&&m!=13.&&m!=19.){
        float dust=smoothstep(.5,.96,n.z+.19*grain);
        c=mix(c,vec3(.76,.82,.89)*mix(vec3(1.),vec3(.39,.53,.71),night),dust*(kind>=50.?.67:.21));
    }
    if(kind>=80.){
        c*=vec3(1.,1.,.859)*(.54+.59*smoothstep(12.,38.,q.z));
        c+=vec3(.139,.126,.061)*shade*grain;
        if(kind>=82.&&m!=28.&&q.z>10.){
            c=mix(c,c*vec3(.94,1.04,.73),.92);
            c*=.51+.51*smoothstep(27.,42.,q.z);
            c+=vec3(.192,.214,.106)*shade*smoothstep(.61,.98,n.z)*(.35+.65*grain);
        }
    }
    if(kind>=80.&&(m==26.||m==27.)){
        float highLeaf=smoothstep(.079,.61,luma(c));
        vec3 sunLeaf=mix(vec3(.408,.61,.264),vec3(.708,.69,.25),variation);
        vec3 leaves=mix(vec3(.075,.191,.105),sunLeaf,highLeaf);
        c=mix(c,leaves,(1.-night)*.73);
        c*=.947+.091*patch;
    }
    if(kind>=80.&&drive.y>.0){
        float singe=smoothstep(.08,.92,drive.y+.32*(patch-.5));
        c=mix(c,vec3(.095,.058,.037)*(.48+.84*grain),singe);
    }
    if(m==14.&&kind>=50.&&q.z>25.)c+=vec3(.68,.035,.015)*pow(max(0.,sin(clockTime*3.5)),4.);
    if(m==13.||m==19.)c+=vec3(.22,.155,.067)+vec3(.54,.405,.206)*night;
    // Warm light moves up the three amber faces. Keep the opaque
    // collars, ribs, and the central dome out of the emission bands.
    if(modelSlot==304.&&m==15.&&q.z>25.&&q.z<37.){
        float heat=.5+.5*sin(q.z*.53-clockTime*2.1+variation*6.283);
        c+=vec3(.172,.084,.014)*(.30+.70*heat*heat+.55*night)*integrity;
    }
    // Dark-centred furnace stacks cycle gently at different phases.
    if(modelSlot==302.&&(m==15.||m==39.)&&q.z>40.&&q.y>15.){
        float heat=.5+.5*sin(2.46*clockTime+.31*q.x+.27*q.y+variation*6.28);
        c+=vec3(.515,.187,.017)*(.54+.64*heat+.49*night)*integrity;
    }
    if(modelSlot==107.&&m==39.&&q.z>23.){
        float sweep=.5+.5*sin(clockTime*4.8+variation*6.283);
        c+=vec3(.27,.125,.018)*sweep*sweep;
    }
    if(site&&!foundry&&m==122.){
        float glint=.5+.5*sin(q.z*.49-clockTime*1.68+variation*6.283);
        c+=vec3(.031,.271,.168)*(.41+.47*glint+.33*night);
    }
    if(site&&!foundry&&(m==124.||m==128.)){
        vec3 lamp=m==124.?vec3(.269,.065,.338):vec3(.063,.269,.129);
        c+=lamp*(.63+.42*night+.076*sin(clockTime*1.27+variation*6.283+q.z*.23));
    }
    // Glass reservoir colours remain distinct under different team paints.
    if(m>=150.&&m<=152.){
        float arc=.5+.5*sin(q.z*.62+variation*6.283-clockTime*1.73);
        float edgeGlow=pow(1.-min(NoV,1.),2.);
        vec3 glow=m==150.?vec3(.055,.34,.66):m==151.?vec3(.29,.48,.098):vec3(.015,.48,.285);
        if(psiGlass)glow=vec3(.37,.084,.61);
        c+=glow*(.46+.36*arc+.27*night)+vec3(.36,.55,.51)*edgeGlow;
    }
    if(foundry&&glass){
        float day=1.-.83*night;
        float band=smoothstep(-.16,.13,refl.z);
        float highlight=pow(max(0.,dot(refl,normalize(vec3(-.34,.82,.52)))),32.);
        if(m==151.||m==150.||m==128.||m==122.||m==124.){
            float shimmer=.5+.5*sin(1.226*clockTime+.621*q.z+variation*6.28);
            vec3 fluid=m==150.?vec3(.447,.518,.973):m==151.?vec3(.724,.654,.293):
                m==124.?vec3(.403,.257,.619):vec3(.216,.632,.563);
            vec3 reflection=vec3(.113,.148,.187)*band+(.143*horizon+.154*grazing+.67*highlight)*day;
            c=mix(c,fluid*(.39+.48*NoV+.114*shimmer)+reflection,m==150.?.5:.87);
        }
        if(m==126.||m==45.)c=mix(c,vec3(.085,.119,.148)+vec3(.191,.234,.256)*band+.25*horizon,.62*day);
    }
    if((modelSlot==101.||modelSlot==103.)&&m==152.){
        // A tinted inner meniscus, the reflected horizon and a moving
        // highlight let a circular window read at field and portrait scale.
        float pulse=.5+.5*sin(1.74*clockTime+.39*q.z+6.28*variation);
        vec3 glassColor=mix(vec3(.014,.163,.182),vec3(.044,.786,.59),
            smoothstep(-.17,.84,refl.z)*.63+.29*NoV);
        glassColor+=vec3(.017,.43,.286)*(1.-smoothstep(-.82,-.06,refl.z))*(.49+.51*pulse);
        glassColor+=vec3(.32,.64,.65)*grazing+vec3(.54,.8,.79)*pow(NoH,53.);
        glassColor+=vec3(.18,.33,.32)*horizon;
        c=mix(c,glassColor,.894);
    }
    if(site&&m==155.){
        // A broad horizon reflection and small, sharp highlights on the
        // polished weather collectors. Keep the lower hemisphere dark.
        vec3 r=reflect(-v,n);
        float shine=max(0.,dot(n,normalize(v+vec3(-.38,.42,.77))));
        vec3 silver=mix(vec3(.085,.096,.186),vec3(.55,.59,.77),smoothstep(-.22,.93,r.z));
        silver+=vec3(.32,.36,.41)*exp(-pow(abs(r.z-.28)*10.,2.));
        silver+=vec3(.89,.93,1.)*(pow(shine,54.)+.25*pow(shine,9.));
        silver+=vec3(.26,.32,.45)*pow(1.-min(NoV,1.),2.);
        c=mix(c,silver*(1.-.66*night),.87);
    }
    if(site){
        vec3 service=modelSlot>=341.&&modelSlot<370.?vec3(.68,.21,1.):
            modelSlot>=323.&&modelSlot<341.?vec3(1.,.33,.08):vec3(.36,.77,1.);
        float grid=1.-operation.y*.78;
        if(glass||m==15.||m==150.){
            c+=service*night*grid*(.19+.25*drive.y+.24*operation.x);
            c*=1.-.65*operation.y;
        }
        if(kind>=53.&&kind<=55.&&L.z>12.){
            c*=1.-.33*operation.y;
            if(m==15.||m==39.||glass)c+=vec3(.84,.12,.03)*operation.y*(.55+.35*sin(clockTime*5.));
        }
    }
    if(human&&marked)c=mix(c,team*(1.17-.4*night),.39);
    if(!squad&&human&&kind<=31.&&m>=64.&&m<80.&&m!=75.&&m!=78.&&q.z>14.7)
        c=mix(c,team*(.86+.46*light),.39);
    c+=vec3(.77,.41,.15)*flash*.53;
    if(kind<8.&&q.z>7.&&q.z<12.5)c*=.71+.29*smoothstep(9.,18.,length(q.xy));
    c*=mix(.79,1.,smoothstep(.0,5.,height));
    if(site){
        float sunlit=(1.-.82*night)*integrity;
        if(modelSlot>=300.&&modelSlot<=322.){
            // Brushed aluminium and blue sky caught in the upper glazing.
            if(m==44.||m==42.||m==122.)c+=vec3(.046,.061,.078)*sunlit*(.53+.47*abs(n.z));
            if(glass)c+=vec3(.024,.09,.14)*sunlit*smoothstep(4.,22.,L.z);
        }else if(modelSlot>=323.&&modelSlot<=340.){
            if(marked)c+=vec3(.12,.025,.007)*sunlit*team.r;
            if(!marked&&!glass)c*=mix(vec3(.81,.76,.71),vec3(1.),smoothstep(.0,9.,L.z));
        }else if(foundry&&(m==124.||m==128.)){
            float band=max(0.,sin(.32*L.z-.09*L.y-2.1*clockTime+6.28*variation));
            c+=vec3(.115,.022,.21)*band*band*band*integrity;
        }
        if(m==15.&&drive.y>.0)c+=vec3(.47,.18,.024)*drive.y*(.5+.5*sin(10.*clockTime));
    }
    float damage=(1.-smoothstep(.18,.59,integrity))*(.22+.41*smoothstep(-.8,1.,f));
    c*=1.-damage;
    c=mix(c,c*vec3(.22,.16,.13),burnt);
    if(m==13.||m==19.)c+=.045;
    if(site&&m==39.)c+=vec3(.114,.043,.006)*(1.-night);
    if(human){
        c*=.91+.19*smoothstep(10.,19.,q.z);
        if(!squad&&kind<=31.&&q.z>20.){
            // Keep team colours legible on a matte, sunlit helmet.
            c=mix(c,c*vec3(.77,.79,.83)+.033*patch,smoothstep(20.,22.,q.z));
        }
    }
    if(squad){
        float day=1.-.78*night;
        // Soft bounce under the helmet brim, and reflected sky on lenses.
        if(m>=80.&&m<83.)c+=sqrt(albedo)*vec3(.173,.153,.13)*day;
        if(m==40.||m==19.||m==93.){
            vec3 tint=m==40.?vec3(1.,.53,.076):m==93.?vec3(.06,.94,.69):vec3(.17,.73,1.);
            float skyBand=smoothstep(-.06,.63,refl.z);
            c=mix(c,tint*(.32+.6*skyBand)+vec3(.27*horizon+.23*grazing),.81);
            c*=.67+.33*day;
        }
        if(marked)c*=.93+.16*smoothstep(-.26,.6,n.z);
        c+=vec3(.084,.11,.139)*grazing*day;
    }
    if(pelt&&m>=64.&&m<96.){
        c+=vec3(.118,.113,.099)*grazing*(.36+.64*shade)*(1.-night);
    }
    // Separate the broad paint shapes from the frame underneath. All wear is
    // evaluated in the bind pose, with fine marks fading below pixel size.
    bool structure=modelSlot>=300.&&modelSlot<377.;
    bool hull=modelSlot>=90.&&modelSlot<177.;
    bool crew=human&&modelSlot>=200.&&modelSlot<263.&&modelSlot!=223.&&!pelt&&!scales;
    bool street=modelSlot>=400.&&modelSlot<=700.;
    if(street){
        // Clean skylight on street-facing glass. The dirt line follows the
        // building in object space and doesn't cover powered windows.
        float sunlight=(1.-night)*(.42+.58*shade);
        float scale=1.-smoothstep(.5,1.2,pixelSpan);
        if(m==139.){
            float sky=smoothstep(-.13,.31,refl.z);
            vec3 env=mix(vec3(.071,.092,.113),vec3(.311,.458,.56),sky);
            float sill=1.-smoothstep(.12,.18,abs(fract(L.z*.421)-.23));
            c=mix(c,env+(.071+.137*grazing)*horizon,.45*sunlight);
            c*=1.-sill*scale*.14;
        }else if(m>=131.&&m<=144.&&m!=140.){
            float dust=1.-smoothstep(3.,9.+2.*patch,L.z);
            float soot=(.35+.65*(1.-mottling))*dust;
            c*=1.+sunlight*(.075*n.z-.29*soot+.1*(patch-.5));
            c+=sunlight*vec3(.032,.039,.049)*grazing;
        }
    }
    if(structure||hull||crew){
        float day=(1.-.82*night)*(1.-.55*rain);
        float keyLight=.38+.62*shade;
        float grit=patch*.48+mottling*.52;
        float fine=1.-smoothstep(.26,1.28,pixelSpan);
        float low=1.-smoothstep(.7,site?13.:7.7,L.z);
        float lift=smoothstep(-.28,.96,n.z);
        vec3 skyEdge=(.039+.105*horizon+.07*strip)*vec3(.74,.87,1.);
        if(crew){
            if(marked){
                // Matte dye on a field jacket. A strongly dyed cap, shoulder
                // flashes and piping keep the team visible at normal zoom.
                float cap=smoothstep(19.64,21.4,L.z);
                float flashBand=smoothstep(3.,3.98,abs(L.y))*smoothstep(15.3,16.6,L.z);
                float brim=1.-smoothstep(.075,.27,abs(L.z-22.24));
                float insignia=max(cap,flashBand);
                if(!squad)insignia=max(insignia,.48);
                vec3 cloth=modelSlot==200.?vec3(.257,.326,.237):
                           kind==31.||modelSlot==227.||modelSlot==248.?vec3(.36,.264,.203):
                           kind==36.||modelSlot==245.||modelSlot==250.?vec3(.254,.171,.32):vec3(.17,.235,.301);
                float fold=.88+.20*grit+.05*sin(L.z*5.+.86*L.y+patch*3.)*fine;
                vec3 tint=mix(cloth,team,.19+.72*insignia);
                vec3 weave=tint*(.58+.26*lift+.27*NoL*keyLight+.22*shade)*fold;
                c=mix(c,weave+skyEdge*(.27+.49*cap),day*(.94-.16*cap));
                c+=vec3(.096,.091,.074)*day*insignia*pow(NoH,20.);
                c*=1.-.47*brim*fine*cap;
                c+=vec3(.13,.135,.135)*day*cap*lift*grit;
            }else if(m>=64.&&m<=79.){
                c*=.87+.18*lift+.095*grit;
                c+=vec3(.043,.04,.032)*grazing*day;
            }
            if(m>=80.&&m<=82.)c*=mix(vec3(.74,.69,.64),vec3(1.04,1.02,.99),1.-smoothstep(20.6,22.3,L.z));
        }else if(marked||clad||alloy||m==42.||m==116.||m==120.||m==153.||m==121.){
            float paintLight=.51+.29*lift+.45*NoL*keyLight;
            if(marked){
                // A coloured enamel with diffuse skylight on shaded planes.
                // The primer is deliberately neutral, even for violet teams.
                vec3 paintFilm=mix(team,vec3(.29,.32,.346),.19)*paintLight;
                paintFilm*=.90+.15*grit+.085*shade;
                c=mix(c,paintFilm+skyEdge*(.23+.34*lift),.78*day);
            }
            vec2 plate=mix(vec2(q.x+q.y,q.z),q.xy,step(.7,abs(n.z)));
            vec2 grid=abs(fract(plate/(site?vec2(9.2,5.8):vec2(7.8,4.7))+.5)-.5);
            float join=1.-smoothstep(.006,.037,min(grid.x,grid.y));
            float pins=1.-smoothstep(.012,.039,length(grid-vec2(.072,.083)));
            float wear=smoothstep(.54,.79,grit*.72+.28*grain)*(.33+.67*join);
            float under=low*(.35+.65*grit);
            vec3 oxide=mix(vec3(.286,.219,.161),vec3(.614,.596,.542),lift);
            c*=1.-day*(.16*under+.21*join*fine+.12*(.52-grit));
            c=mix(c,oxide*keyLight,day*fine*wear*.62);
            c+=day*keyLight*(vec3(.28,.262,.214)*pins*fine+skyEdge*(.21+.53*grazing));
            if(hull&&m==153.)c=mix(c,vec3(.19,.112,.271)*paintLight,.74*day);
            if(hull&&!marked){
                bool violet=modelSlot==101.||modelSlot==103.||modelSlot==105.||modelSlot==106.||
                            modelSlot==111.||modelSlot==112.||modelSlot==113.||modelSlot==115.||
                            modelSlot==151.||modelSlot==162.||modelSlot==163.;
                bool iron=modelSlot<100.||modelSlot==110.||(modelSlot>=147.&&modelSlot<=150.)||
                          modelSlot==156.||modelSlot==157.||modelSlot==164.||modelSlot==171.;
                vec3 steelTint=violet?vec3(.234,.19,.292):iron?vec3(.282,.241,.218):vec3(.364,.436,.519);
                if(clad)c=mix(c,steelTint*paintLight,.22*day);
                c+=day*vec3(.102,.121,.158)*grazing;
            }
            if(hull&&kind>=26.){
                // Salt and water staining on the hull, separate from road dirt.
                float salt=1.-smoothstep(1.,6.,L.z+.93*grit);
                c=mix(c,vec3(.091,.157,.169)*keyLight,salt*.45*day);
                c+=day*vec3(.067,.082,.079)*salt*grit;
            }else if(hull&&kind<20.){
                float dust=(1.-smoothstep(1.,12.5,L.z+grit*2.7))*(.31+.64*grit);
                c=mix(c,vec3(.381,.31,.221)*keyLight,.44*day*dust);
            }
        }
        // Broad reflections on coated steel, directional brushing on bare
        // edges and a wider, dull highlight on elastomer. Texture coordinates
        // stay in the bind pose even when the chassis or head is moving.
        if(plateMetal){
            float brushed=.5+.5*sin(dot(L,vec3(.48,3.3,16.7))+patch*2.2);
            float ribbon=1.-smoothstep(.018,.18+.21*rough,abs(refl.z-.21+.078*patch));
            vec3 reflection=vec3(.149,.188,.219)*ribbon+vec3(.266,.217,.162)*strip;
            c=c*(.93+.052*grit+.078*brushed*detailMask)
                +reflection*day*(.38+.62*grazing)*keyLight;
        }else if(tyre){
            float edgeSheen=.03+.11*rain;
            c=c*vec3(.79,.835,.89)+vec3(.16,.15,.124)*low*day*(.26+.54*grit)
                +skyEdge*edgeSheen*grazing;
        }else if(glass){
            float line=1.-smoothstep(.014,.092,abs(refl.z-.16));
            vec3 pane=mix(vec3(.052,.087,.111),vec3(.245,.389,.510),smoothstep(-.22,.8,refl.z));
            c=mix(c,pane+vec3(.23,.26,.28)*line+.22*grazing,.42*day);
        }
        if(marked){
            // The shoulder and crown carry the team identity at field zoom.
            // Never recolour unmarked civilian, skin or equipment surfaces.
            float farView=smoothstep(crew?.19:.32,crew?.74:1.12,pixelSpan);
            float patchArea=crew?smoothstep(11.,18.,L.z):.56+.40*lift;
            float daylight=1.-.57*night;
            vec3 enamelLight=team*(.76+.37*lift+.14*NoL*shade)*daylight;
            c=mix(c,enamelLight,patchArea*(.13+.42*farView));
            if(!crew)c+=vec3(.103,.128,.15)*strip*keyLight*(1.-rough)*day;
            else{
                float weave=sin(L.z*11.3+L.x*4.)*sin(L.y*13.7-L.x*2.4);
                c*=1.+.091*weave*detailMask;
            }
        }
        if(crew){
            float silhouette=smoothstep(7.,19.,L.z);
            float distanceFill=smoothstep(.17,.88,pixelSpan);
            c*=1.+.19*distanceFill*(silhouette-.32);
            c+=vec3(.078,.092,.112)*silhouette*(.45+.55*lift)*distanceFill*(1.-.53*night);
            if(marked)c+=night*distanceFill*silhouette*team*.143;
        }
        if(structure&&m==124.){
            float lum=.72+.21*sin(.33*q.z+clockTime*2.);
            c=mix(c,vec3(.72,.30,1.)*lum+vec3(.26,.14,.36)*NoV,.78*(1.-operation.y));
        }
        if(modelSlot==323.&&marked&&L.y<4.&&L.x>8.&&L.z>21.){
            float ramp=dot(L.yz-vec2(-12.,38.),vec2(.675,-.738));
            float seam=abs(mod(ramp,4.8)-2.4);
            float band=(1.-smoothstep(.1,.28,seam))*fine;
            float stripe=smoothstep(.2,.33,fract((ramp+L.x*.38)*.75));
            c=mix(c,vec3(.164,.155,.148)*keyLight,band*.74);
            if(ramp>11.5&&ramp<14.2)c=mix(c,mix(vec3(.145,.136,.11),vec3(.921,.639,.201),stripe)*keyLight,.87*day);
        }
        if(hull&&m==154.){
            c=mix(c,vec3(.71,.48,.214)*(.47+.54*lift+.26*horizon)*keyLight,.57*day);
        }
        if(site&&(m==37.||m==33.||m==117.||m==46.)){
            c*=.91+.18*grit-.18*low;
            c=mix(c,vec3(luma(c)),m==117.?.11:.28);
        }
        if((m==12.||m==45.||m==126.)&&!crew){
            float line=smoothstep(-.14,.16,refl.z+.045*(grit-.5));
            vec3 tint=mix(vec3(.059,.095,.113),vec3(.233,.419,.563),line);
            c=mix(c,tint*keyLight+skyEdge*(.42+grazing)+vec3(.13,.124,.111)*horizon,.72*day);
        }
        if(modelSlot==327.&&m==150.&&L.z>17.){
            // Inner blue core seen through tinted, reflective glass.
            float band=smoothstep(-.1,.66,refl.z);
            float pulse=sin(clockTime*1.8);
            float core=pow(NoV,5.)*(.93+.07*pulse);
            vec3 glow=vec3(.032,.136,.279)+vec3(.044,.193,.183)*band+
                      vec3(.116,.438,.927)*core+vec3(.31,.48,.69)*grazing;
            glow+=vec3(.73,.9,1.)*(.46*horizon+pow(NoH,64.))*keyLight;
            c=mix(c,glow,.86);
        }
        if(!glass&&m!=13.&&m!=19.&&m!=39.){
            // Soft highlight roll-off, preserving saturation in the midtones.
            vec3 over=max(vec3(0.),c-.75);
            c-=over*over/(over+.37);
        }
    }
    // Preserve the livery as large colour regions when a wheel or
    // helmet is only a few pixels. Keep damage, emission and weather.
    if(regular>0.&&(hull||structure||crew||street)){
        float up=smoothstep(-.17,.85,n.z);
        float sun=(1.-night)*(1.-.68*rain)*smoothstep(.12,.84,integrity);
        float plane=(.64+.43*up)*(.69+.31*shade);
        vec3 base=sqrt(albedo);
        float weight=.0;
        if(marked){
            base=team*1.17+.026;
            weight=.84;
        }else if(hull&&(clad||tyre||alloy||m==9.)){
            if(tyre)base=vec3(.117,.127,.145);
            if(alloy)base=vec3(.48,.52,.55);
            if(clad)base=mix(base,paint,.4)*1.15;
            weight=tyre?.74:.58;
        }else if(crew&&m>=64.&&m<80.){
            base=mix(base,team,.52*smoothstep(8.,13.,L.z));
            weight=.69;
        }else if((structure||street)&&(clad||alloy||m==36.||m==37.||m==41.)){
            weight=.39;
        }
        c=mix(c,base*plane,weight*sun*(.22*regular+.78*tactical));
        float chroma=(.08*regular+.18*tactical)*sun;
        c=max(vec3(0.),c+(c-luma(c))*chroma);
    }
    if(site&&drive.w>.01&&drive.w<.99){
        // A narrow moving glint on the exposed assembly seam.
        bool psi=(modelSlot>=341.&&modelSlot<=362.)||(modelSlot>=374.&&modelSlot<=376.);
        float seam=1.-smoothstep(.45,2.7,abs(L.z-76.*drive.w+5.));
        vec3 tint=psi?vec3(.61,.14,.99):foundry?vec3(1.,.29,.045):vec3(.35,.76,.98);
        c+=seam*tint*smoothstep(.02,.12,drive.w)*(1.-smoothstep(.78,.99,drive.w))*(.28+.33*grain);
    }
    if(human&&action.z<0.){
        float down=smoothstep(.15,.83,-action.z);
        // The team cloth faces away from the sun at the end of the
        // roll. Retain its pigment even in contact shadow.
        float tunic=(m>=64.&&m<80.)?smoothstep(7.,11.,L.z):0.;
        vec3 fieldColor=mix(c*1.54+vec3(.041,.046,.038),team*1.4+.094,
                            marked?.87:tunic*.70);
        c=mix(c,fieldColor,down*(1.-.65*night));
    }
    if(aloft.y>.5){
        // Invulnerable: near-black iron with a slow red pulse along the edges.
        float lum=dot(c,vec3(.3,.6,.1));
        float beat=.5+.5*sin(clockTime*7.3);
        vec3 iron=vec3(.055,.012,.014)+vec3(.62,.05,.035)*lum*lum*(.75+.5*beat);
        c=mix(c,iron,.9);
    }
    if(inspection<.5&&kind<80.){
        // Pale skylight on the upper edges and a restrained earth bounce
        // beneath eaves. Suppress both at night and on illuminated details.
        float up=smoothstep(.19,.95,n.z);
        float edgeLight=pow(1.-min(NoV,1.),3.)*smoothstep(-.27,.71,n.z);
        vec3 bounce=vec3(.067,.052,.023)*(1.-smoothstep(-.65,.06,n.z));
        vec3 top=vec3(.046,.056,.068)*(up*.41+edgeLight)*(.43+.57*shade);
        c+=(bounce+top)*(1.-night)*integrity*(.68+.32*metalness);
    }
    if(site&&glass&&integrity<.79){
        // Break panes in model space. Recessed frames stay visible and
        // extinguished windows stay dark even at night.
        vec2 wall=vec2(abs(N.x)>abs(N.y)?L.y:L.x,L.z)/vec2(3.9,4.8);
        vec2 local=fract(wall)-.5;
        float index=hash(vec3(floor(wall),floor((L.x+L.y)*.04)));
        float crack=abs(sin(atan(local.y,local.x+.0001)*3.+index*14.+length(local)*5.));
        float stress=1.35*(.79-integrity)-index;
        if(stress>0.){
            float frame=smoothstep(.412,.47,max(abs(local.x),abs(local.y)));
            float hole=smoothstep(.07,.43,stress)*step(length(local),.33+.19*crack);
            c=mix(c*.66+vec3(.29,.314,.32)*(1.-smoothstep(.01,.082,crack)),
                  vec3(.027,.032,.041)+vec3(.18,.046,.004)*burnt,hole);
            c=mix(c,vec3(.111,.113,.12),frame);
        }
    }
    float haze=.009+.011*smoothstep(0.,48.,height);
    c=mix(c,vec3(.819,.753,.694),haze*(1.-night));
    if(shadow>2.5){
        // The surface receives a premultiplied reflection. Higher parts
        // of the model are dispersed more strongly by the small waves.
        float a=1.-smoothstep(7.,108.,worldAnchor.z+height-waterZ);
        gl_FragData[0]=vec4(c*a,a);
        return;
    }
    float visibility3=1.;
    if(pivot3.w>0.&&inspection<.5){
        // Reconstruct the shaded sample in map space using the same
        // clip-space depth and reciprocal w as the color pass.
        float w=1./gl_FragCoord.w;
        float depth=(1.-2.*gl_FragCoord.z)*4096.*w;
        vec2 local=(pix-window3)*w/pivot3.w;
        float along=basis.z*local.y+basis.w*depth;
        vec2 p=pivot3.xy+vec2(basis.x*local.x+basis.y*along,basis.x*along-basis.y*local.x);
        vec2 cell=vec2(p.x+p.y,p.y-p.x)/60.-veilRect.xy;
        float mask=texture2D(veil,(cell-vec2(.039))*veilRect.z).r;
        if(shadowed>.5){
            vec3 samplePos=vec3(p,pivot3.z+basis.z*depth-basis.w*local.y);
            c*=1.-vec3(.103,.081,.055)*cloudCover(p,clockTime)*(1.-night);
            vec3 bank=texture2D(relief,cell*veilRect.z).rgb;
            float above=max(0.,samplePos.z-bank.r*736.122);
            c*=1.-vec3(.32,.26,.16)*smoothstep(.02,1.65,bank.g*10.625-above/17.32)*(1.-night);
            vec3 radiance=vec3(0.);
            for(int i=0;i<sourceCount;i++){
                vec4 lamp=sources[2*i];
                vec3 d=lamp.xyz-samplePos;
                float rr=dot(d,d);
                float w=max(0.,1.-rr*lamp.w);
                vec3 dir=d*inversesqrt(rr+1.);
                float bounce=max(0.,dot(n,dir));
                float spec=pow(max(0.,dot(refl,dir)),14.);
                radiance+=sources[i*2+1].rgb*w*w*(.17+.83*bounce+.77*spec);
            }
            c+=min(vec3(1.),radiance)*(.29+.89*c)*(1.+.86*night);
        }
        // A visible foundation does not imply a visible roof. Project
        // the fragment back onto the native shroud at the foot elevation.
        // Only constrain scenery, and never open a closed world cell.
        // Keep revealed faction buildings intact. Civilian scenery and
        // trees crossing the boundary still need per-fragment coverage.
        if((site&&(kind<70.||kind==78.))||aloft.x>30.)mask=1.;
        else if(kind>=70.&&height>0.){
            vec2 projected=cell-vec2(1.7320508*height/60.);
            float cover=texture2D(veil,(projected-vec2(.039))*veilRect.z).r;
            if(cover<.94){
                vec2 point=p*vec2(1.,.5)-vec2(0.,.8660254*(worldAnchor.z+height))
                    -mapScroll+(view-vec2(168.,32.))*.5;
                if(point.x>3.&&point.y>3.&&point.x<view.x-171.&&point.y<view.y-35.){
                    vec2 dx=vec2(3.,0.),dy=dx.yx;
                    float lit=.2*(nativeLight(point)+nativeLight(point-dx)+nativeLight(point+dx)
                               +nativeLight(point-dy)+nativeLight(point+dy));
                    // A dark roof crop in the native image must not
                    // become a bright tip beyond the terrain boundary.
                    cover=min(cover+.065*(lit-.5),.32+.62*lit);
                }
                mask=min(mask,cover);
            }
        }
        // A green bounce on feet, tracks and lower walls. Keep aircraft
        // and the sidebar preview in their normal faction colours.
        float rad=texture2D(veil,cell*veilRect.z).b;
        if(rad>0.&&aloft.x<4.){
            float glow=sqrt(rad)*exp(-max(0.,height)*.053);
            c+=vec3(.081,.403,.022)*glow*(.94-.43*n.z);
        }
        visibility3=smoothstep(.380,.701,mask);
        // A covered surface must not leave a pick ID or an edge in
        // the depth-based lighting pass. Keep the underlying ground hit.
        if(visibility3<=0.)discard;
        c=mix(vec3(.008,.014,.019),c,visibility3);
    }
    gl_FragData[0]=vec4(c,1.);
    gl_FragData[1]=vec4(idCode,visibility3,64./255.);
    gl_FragData[2]=vec4(idCode,0.,1.);
}
