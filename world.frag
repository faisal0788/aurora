#version 120
uniform vec3 paint,team,action;
varying float buildCut;
uniform vec2 hitCode;
uniform vec3 lens;
uniform vec4 pivot3,basis;
uniform float invDistance;
uniform vec2 window3;
uniform vec3 worldAnchor;
uniform sampler2D sunlight,veil;
uniform vec3 veilRect;
uniform vec4 climate;
uniform float flash,shadowed,inspection,variation;
uniform vec2 aloft;
varying vec2 shadowUV;
float visibility(float h){
    if(inspection>.5||shadowed<.5)return 1.;
    float sum=0.;
    vec2 p=vec2(1./3072.,1./2048.);
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
        float z=texture2D(sunlight,shadowUV+p*vec2(float(x),float(y))*1.34).r*320.;
        sum+=smoothstep(1.55,3.4,z-h);
    }
    return 1.-sum/9.;
}
uniform vec2 resolution,view,mapScroll;
uniform sampler2D field;
float nativeLight(vec2 at){
    vec3 rgb=texture2D(field,at/view).rgb;
    return smoothstep(.014,.071,max(max(rgb.r,rgb.g),rgb.b));
}
uniform float kind,integrity,clockTime,shadow;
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
void main(){
    if(buildCut<0.||(kind>=30.&&kind<46.&&height<-.08))discard;
    float burnt=0.;
    if(kind>=50.&&kind<80.&&integrity<.50&&L.z>10.){
        vec2 seam=(L.xy-vec2(15.,-5.))*vec2(.82,1.);
        float chips=hash(floor(L*vec3(1.3,.59,.68)));
        float d=length(seam)+chips*3.4+2.*sin(floor(L.y)*2.54);
        float rim=8.+smoothstep(.0,.4,.50-integrity)*4.;
        if(L.z>18.&&d<rim&&fract((L.y+1.)*.16)>.07)discard;
        burnt=smoothstep(10.,19.,L.z)*(1.-smoothstep(rim,rim+9.,d));
    }
    if(kind>=80. && kind<82. && mat>25.5 && mat<27.5){
        float holes=hash(floor(L*1.3));
        if(holes<.25 && hash(floor(L*.65))<.82)discard;
    }
    if(shadow>.5){gl_FragData[0]=vec4(clamp(height/320.,.006,1.),0.,0.,1.);return;}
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
    bool human=kind>=30.&&kind<43.;
    bool industrial=m>=36.;
    bool glass=m==12.||m==25.||m==45.;
    bool marked=m==10.;
    bool body=kind<30.;
    bool clad=m<=3.||m==7.||m==20.||marked;
    bool alloy=m==4.||m==8.||m==17.||m==44.||m==49.;
    vec3 c=paint;
    float grain=hash(floor(q*3.));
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
            float lod=1.-smoothstep(.21,1.16,max(fwidth(uv.x),fwidth(uv.y)));
            c*=.96+.084*hash(vec3(floor(uv),1.));
            c=mix(c,vec3(.71,.679,.61),.46*joint*lod);
        }
        if(m==133.)c=vec3(.882,.826,.679);
        if(m==134.||m==142.) {
            c=m==134.?vec3(.535,.211,.128):vec3(.21,.235,.253);
            float row=abs(n.x)>abs(n.y)?q.x:q.y;
            float f=1.-smoothstep(.26,1.15,fwidth(row));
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
        polish=.53;
        glass=true;
    }
    if(m==153.){c=vec3(.325,.102,.471);polish=.34;}
    if(m==154.){c=vec3(.986,.62,.083);polish=.47;alloy=true;}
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
    float wear=clamp(edge*smoothstep(.37,.89,grain*.51+mottling*.49)*.66,0.,1.);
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
    if(glass)rough=.17;
    if(m>=80.&&m<83.){rough=.66;polish=.09;}
    if(kind==44.&&m>=64.&&m<96.){rough=.48;polish=.21;}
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
    vec3 hdr=albedo*skyLight*.74+key*NoL*shade*(albedo*(1.-metalness*.42)+glint*1.56)*(2.05-.62*rain);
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
    hdr+=environment*(coat+.18*grazing)*(.25+.75*shade)*(1.-.83*night)*(1.+.46*rain);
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
        float amount=marked?.89:human?.48:site&&m>=131.?.39:.709;
        if(glass)amount=.51;
        if(m==13.||m==19.)amount=.16;
        if(site&&(m==122.||m==124.||m==128.))amount=.61;
        if(site&&m==37.)amount=.6;
        if(site&&m==116.)amount=.63;
        c=mix(c,coatColor,amount*(1.-.86*night)*(1.-.28*rain));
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
        vec3 leaves=mix(vec3(.09,.239,.13),vec3(.61,.823,.202),
                        smoothstep(.085,.57,luma(c)));
        c=mix(c,leaves,(1.-night)*.59);
    }
    if(m==14.&&kind>=50.&&q.z>25.)c+=vec3(.68,.035,.015)*pow(max(0.,sin(clockTime*3.5)),4.);
    if(m==13.||m==19.)c+=vec3(.22,.155,.067)+vec3(.54,.405,.206)*night;
    if(site&&m==122.){
        float glint=.5+.5*sin(q.z*.49-clockTime*1.68+variation*6.283);
        c+=vec3(.031,.271,.168)*(.41+.47*glint+.33*night);
    }
    if(site&&(m==124.||m==128.)){
        vec3 lamp=m==124.?vec3(.269,.065,.338):vec3(.063,.269,.129);
        c+=lamp*(.63+.42*night+.076*sin(clockTime*1.27+variation*6.283+q.z*.23));
    }
    // Glass reservoir colours remain distinct under different team paints.
    if(m>=150.&&m<=152.){
        float arc=.5+.5*sin(q.z*.62+variation*6.283-clockTime*1.73);
        float edgeGlow=pow(1.-min(NoV,1.),2.);
        vec3 glow=m==150.?vec3(.055,.34,.66):m==151.?vec3(.29,.48,.098):vec3(.015,.48,.285);
        c+=glow*(.46+.36*arc+.27*night)+vec3(.36,.55,.51)*edgeGlow;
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
    if(human&&marked)c=mix(c,team*(1.17-.4*night),.39);
    if(human&&kind<=31.&&m>=64.&&m<80.&&m!=75.&&m!=78.&&q.z>14.7)
        c=mix(c,team*(.86+.46*light),.39);
    c+=vec3(.77,.41,.15)*flash*.53;
    if(kind<8.&&q.z>7.&&q.z<12.5)c*=.71+.29*smoothstep(9.,18.,length(q.xy));
    c*=mix(.79,1.,smoothstep(.0,5.,height));
    float damage=(1.-smoothstep(.18,.59,integrity))*(.22+.41*smoothstep(-.8,1.,f));
    c*=1.-damage;
    c=mix(c,c*vec3(.22,.16,.13),burnt);
    if(m==13.||m==19.)c+=.045;
    if(site&&m==39.)c+=vec3(.114,.043,.006)*(1.-night);
    if(human)c*=.91+.19*smoothstep(10.,19.,q.z);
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
    float haze=.009+.011*smoothstep(0.,48.,height);
    c=mix(c,vec3(.819,.753,.694),haze*(1.-night));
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
        // A visible foundation does not imply a visible roof. Project
        // the fragment back onto the native shroud at the foot elevation.
        // Only constrain scenery, and never open a closed world cell.
        // Keep revealed faction buildings intact. Civilian scenery and
        // trees crossing the boundary still need per-fragment coverage.
        if((site&&(kind<70.||kind==78.))||aloft.x>30.)mask=1.;
        else if(kind>=70.&&height>0.){
            vec2 projected=cell-vec2(1.7320508*height/60.);
            float cover=texture2D(veil,(projected-vec2(.039))*veilRect.z).r;
            if(cover<.72){
                vec2 point=p*vec2(1.,.5)-vec2(0.,.8660254*(worldAnchor.z+height))
                    -mapScroll+(view-vec2(168.,32.))*.5;
                if(point.x>3.&&point.y>3.&&point.x<view.x-171.&&point.y<view.y-35.){
                    vec2 dx=vec2(3.,0.),dy=dx.yx;
                    float lit=.2*(nativeLight(point)+nativeLight(point-dx)+nativeLight(point+dx)
                               +nativeLight(point-dy)+nativeLight(point+dy));
                    cover=min(cover+.08*(lit-.5),.35+.46*lit);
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
    gl_FragData[1]=vec4(hitCode,visibility3,64./255.);
}
