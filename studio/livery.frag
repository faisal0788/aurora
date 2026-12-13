#version 330
uniform sampler2DArray shadows;
uniform sampler3D grain;
uniform vec3 lamp[24], rightL[24],upL[24],paint,team,viewDir;
uniform int lights,style;
in vec3 point,normal,local;
in float material,edge;
out vec4 col;
float noiseAt(vec3 p){return texture(grain,p/64.).r;}
float fbm(vec3 p){
    return noiseAt(p)*.47+noiseAt(p*2.21)*.27+noiseAt(p*4.3)*.155+noiseAt(p*8.7)*.105;
}
float shade(int i,vec3 p,vec3 n){
    float slope=abs(dot(n,lamp[i]));
    vec3 a=p+n*(.059+.068*(1.-slope));
    vec2 xy=vec2(dot(a,rightL[i]),dot(a,upL[i]))/110.+.5;
    float z=.5-dot(a,lamp[i])/180.;
    float oc=texture(shadows,vec3(xy,i)).r;
    return smoothstep(-.0001,.00062,z-oc);
}
vec3 gloss(vec3 n,vec3 l,vec3 v,float rough,vec3 f0){
    vec3 h=normalize(l+v);
    float nv=clamp(dot(n,v),.001,1.), nl=clamp(dot(n,l),.0,1.);
    float nh=clamp(dot(n,h),.0,1.),vh=clamp(dot(v,h),.0,1.);
    float a=pow(rough,4.);
    float D=a/pow(nh*nh*(a-1.)+1.,2.);
    float k=(1.+rough)*(1.+rough)*.125;
    vec3 F=mix(f0,vec3(1.),pow(1.-vh,5.));
    return D*F*nl/(4.*(nv*(1.-k)+k)*(nl*(1.-k)+k)+.0001);
}
void main(){
    int id=int(material+.5);
    vec3 n=normalize(normal), V=normalize(viewDir);
    if(dot(n,V)<0.)n=-n;
    float ao=0.,count=.001,key=0.,rim=0.;
    for(int i=0;i<lights;i++){
        float c=dot(lamp[i],n);
        float oc=c>0.?shade(i,point,n):0.;
        if(i<4)key+=oc*.25;
        else if(i<6)rim+=oc*.5;
        else{ao+=max(c,.0)*oc;count+=max(c,.0);}
    }
    float sky=1.-ao/count;
    vec3 q=local;
    float fleck=noiseAt(q*9.71);
    float pits=noiseAt(q*27.1);
    float grainy=fbm(q*.88);
    float fine=fbm(q*6.42);
    float stain=fbm(q*vec3(.79,.75,.17));
    vec3 albedo=paint;
    float rough=.68,spec=.044;
    float burn=0.;
    if(id==0){
        float d=length(point.xy*vec2(.033,.057));
        float oval=length(vec2(max(0.,abs(point.x)-(style<4?15.:21.)),point.y)*vec2(.057,.063));
        float fade=exp(-max(0.,d-.14)*.44);
        vec3 back=mix(vec3(.095,.11,.127),vec3(.41,.447,.461),fade);
        back*=.87+.16*grainy+.09*fine+.052*pits;
        float aoFloor=smoothstep(.08,.6,sky);
        back*=(.38+.62*smoothstep(.22,1.76,oval))*(.88+.12*aoFloor);
        back*=1.-.13*(key+.29*rim)*exp(-.59*oval);
        col=vec4(back,1);return;
    }
    float camo=fbm(q*.184+vec3(.18,.29,.07)*grainy);
    float mask=1.-smoothstep(.445,.465,camo);
    float dune=smoothstep(.573,.599,camo);
    vec3 dust=vec3(.59,.518,.416);
    if(id==1||id==2||id==3||id==20){
        albedo=mix(paint,paint*vec3(.64,.687,.726),mask*.88);
        albedo=mix(albedo,paint*1.055+vec3(.097,.092,.068),dune*.84);
        if(id==2)albedo*=1.092;
        if(id==3)albedo*=.615;
        if(id==20)albedo*=.749;
    }else if(id==4){albedo=vec3(.48,.503,.53);rough=.36;spec=.24;}
    else if(id==5){albedo=vec3(.105,.107,.11);rough=.885;spec=.021;}
    else if(id==6){albedo=vec3(.171,.16,.147);rough=.62;spec=.078;}
    else if(id==7){albedo=mix(paint,vec3(.245,.253,.25),.67);rough=.51;spec=.076;}
    else if(id==8){albedo=vec3(.44,.426,.39);rough=.37;spec=.16;}
    else if(id==9){albedo=vec3(.049,.055,.06);rough=.85;spec=.014;}
    else if(id==10){albedo=mix(team,paint*.7,.23);rough=.636;}
    else if(id==11){albedo=vec3(.865,.829,.738);rough=.77;}
    else if(id==12){albedo=vec3(.061,.139,.15);spec=.106;rough=.18;}
    else if(id==13){albedo=vec3(.96,.894,.716);rough=.25;burn=.66;}
    else if(id==14){albedo=vec3(.663,.082,.043);rough=.24;burn=.088;}
    else if(id==15){albedo=vec3(.91,.497,.061);rough=.24;burn=.14;}
    else if(id==16){albedo=vec3(.32,.295,.228);rough=.89;spec=.021;}
    else if(id==17){albedo=vec3(.31,.314,.304);rough=.35;spec=.21;}
    else if(id==18){albedo=vec3(.71,.466,.161);rough=.58;}
    else if(id==19){albedo=vec3(.148,.789,.98);rough=.29;burn=.54;}
    else if(id==21){albedo=vec3(.288,.302,.234);rough=.87;spec=.015;}
    // Oxidation, rubbed metal edges, dust on the lower panels and rain streaks.
    float wear=edge*smoothstep(.34,.68,fine)*.91;
    float scratch=smoothstep(.679,.777,fbm(q*vec3(.7,10.,8.)))*.54;
    float chips=max(scratch,smoothstep(.747,.815,fine)*.88);
    if(id!=5&&id!=9&&id!=12&&id!=16&&id!=21){
        albedo=mix(albedo,vec3(.493,.473,.424),chips*.89);
        albedo=mix(albedo,vec3(.559,.536,.477),wear);
        spec+=.14*wear;rough-=.29*wear;
    }
    if(id!=12){
        float dirt=(1.-smoothstep(1.,11.,q.z+3.*grainy))*(.085+.48*grainy+.07*fleck);
        albedo=mix(albedo,dust,dirt*.78);
        albedo*=.95+.4*(grainy-.5)+.26*(fine-.5)+.20*(pits-.5)+.33*(stain-.5);
        albedo*=1.-.19*smoothstep(.59,.78,stain);
        rough=clamp(rough+(fine-.5)*.34,.22,.95);
    }
    vec3 refl=reflect(-V,n);
    vec3 base=pow(max(.001*vec3(1.),albedo),vec3(2.2));
    vec3 keyLight=vec3(1.27,1.16,.979)*(1.-.972*key);
    vec3 rimLight=vec3(.94,1.095,1.29)*(1.-.965*rim);
    float source=max(.0,dot(n,lamp[0])),back=max(.0,dot(n,lamp[4]));
    vec3 ambient=mix(vec3(.177,.148,.118),vec3(.391,.46,.534),n.z*.5+.5);
    vec3 c=base*(ambient*pow(sky,.89)+keyLight*source+rimLight*back+.041);
    c+=gloss(n,lamp[0],V,rough,vec3(spec))*keyLight;
    c+=gloss(n,lamp[4],V,rough,vec3(spec))*rimLight;
    float f=pow(1.-clamp(dot(V,n),0.,1.),4.);
    c+=mix(vec3(.058,.064,.069),vec3(.43,.502,.65),smoothstep(.02,.19,refl.z))*(spec*.46+.107*f)*sky;
    if(id==12){
        c+=vec3(.089,.205,.252)*(.13+.43*smoothstep(.29,.88,refl.z)+.21*smoothstep(.48,.61,fbm(q*.27))+.22*fract(q.z*.158))*sky;
    }
    c+=base*burn;
    c*=mix(.72,1.,smoothstep(0.,3.4,point.z));
    c*=.737;
    c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);
    col=vec4(pow(max(vec3(0.),c),vec3(.475)),1.);
}
