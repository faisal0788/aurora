#version 120
uniform sampler2D earth,concrete,sun,veil,groundColor,surfaceFrame;
uniform vec3 veilRect;
uniform vec2 view;
uniform vec4 basis,climate;
uniform float clockTime;
varying vec3 world,info;
varying vec4 biome;
varying vec2 shade;
float hash(vec2 p){
    vec3 a=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
    a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
    vec2 f=fract(p);p=floor(p);f=f*f*(3.-2.*f);
    return mix(mix(hash(p),hash(p+vec2(1,0)),f.x),mix(hash(p+vec2(0,1)),hash(p+1.),f.x),f.y);
}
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
    vec3 sea=mix(vec3(.14,.52,.45),vec3(.047,.215,.262),smoothstep(.46,1.10,wet));
    sea+=vec3(.074,.139,.127)*(swell-.44);
    sea+=vec3(.38,.49,.55)*(.17*surface+.75*sky-.062);
    float glitter=pow(max(.0,dot(n,normalize(vec3(.13,-.26,.96)))),82.);
    sea+=glitter*glitter*vec3(.72,.69,.58)*(.12+.57*sky);
    sea+=.12*vec3(.85,.89,.91)*smoothstep(.86,1.24,surface)*swell;
    float wash=.45+.047*sin(t*1.75+edge*5.)+.062*(surface-.72);
    float foam=(1.-smoothstep(.0,.142,abs(wet-wash-.057)))*smoothstep(.21,1.07,surface);
    vec3 c=mix(sand*.69,sea,smoothstep(wash-.027,.77,wet));
    return c+foam*vec3(.68,.72,.69)+vec3(1.,.976,.89)*spark*.76;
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
void main(){
    vec2 p=world.xy,grid=vec2(p.x+p.y,p.y-p.x)*.7071068;
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    vec3 v=vec3(basis.y*basis.w,basis.x*basis.w,basis.z);
    if(dot(n,v)<0.)n=-n;
    vec3 light=normalize(vec3(1.30,-1.652,1.));
    float s=info.z;
    vec3 shadow=vec3(0.);
    if(climate.w>.5&&min(shade.x,shade.y)>0.&&max(shade.x,shade.y)<1.){
        shadow=texture2D(sun,shade).rgb;
        float shadeAmount=0.;
        for(int i=-2;i<=2;i++){
            vec2 stepUV=vec2(float(i)*.00052,float(i*i-2)*.00066);
            shadeAmount+=smoothstep(.0005,.009,texture2D(sun,shade+stepUV).r);
        }
        shadow.r=.2*shadeAmount;
    }
    float large=noise(p*.009),small=noise(p*.062),speck=noise(p*.32);
    float patch=.55*large+.30*small+.15*speck;
    float ragged=.32*(small-.5)+.18*(speck-.5);
    vec2 uv=p*.0043+.015*small;
    vec2 rot=mat2(.82,-.573,.573,.82)*uv;
    vec3 c;
    if(s<.5){
        vec3 grass=tile(uv,vec2(0))*.69+tile(rot*.57,vec2(0))*.31;
        vec3 sand=tile(rot,vec2(1,0));
        vec3 stone=tile(uv*1.4,vec2(0,1));
        grass*=vec3(.79,.92,.77)*(.58+.76*patch);
        grass=mix(grass,sand*.74,smoothstep(.62,.92,patch)*.81);
        c=mix(grass,stone*vec3(.73,.75,.64),smoothstep(.08,.93,biome.z+ragged));
        c=mix(c,sand*.90,smoothstep(.08,.86,biome.x+ragged));
        float road=smoothstep(.24,.78,biome.w+.58*ragged);
        if(road>.01){
            vec3 stone=texture2D(concrete,abs(fract(grid/153.)-.5)*.978+vec2(.507,.005)).rgb;
            float l=dot(stone,vec3(.27,.55,.18))-.42;
            vec3 asphalt=vec3(.250,.226,.200)*(.64+.48*patch+.25*speck+.7*l);
            asphalt+=.105*(1.-smoothstep(.014,.13,abs(biome.w-.61+.21*ragged)));
            asphalt*=1.-.12*smoothstep(.67,.98,noise(grid*vec2(.19,.012)));
            c=mix(c,asphalt,road);
        }
        vec2 tileId=vec2(p.x+p.y,p.y-p.x)/60.;
        vec2 tc=(tileId-veilRect.xy)*veilRect.z;
        vec4 sw=texture2D(groundColor,tc);
        if(sw.a>.01&&biome.y<.25){
            sw.rgb/=sw.a;
            float strength=smoothstep(.12,.85,sw.a);
            float warm=smoothstep(.049,.126,sw.r-sw.g)*smoothstep(.33,.59,sw.r);
            float warmStone=smoothstep(.225,.341,sw.r-sw.g)*(1.-smoothstep(.43,.62,sw.g));
            float snow=smoothstep(.64,.85,min(sw.b,sw.g));
            float lane=street(sw)*smoothstep(.15,.55,biome.w);
            vec2 paving=grid/vec2(11.,6.);
            paving.x+=.5*mod(floor(paving.y),2.);
            vec2 joint=abs(fract(paving)-.5);
            float grout=smoothstep(.42,.5,max(joint.x,joint.y));
            float age=.72+.22*large+.22*small+.20*speck;
            age+=.17*(hash(floor(paving))-.5)-.15*grout;
            vec3 mineral=vec3(.712,.616,.51);
            vec3 brick=vec3(.747,.358,.211);
            vec3 court=mix(mineral,brick,warmStone)*age;
            court+=.32*(stone-vec3(.45));
            vec3 dry=mix(sand*.96,court,max(warmStone,smoothstep(.018,.44,biome.z)));
            // Grass on this theater has a sunlit ochre cast. Retain
            // the cached local hue without flattening the blade detail.
            float meadow=smoothstep(.093,.172,sw.g-sw.b)*(1.-warm)*(1.-lane);
            float shadeLuma=dot(c,vec3(.27,.60,.13));
            vec3 blades=mix(c*vec3(1.22,1.18,1.),sw.rgb*(.65+1.31*shadeLuma),.51);
            c=mix(c,blades,meadow*strength);
            c=mix(c,dry,warm*strength);
            c=mix(c,vec3(.83,.866,.91)*(.8+.17*patch+.08*speck),snow*strength);
            // Paving, dirt, sand and rock take the original map's own colour
            // with fine surface grain added, so every patch the original
            // shows is present here in the same place.
            {
                float grainLuma=clamp(dot(stone,vec3(.27,.60,.13))/.40,.72,1.28);
                vec3 own=sw.rgb*grainLuma*(.86+.20*small+.10*speck);
                c=mix(c,own,strength*(1.-meadow)*.88);
            }
            if(lane>.05){
                vec3 asphalt=vec3(.232,.205,.18)*(.59+.45*small+.31*speck+.21*patch);
                vec2 at=vec2(shade.x,1.-shade.y);
                if(at.x>.0&&at.y>.0&&at.x*view.x<view.x-168.&&at.y*view.y<view.y-32.){
                    vec2 paint=roadInk(at);
                    float wear=.56+.30*speck;
                    vec3 pigment=mix(vec3(.67,.605,.531),vec3(.934,.686,.284),paint.y);
                    asphalt=mix(asphalt,pigment,wear*paint.x*smoothstep(.66,.98,lane));
                }
                c=mix(c,asphalt,lane*strength);
            }
        }
        float rockFace=smoothstep(.24,.56,info.y+.5*ragged);
        if(rockFace>.001){
            vec2 r=vec2((p.x+((abs(n.x-n.y)<.1)?-p.y:p.y))*.68,world.z);
            vec3 rock=tile(r*.008+noise(r*.024)*.074,vec2(0,1));
            float strata=.72+.34*noise(r*vec2(.05,.11));
            rock*=vec3(.93,.87,.78)*strata*(.74+.42*noise(r*vec2(.027,.13)));
            // Darken toward the foot and lift the lip so the break reads as height.
            rock*=.78+.3*smoothstep(.0,1.,fract(world.z/69.282+.02));
            c=mix(c,rock,rockFace);
        }
        float shore=biome.y+ragged*.48;
        if(shore>.22)c=mix(c,ocean(p,shore,small,sand),smoothstep(.22,.39,shore));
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
    c*=1.-.52*shadow.g;
    // Low warm sun: deep cool shadows, warm lit ground, slightly muted greens.
    c*=mix(vec3(1.06,1.0,.88),vec3(.36,.42,.54),shadow.r);
    {float l=dot(c,vec3(.27,.60,.13));c=mix(vec3(l),c,.78)*vec3(.95,1.,.93);c=mix(c,c*c*(3.-2.*c),.25);}
    c*=mix(vec3(1),vec3(.69,.76,.82),climate.y);
    c*=mix(vec3(1),vec3(1.19,.80,.57),smoothstep(0.,.51,climate.x));
    c*=mix(vec3(1),vec3(.203,.38,.70),smoothstep(.51,1.,climate.x));
    float cloud=noise(.0027*p+.009*clockTime)*.75+.25*large;
    c*=.84+.23*smoothstep(.28,.74,cloud);
    vec2 cell=vec2(p.x+p.y,p.y-p.x)/60.-veilRect.xy;
    // Match the host shroud sprite's lower edge (about one logical
    // pixel below its cell anchor). Geometry and visibility are unchanged.
    float mask=texture2D(veil,(cell-vec2(.039))*veilRect.z).r;
    float opened=texture2D(veil,(floor(cell)+.5)*veilRect.z).g;
    float age=clockTime>0.?smoothstep(0.,.39,clockTime-opened):1.;
    float drift=noise(p*.029+vec2(.054,-.028)*clockTime)-.5;
    // The host cell mask alone determines what geometry is revealed.
    // In the narrow fade band, bound the change to a fraction of one
    // cell. Five taps prevent isolated dark sprite pixels punching holes.
    float edgeMask=mask+.038*drift+.017*(large-.5);
    vec2 local=vec2(shade.x,1.-shade.y);
    if(mask>.29&&mask<.70&&local.x>0.&&local.y>0.&&
       local.x*view.x<view.x-168.&&local.y*view.y<view.y-32.){
        vec2 d=vec2(2./view.x,0.),e=vec2(0.,1.6/view.y);
        float visible=.2*(litSample(local)+litSample(local+d)+litSample(local-d)
            +litSample(local+e)+litSample(local-e));
        edgeMask+=.086*(visible-.5);
    }
    float edge=smoothstep(.26,.50,edgeMask);
    float opacity=edge*smoothstep(.015,.28,info.x);
    // Let bright facets catch light at the lit side of a partial cell.
    // The opacity stays zero wherever the terrain mask is closed.
    if(s>4.5)opacity=sqrt(opacity);
    // Unlit ground is built but never drawn, so nothing shows through the shroud.
    if(opacity<.004)discard;
    c=mix(vec3(.008,.014,.019),c,opacity);
    gl_FragData[0]=vec4(c,1.);
    // shade is the perspective-correct native projection of this exact
    // triangle. Encode two signed 14-bit coordinates in four UNORM bytes.
    vec2 native=floor(clamp(vec2(shade.x,1.-shade.y)*view+8192.,0.,16383.));
    gl_FragData[1]=vec4(mod(native,256.),floor(native/256.)+vec2(0.,128.))/255.;
}
