// Small actors share the full rig and material IDs with surface.vert.
// Filter by material class at this scale. Subpixel procedural engraving and
// flake noise would shimmer when a hull spans only a few dozen pixels.
R"(#version 120
uniform vec3 paint, team, eye;
uniform float integrity, flash, variation;
uniform vec2 modelKey;
uniform vec4 drive;
uniform vec2 operation;
#ifdef TIDE_GROVE
uniform bool treeBatch;
uniform float biome;
varying vec3 treePick;
#endif
varying vec3 N, L, fieldPoint;
varying float mat, edge, buildCut, height;
float grain(vec3 p){
    p=fract(p*.1031);p+=dot(p,p.yxz+33.33);return fract((p.x+p.y)*p.z);
}
void main(){
    float rig=modelKey.x;
    bool crew=rig>=30.&&rig<43.;
    vec3 n=normalize(N);
    if(dot(n,eye)<0.)n=-n;
    vec3 sun=normalize(sunAxis);
    float key=sunVisibility(fieldPoint)*daylight(fieldPoint);
    float top=smoothstep(-.18,.87,n.z);
    float diffuse=max(0.,dot(n,sun));
    float spec=max(0.,dot(n,normalize(sun+eye)));
    float m=floor(mat+.5);
#ifdef TIDE_GROVE
    // Use the same branch-and-leaf perforations as the depth pass.
    {
        float holes=grain(floor(L*1.3));
        if(rig<82. && mat>25.5 && mat<27.5){
            if(drive.y>.0&&holes<.57*drive.y&&grain(floor(L*.57))<drive.y)discard;
            if(holes<.25&&grain(floor(L*.65))<.82)discard;
        }
        float exposure=(.38+.62*key)*(.34+.42*top+.46*diffuse);
        float tip=smoothstep(12.,41.,L.z);
        float variety=treeBatch?treePick.z:variation;
        vec3 leaf=mix(vec3(.33,.54,.186),vec3(.791,.726,.219),variety);
        if(biome==2.)leaf=mix(vec3(.08,.48,.24),vec3(.46,.78,.22),variety);
        if(biome==3.)leaf=rig<81.?vec3(.17,.48,.31):mix(vec3(.96,.34,.075),vec3(.91,.71,.13),variety);
        if(biome==5.)leaf=vec3(.19,.42,.43);
        if(biome==6.)leaf=mix(vec3(.34,.57,.12),vec3(.83,.59,.15),variety);
        vec3 c=mix(vec3(.073,.162,.086),leaf,clamp(exposure*(.41+.51*tip+.19*holes),0.,1.));
        if(m==26.)c*=vec3(.76,.88,.72);
        if(biome==5.)c=mix(c,vec3(.79,.89,.97)*(.71+.29*key),
                              smoothstep(.61,1.16,top+.25*holes+.13*tip));
        if(m==28.)c=vec3(.252,.158,.083)*(.38+exposure);
        c=diffuseBounce(c,fieldPoint,n,key);
        c=fieldLight(c,fieldPoint,n,key,0.);
        c+=combatLight(fieldPoint,n)*(.52+.74*c);
        gl_FragColor=vec4(airlight(c,fieldPoint),1.);
        return;
    }
#else
    bool marked=m==10.;
    bool rubber=m==5.||m==6.||m==23.;
    bool glass=m==12.||m==25.||m==45.;
    bool alloy=m==4.||m==8.||m==17.||m==44.||m==49.;
    vec3 c=paint;
    if(marked)c=team*1.14+.035;
    else if(crew&&m>=64.&&m<80.){
        vec3 cloth=m==64.?vec3(.321,.345,.243):m==65.?vec3(.53,.48,.36):
                   m==67.?vec3(.81,.784,.698):m==68.?vec3(.204,.188,.278):vec3(.27,.327,.353);
        c=mix(cloth,team,.56*smoothstep(8.,13.,L.z));
        if(m==75.||m==78.)c=vec3(.14,.13,.12);
    }
    else if(crew&&m>=80.&&m<83.)c=vec3(.831,.596,.47)*(1.-.17*(m-80.));
    else if(rubber)c=vec3(.117,.13,.14);
    else if(alloy)c=vec3(.48,.51,.54);
    else if(glass)c=mix(vec3(.054,.11,.147),vec3(.29,.54,.71),smoothstep(-.22,.8,reflect(-eye,n).z));
    else if(m==3.||m==7.)c*=.68;
    else if(m==2.)c*=1.18;
    else if(m==9.||m==35.)c=vec3(.079,.095,.103);
    else if(m==11.)c=vec3(.867,.844,.776);
    else if(m==14.)c=vec3(.83,.12,.065);
    else if(m==15.||m==18.)c=vec3(.86,.51,.13);
    else if(m==16.||m==21.)c=vec3(.34,.32,.24);
    else if(m==152.||m==153.)c=vec3(.31,.15,.47);
    else if(m==13.)c=vec3(1.51,1.35,.83);
    else if(m==19.)c=vec3(.21,.91,1.35);
    else c=mix(paint,team,.085);
    float base=.53+.27*top+.41*diffuse*key;
    c*=base*mix(vec3(.73,.81,.94),vec3(1.12,1.06,1.),key);
    c*=mix(.68,1.,smoothstep(.3,6.5,L.z));
    c+=key*vec3(1.,.94,.83)*((rubber?.01:glass?.72:alloy?.39:.115)*pow(spec,21.)+.038*edge);
    c*=.42+.58*smoothstep(.09,.76,integrity);
    if(integrity<0.)
        c=mix(vec3(.075,.081,.089),vec3(.31,.188,.119),.44*variation+.39*edge)*base;
    c=serviceBands(c,L,m,key*diffuse,top,integrity);
    c=diffuseBounce(c,fieldPoint,n,key);
    c=fieldLight(c,fieldPoint,n,key,1.);
    if(integrity>0.)c=fixture(c,L,m,variation,rig>=50.,marked,team,(1.-operation.y)*smoothstep(.05,.5,integrity),key*diffuse);
    c+=combatLight(fieldPoint,n)*(.52+.74*min(c,vec3(1.)));
    c+=vec3(1.,.69,.43)*flash;
    gl_FragColor=vec4(airlight(c,fieldPoint),1.);
#endif
})"
