// Original authored Aurora meshes. Include after world.hpp. Geometry only.
// The runtime supplies the team remap, motion and facing from the native scene.
#pragma once
#include <cstring>
namespace soviet {
constexpr int DARK=48, COAL=42, ALLOY=44, PEWTER=41, OCHRE=40;
struct Joint {
    int old; V pin;
    explicit Joint(int part,V center={}):old(m.part),pin(m.joint){m.part=part;m.joint=center;}
    ~Joint(){m.part=old;m.joint=pin;}
};
// Small fittings use four corners. Reserve the bevelled geometry for outlines.
inline void plate(V p,double l,double w,double h,int mat,V x=X,V y=Y){
    V a=x*(l*.5),b=y*(w*.5),u=x.cross(y)*(h*.5);
    Ring lo={p-a-b-u,p+a-b-u,p+a+b-u,p-a+b-u};
    Ring hi={p-a-b+u,p+a-b+u,p+a+b+u,p-a+b+u};
    shape({lo,hi},mat);
}
inline void strip(V a,V b,V across,double w,double h,int mat){
    plate((a+b)*.5,(b-a).len(),w,h,mat,(b-a).unit(),across);
}
inline void line(V a,V b,double r,int mat,int facets=6){
    rod(a,b,r,mat,facets,-1,0);
}
inline void tube(V a,V axis,double length,double r,int mat,double last=-1,int slices=14){
    rod(a,a+axis*length,r,mat,slices,last,0);
}
inline void wheel(V p,double sign,double r,double width,bool tire=false){
    Joint group(11,{p.x,p.z,r});
    V side=Y*sign;
    double band=width/2;
    int seg=tire?18:12;
    tube(p-side*band,side,width,r,RUBBER,-1,seg);
    V cap=p+side*band;
    tube(cap-side*.05,side,.18,.79*r,LINK,-1,seg);
    tube(cap+side*.12,side,.116,.67*r,HUB,-1,seg);
    tube(cap+side*.21,side,.167,.29*r,STEEL,-1,9);
    if(tire){
        tube(cap+side*.36,side,.19,.223*r,HUB,-1,12);
        tube(cap+side*.54,side,.16,.135*r,PEWTER,-1,8);
        for(int i=0;i<9;i++){
            double a=TAU*i/9.;
            V q=cap+(X*cos(a)+Z*sin(a))*(.322*r);
            line(q+side*.194,q+side*.312,.111,STEEL,5);
        }
    }
    for(int j=0;j<6;j++){
        double a=TAU*j/6.;
        V dir=X*cos(a)+Z*sin(a);
        V hole=cap+dir*(r*.47)+side*.22;
        line(hole,hole+side*.064,.112*r,GRILLE,6);
        if(tire){
            V inset=hole+dir*(r*.219);
            line(inset-side*.126,inset+side*.043,.101,PEWTER);
        }
    }
    if(tire)for(int j=0;j<24;j++){
        double a=TAU*j/24.;
        V dir=X*cos(a)+Z*sin(a),u=X*sin(a)-Z*cos(a);
        for(double k:sides){
            V t=u*.961+Y*(.276*k);
            V n=Y*.961-u*(.276*k);
            plate(p+dir*r+Y*(k*width*.234),.167*r,width*.52,.33,LINK,t,n);
        }
    }
}
// Two straight belt runs joined by faceted return arcs. Continuous black
// underlay prevents light leaks while the animation moves individual shoes.
inline void tread(double center,double length,double y,double width,int wheels,double radius=3.25){
    double s=y<0?-1.:1.,a=length*.5-radius,half=width*.5;
    double height=radius+.34;
    auto edge=[&](double x){return V{x+center,y,height};};
    V fore=edge(a),aft=edge(-a);
    double twice=2*a,total=4*a+TAU*radius;
    auto curve=[&](double t){
        if(t<twice)return pair<V,V>{aft+X*t-Z*radius,X};
        t-=twice;
        if(t<TAU*.5*radius){
            double ang=t/radius-TAU*.25;
            return pair<V,V>{fore+(X*cos(ang)+Z*sin(ang))*radius,Z*cos(ang)-X*sin(ang)};
        }
        t-=TAU*.5*radius;
        if(t<twice)return pair<V,V>{fore-X*t+Z*radius,X*-1.};
        double ang=(t-twice)/radius+TAU*.25;
        return pair<V,V>{aft+(X*cos(ang)+Z*sin(ang))*radius,Z*cos(ang)-X*sin(ang)};
    };
    plate({center,y,height},twice,width-.46,radius*1.95,GRILLE);
    for(auto c:{fore,aft})tube(c-Y*(half-.23),Y,width-.46,radius*.98,GRILLE,-1,14);
    int count=int(round(total/1.47));
    double pitch=total/count;
    for(int i=0;i<count;i++){
        auto [p,t]=curve(pitch*(i+.5));
        Joint group(12,{t.x,t.z,pitch});
        plate(p,pitch*.994,width,.49,LINK,t,Y);
        plate(p-t.cross(Y)*.291,pitch*.55,width*.89,.15,RUBBER,t,Y);
        plate(p+t.cross(Y)*.05+Y*(s*half),pitch*.65,.15,.43,HUB,t,Y);
        line(p+Y*(s*half),p+Y*(s*(half+.137)),.118,STEEL,5);
    }
    double gap=twice/double(wheels-1);
    for(int j=0;j<wheels;j++){
        double x=center-a+j*gap;
        const bool end=j==0||j+1==wheels;
        double r=min(end?radius*.72:radius*.815,gap*.48);
        double z=end?height+.08:r+.66;
        wheel({x,y+s*.38,z},s,r,width-.80);
    }
    double top=2*radius+.82;
    box({center,y,top},length-2.2,width+.94,.46,SHADE,.48,.14);
    plate({center,y+s*(half+.39),top-.34},length-2.65,.21,.74,HUB);
    for(double side:sides){
        V a={center+side*(length*.5-1.22),y,top};
        V b=a+V{side*2.04,0,-2.55};
        strip(a,b,Y,width+.94,.43,PANEL);
        plate(a,.26,width+.94,.41,STEEL);
    }
    for(int i=1;i<4;i++){
        double u=center+(length-3.)*(i/4.-.5);
        plate({u,y,top+.245},.085,width+.55,.027,GRILLE);
        for(double k:sides)line({u+.34,y+k*width*.4,top+.15},{u+.34,y+k*width*.4,top+.33},.13,STEEL);
    }
}
inline void canister(V center,double length,double radius,int mat=TEAM){
    V a=center-X*(length*.5);
    tube(a,X,length,radius,SHADE);
    tube(a+X*(length*.25),X,length*.5,radius+.025,mat);
    for(double s:sides){
        V q=center+X*(s*length*.5),out=X*s;
        tube(q-out*.25,out,.34,radius*1.035,HUB);
        tube(q+out*.05,out,.11,radius*.72,LINK);
        tube(q+out*.13,out,.13,radius*.31,STEEL,-1,8);
    }
}
inline void straps(V pos,double l,double w,double h){
    box(pos,l,w,h,CANVAS,.23,.12);
    for(double s:sides){
        plate(pos+X*(.29*l*s),.28,w+.14,h+.15,STEEL);
        plate(pos+Y*(w*.501*s),l-.2,.13,.11,HUB);
    }
}
inline void aperture(V p,V u,double r){
    tube(p,u,.24,r,STEEL);
    tube(p+u*.23,u,.045,r*.81,GRILLE);
}
inline void stack(V pos,double scale){
    V t=(Z-X*.53).unit();
    tube(pos,t,5.6*scale,1.08*scale,HUB,.71*scale);
    for(int i=0;i<3;i++)tube(pos+t*((1.1+i*1.52)*scale),t,.43*scale,(1.17-i*.126)*scale,STEEL);
    tube(pos+t*(5.45*scale),t,2.25*scale,.68*scale,HUB);
    aperture(pos+t*(7.69*scale),t,.704*scale);
}
inline void lampPair(V p,double span){
    for(double s:sides){
        V q=p+Y*(span*s);
        box(q,1.8,2.67,1.43,HUB,.27,.13);
        for(double k:sides)plate(q+X*.927+Y*(k*.515),.108,.88,.78,LIGHT);
    }
}
inline void hoop(V p,double r,double wire,V a,V b,int mat){
    V prev=p+a*r;
    for(int j=1;j<=8;j++){
        V q=p+(a*cos(TAU*j/8)+b*sin(TAU*j/8))*r;
        line(prev,q,wire,mat,5);prev=q;
    }
}
inline void bow(V p,V from,V to,double w,int mat=HUB){
    line(p,from,w,mat);line(from,to,w,mat);
}
inline void vents(V p,double l,double w,int count){
    plate(p,l,w,.22,GRILLE);
    for(int i=0;i<count;i++)plate(p+Z*.165+X*(l*((i+.5)/count-.5)),l*.43/count,w-.21,.135,HUB);
}
inline void badge(V p,V down,V across,double scale){
    // Project the same remappable painted crest across both sides of the
    // sloped hood. The crescent and hammer are separate thin ink shapes.
    auto pt=[&](double x,double y){return p+(across*x+down*y)*scale;};
    auto paint=[&](V a,V b,V c){face(a,b,c,TEAM);};
    for(int j=0;j<18;j++){
        const double t=-1.36+j*.217,u=t+.217;
        auto outer=[&](double a){return pt(4.96*cos(a),4.65*sin(a)-.13);};
        auto inner=[&](double a){return pt(.18+3.83*cos(a),3.65*sin(a)-.81);};
        paint(outer(t),inner(t),outer(u));
        paint(outer(u),inner(t),inner(u));
    }
    auto stroke=[&](double x,double y,double a,double b,double width){
        V u=pt(x,y),v=pt(a,b);
        V side=down.cross(across).cross(v-u).unit()*(width*scale*.5);
        paint(u+side,u-side,v-side);paint(v-side,v+side,u+side);
    };
    stroke(-2.75,-2.46,3.64,4.41,1.12);
    stroke(-4.04,-1.04,-1.13,-4.20,1.83);
    stroke(-2.9,2.24,-4.22,4.74,.76);
    m.finish();
}
inline void apocalypse(){
    const double y=13.06;
    block(.1,0,5.1,53.9,22.9,6.1,SHADE,2.4,.33);
    for(double s:sides){
        tread(16.58,24.9,y*s,6.6,5,3.0);
        tread(-13.93,32.96,y*s,6.6,6,3.26);
        V p={0,s*y,6};
        plate(p,8.75,5.2,1.39,GRILLE);
        for(double k:sides)line(p+V{2,k*1.3,0},p+V{-4,k*1.3,0},.38,STEEL);
        straps({18.91,y*s,7.66},6.18,5.16,.92);
        for(int j=0;j<3;j++){
            V o={-11.8-j*6.55,14.35*s,9.93};
            canister(o,5.87,1.60);
            for(double a:sides)tube(o+X*(a*1.24),X,.336,1.692,HUB);
        }
        for(int j=0;j<3;j++){
            double x=9.68+5.67*j;
            plate({x,s*16.82,6.67},4.54,.19,.88,HUB);
            plate({x,s*16.91,6.67},2.6,.076,.39,LINK);
        }
        for(double k:sides)plate({-11.8+k*1.28,s*14.34,8.43},.43,3.22,.57,LINK);
    }
    shape({rect({.3,0,6.87},56.3,23.68,2.),rect({.2,0,8.1},58.62,24.05,1.63),
            rect({-5.07,0,12.54},44.7,20.45,1.15),rect({-5.04,0,12.83},44.05,19.9,.98)},HULL,false,.36);
    plate({-5.,0,12.86},43.5,19.51,.14,PANEL);
    V slope=V{12.55,0,-4.45}.unit();
    V normal=slope.cross(Y);
    V hood={23.18,0,10.49};
    box(hood,13.63,21.54,.39,PANEL,.93,.08,slope);
    badge(hood+normal*.227,slope,Y,1.19);
    box(hood+normal*.48-slope*1.06,1.51,3.75,.68,LINK,.25,.09,slope);
    plate(hood+normal*.58-slope*.29,.10,3.1,.27,WINDOW,slope);
    for(double s:sides){
        for(int j=0;j<18;j++){
            V q={-23+j*2.72,s*10.86,11.64};
            line(q-Y*(s*.46),q+Y*(s*.022),.099,HUB);
        }
        plate({-5.7,s*11.54,9.77},37.4,.29,.114,HUB);
        for(int j=0;j<6;j++){
            double x=-6.44+4.13*j;
            V n={0,s*.932,.361};
            V t={0,-s*.361,.932};
            V o={x,s*11.04,10.37};
            plate(o,4.006,2.93,.22,HULL,X,t);
            for(double a:sides)line(o+X*(1.78*a),o+X*(1.78*a)+n*.23,.131,HUB);
        }
        straps({-8.72,s*11.4,11.63},4.13,1.72,3.31);
        V a={25.83,9.51*s,9.63};
        bow(a,a+V{1.51,.69*s,-1.24},a+V{-.87,1.54*s,-1.17},.19,STEEL);
    }
    // Chained blade with a pale lip and a narrow spine.
    V edge={38.92,0,2.59},root={30.1,0,4.47};
    strip(root,edge,Y,21.4,.42,ALLOY);
    strip(edge,edge+V{1.48,0,-.49},Y,21.42,.25,PEWTER);
    for(double s:sides){
        strip(edge+Y*(10.71*s),root+Y*(10.71*s),Y,.24,.91,STEEL);
        V p={28.63,8.62*s,6.29};
        strip(p,edge+Y*(8.62*s)+Z*.32,Y,.57,.35,STEEL);
        strip(p,edge+Y*(8.62*s)+Z*.69,Y,.39,.19,HUB);
        for(int j=0;j<11;j++){
            double u=j/10.;
            V k=p+V{8.60*u,.61*s*sin(3.141593*u),-2.74*u-3.49*sin(3.141593*u)};
            V t=V{8.60,0,-2.74-10.96*cos(3.141593*u)}.unit();
            V b=(j&1)?Y:t.cross(Y);
            Joint links(20,p);
            hoop(k,.635,.107,t,b,DARK);
        }
    }
    strip({27,0,6.6},edge,Y,1.37,.38,HUB);
    for(double s:sides)strip({27,7.4*s,5.57},root+Y*(7.4*s),Y,1.71,.37,HUB);
    // Individually stepped fins leave deep shadow lines in the rear profile.
    block(-22.8,0,12.0,14.64,23.5,7.93,SHADE,1.6,.38);
    for(double s:sides){
        for(int j=0;j<2;j++){
            double v=(j?4.44:9.48)*s;
            box({-23.61,v,15.27},15.16,3.34,3.03,HULL,.38,.23);
            vents({-24.56,v,16.91},10.41,2.67,7);
            plate({-17.58,v,16.84},1.89,2.68,.18,ALLOY);
            stack({-29.28,v,15.26},1.);
        }
        box({-30.05,8.93*s,10.84},1.08,4.67,4.24,TEAM,.34,.23);
        plate({-30.63,8.93*s,11.87},.15,3.67,.52,RED);
        for(int j=0;j<5;j++)plate({-30.22,3.23*s,8.64+j*1.06},1.17,5.85,.53,LINK);
        line({-30.32,3.8*s,7.83},{-31,3.8*s,6.85},.34,STEEL);
        hoop({-31,3.8*s,6.09},.73,.149,Y,Z,HUB);
    }
    disk(-23.33,0,16.27,2.81,.73,HUB,20);
    disk(-23.33,0,16.68,2.42,.19,STEEL,20);
    for(int j=-3;j<4;j++)plate({-23.33+j*.54,0,16.83},.18,4.1-.24*abs(j),.1,SHADE);
    Joint head(1);
    disk(0,0,13.04,9.27,.84,GRILLE,32);
    shape({rect({.04,0,13.43},25.32,17.96,3.51),rect({.12,0,14.22},26.83,19.38,3.93),
           rect({.11,0,18.56},25.59,18.81,3.75),rect({.15,0,19.26},24.14,17.69,3.14)},TEAM,false,.25);
    box({-.4,0,13.69},26.59,19.17,.63,LINK,4.03,.17);
    box({-.7,0,19.46},25.91,18.72,.99,SHADE,3.55,.22);
    box({-1.1,0,20.11},25.61,18.22,.54,HULL,3.07,.19);
    plate({-1.2,-2.63,20.408},24.96,.13,.064,LINK);
    // A flat, remappable star and a raised perimeter seam on graphite.
    V crest={3.84,1.84,20.464};
    auto ray=[&](int i){
        double t=TAU*i/10.;
        return crest+(X*cos(t)+Y*sin(t))*(i%2?1.74:4.63);
    };
    for(int i=0;i<10;i++)face(crest,ray(i),ray(i+1),TEAM);
    m.finish();
    for(double s:sides){
        plate({-1.,s*8.24,20.43},18.91,.17,.13,LINK);
        for(int j=0;j<7;j++)disk(-9.4+j*2.82,s*8.62,20.44,.15,.18,STEEL,6);
    }
    vents({-7.28,-5.37,20.49},6.55,3.92,7);
    hatch({-6.55,3.57,20.39},2.43,HULL);
    lampPair({11.84,0,18.78},6.79);
    for(double s:sides){
        V a={0,s*3.82,16.46};
        tube(a+X*11.72,X,4.9,2.84,LINK,2.73,20);
        tube(a+X*16.56,X,1.15,2.99,HUB,2.73,20);
        tube(a+X*17.62,X,1.48,2.77,STEEL,2.17,20);
        tube(a+X*18.96,X,9.27,2.23,HULL,1.69,20);
        tube(a+X*28.13,X,19.34,1.72,HUB,1.38,20);
        tube(a+X*47.4,X,2.64,1.53,HULL,1.55,20);
        aperture(a+X*50.01,X,1.58);
        plate({4.35,s*9.65,15.11},7.3,.55,.64,LINK);
        plate({4.24,s*9.46,17.06},6.28,.53,.73,HUB);
        for(double k:sides)tube({4.21+2.48*k,9.73*s,17.06},Y*s,.16,.156,STEEL,-1,6);
        box({5.7,8.37*s,19.57},3.51,1.8,.61,HUB,.21);
        V base={-3.31,10.23*s,16.47};
        V t=V{.745,.22*s,.81}.unit(),right=Z.cross(t).unit(),up=t.cross(right);
        box(base,8.76,2.04,4.82,HUB,.46,.17);
        plate(base+Y*(s*1.036),6.35,.27,2.08,TEAM);
        for(int i=0;i<7;i++){
            V p=base;
            if(i)p=p+(right*cos(i*TAU/6.)+up*sin(i*TAU/6.))*1.57;
            tube(p,t,6.31,.83,HUB,.768,10);
            tube(p+t*6.26,t,.47,.78,STEEL,-1,10);
            tube(p+t*6.728,t,.05,.59,GRILLE,-1,10);
        }
        for(double k:sides){
            V p={9.49,8.13*s,15.88+k*.71};
            tube(p,X,1.47,.38,HUB,-1,8);
            tube(p+X*1.44,X,.08,.31,GRILLE,-1,8);
        }
    }
    Joint antenna(23,{-9.76,-4.07,20.44});
    whip({-9.76,-4.07,20.44},6.13);
}
// Raised shoulders, blue-black glass and paired red side bands identify
// the Rhino even at the standard camera. Keep pods and gear off the roofline.
inline void rhino(){
    for(double s:sides){
        tread(0,54.2,s*11.26,5.63,9);
        canister({-15.91,s*11.49,10.13},14.58,1.89);
        for(double x:{-21.,-11.}){
            tube({x,11.49*s,10.13},X,.65,2.,LINK);
            plate({x,11.49*s,8.04},.88,4.13,.47,STEEL);
        }
        straps({5.38,11.5*s,8.63},7.34,4.22,1.71);
        for(int j=0;j<3;j++)plate({14.45+j*3.13,s*11.87,7.64},2.99,4.92,.24,HUB);
        hoop({26.41,s*7.26,4.87},1.03,.204,Z,Y,HUB);
    }
    block(0,0,5.34,51.62,19.88,6.17,SHADE,3.21,.42);
    shape({rect({-.3,0,7.1},52.7,20.03,1.68),rect({-.75,0,9.11},51.07,19.64,1.37),
          rect({-4.73,0,12.24},40.11,18.88,1.05)},HULL,false,.36);
    V slope=V{9.46,0,-3.11}.unit();
    for(double s:sides){
        V p={19.9,s*4.88,10.67};
        box(p,10.08,9.31,.39,PANEL,.34,.08,slope);
        V side=slope.cross(Y);
        for(double k:sides)for(int j=0;j<5;j++){
            V q=p+slope*(j*2.03-4.11)+Y*(k*4.07)+side*.18;
            line(q,q+side*.15,.117,STEEL);
        }
        box({16.76,s*8.04,12.01},3.31,1.1,.83,HUB,.31);
        vents({-20.74,4.48*s,12.45},6.56,7.99,6);
        box({-23.77,s*6.86,13.87},4.36,4.17,2.89,PANEL,.5);
        line({-25.82,6.83*s,13.37},{-26.13,6.83*s,13.37},.71,RED);
    }
    lampPair({23.91,0,9.97},7.27);
    Joint dome(1);
    disk(-.9,0,12.72,10.13,.87,LINK,32);
    auto ring=[](double z,double a,double b,double x){
        Ring path;
        for(int i=0;i<28;i++){
            double t=i*TAU/28;
            path.push_back({x+a*cos(t),b*sin(t),z});
        }
        return path;
    };
    shape({ring(12.76,12.43,10.14,-1.48),ring(13.68,13.75,10.97,-1.74),
           ring(16.86,12.43,10.02,-2.38),ring(18.54,10.32,8.7,-2.69),
           ring(19.32,7.21,6.94,-3.04)},HULL,true);
    for(double s:sides)for(int j=0;j<6;j++){
        double a=.496+j*.332;
        V n={cos(a),s*sin(a),0},right={-sin(a),s*cos(a),0},out=n*.918+Z*.397;
        V p={-2.06+n.x*13.28,10.81*n.y,15.22};
        box(p,3.41+.77*sin(a),.89,3.16,j<4?TEAM:PANEL,.17,.1,right,out);
        for(double k:sides)line(p+out*.39+right*(1.37*k),p+out*.57+right*(1.37*k),.146,HUB);
    }
    disk(-3.04,0,19.22,6.89,.41,PANEL,28);
    hatch({-3.96,1.56,19.56},3.77,HULL);
    box({-13.46,0,16.26},5.67,11.78,4.12,HULL,.37,.17);
    plate({-13.46,0,18.31},5.8,11.89,.39,PANEL);
    for(double s:sides){
        plate({-13.46,s*4.02,18.57},5.94,.34,.18,HUB);
        plate({-16.38,s*4.02,16.43},.33,.36,4.42,HUB);
        plate({-16.57,s*4.02,16.65},.23,.91,.63,STEEL);
        box({-8.57,6.51*s,18.33},3.81,2.78,1.21,HUB,.48,.17);
        plate({-8.57,6.51*s,18.99},3.1,2.01,.19,PANEL);
    }
    block(9.41,0,15.03,5.25,7.21,5.23,SHADE,.92,.34);
    tube({11.96,0,15.15},X,3.93,2.74,HUB,2.39,22);
    tube({15.63,0,15.15},X,1.19,2.52,STEEL,2.11,20);
    tube({16.78,0,15.15},X,18.89,1.96,HULL,1.22,20);
    tube({35.41,0,15.15},X,4.39,1.55,HUB,1.41,20);
    aperture({39.76,0,15.15},X,1.43);
    for(double s:sides)for(int i=0;i<3;i++)
        plate({36.41+.76*i,s*1.48,15.17},.41,.082,.76,GRILLE);
    Joint spring(23,{-9.,-5.91,18.17});
    whip({-9.,-5.91,18.17},5.86);
}
inline void railSide(double a,double b,double side,double z,double h,int posts){
    for(int i=0;i<=posts;i++){
        double x=a+(b-a)*i/posts;
        line({x,side,z},{x,side,z+h},.13,HUB);
    }
    for(double f:{.49,1.})line({a,side,z+f*h},{b,side,z+f*h},.119,HUB);
}
inline void tesla(){
    block(0,0,5.26,43.71,17.29,6.38,SHADE,2.);
    for(double s:sides){
        tread(0,46.54,9.86*s,5.04,8,3.14);
        railSide(-19.22,12.14,12.34*s,7.68,4.24,6);
        box({-8.38,10.14*s,10.37},7.52,4.29,5.11,HULL,.41,.28);
        for(double k:sides)plate({-8.38+2.17*k,10.14*s,10.37},.45,4.48,5.21,STEEL);
        box({-16.06,10.14*s,10.3},5.61,4.39,4.96,TEAM,.3);
        V p={9.91,7.12*s,12.31};
        line(p,p+Z*6.93,.72,HUB,10);
        for(int k=0;k<5;k++)disk(p.x,p.y,13.32+k*1.11,1.47,.47,BRONZE,12);
        disk(p.x,p.y,19.28,1.18,.83,STEEL,12);
        V upper={-4,8.04*s,18.12};
        tube(upper,Z,6.29,.76,HUB);
        for(int k=0;k<5;k++)disk(upper.x,upper.y,18.92+1.04*k,1.38,.42,BRONZE,12);
        bow(upper+Z*6.03,upper+Z*7.66,upper+Z*7.66-Y*(4.84*s),.45,HUB);
    }
    shape({rect({-.48,0,7.01},43.44,16.22,2.),rect({-2.83,0,11.78},35.12,15.71,1.06),
           rect({-3.97,0,13.18},32.78,14.74,.84)},HULL);
    box({17.7,0,9.87},8.84,14.47,.66,HULL,.73,.16,V{.805,0,-.594},Y);
    box({17.7,0,10.18},2.72,14.42,.48,TEAM,.44,.1,V{.805,0,-.594},Y);
    vents({8.68,0,13.24},6.03,7.23,7);
    lampPair({20.59,0,9.21},7.91);
    disk(-4.,0,13.67,7.34,1.15,LINK,26);
    disk(-4.,0,16.84,5.77,6.54,HUB,24);
    for(int j=0;j<4;j++){
        disk(-4.,0,14.98+1.56*j,7.39-j*.26,.89,BRONZE,28);
        disk(-4.,0,15.36+1.56*j,7.43-j*.26,.15,STEEL,28);
    }
    disk(-4.,0,20.36,6.5,1.1,LINK,28);
    oval({-4,0,21.86},{5.75,5.75,5.75},WINDOW,24);
    // Fine integrated light strips keep the energy color localized.
    for(int j=0;j<5;j++){
        V a=X*cos(TAU*j/5.)+Y*sin(TAU*j/5.);
        V right=Z.cross(a);
        V last={};
        for(int k=0;k<=8;k++){
            double t=.019+k*.182;
            double phase=j*2.66+k*1.87;
            V p=V{-4.,0,21.86}+(a*cos(t)+Z*sin(t))*5.75+right*(sin(phase)*.31);
            if(k)line(last,p,.167,SIGNAL,5);
            last=p;
        }
    }
    for(int j=0;j<4;j++){
        double a=j*TAU/4+.78;
        V side=X*cos(a)+Y*sin(a);
        V p={-4,0,21.86};
        arc(p,side,Z,5.85,-.15,1.34,.106,STEEL,9);
    }
    disk(-4.,0,27.61,1.54,.49,HUB,16);
    disk(-4.,0,27.96,.87,.34,SIGNAL,16);
}
// Modular utility chassis. Wheel centres, tread and deck sit in one
// coordinate frame, without rescaling the fitted cab after animation.
inline void rolling(double length,double width,double r,std::initializer_list<double> axes){
    double y=width*.5;
    box({0,0,r+1.63},length-2.47,width-6.28,4.83,SHADE,.86,.28);
    for(double x:axes){
        line({x,-y,r},{x,y,r},.84,LINK,10);
        for(double s:sides){
            wheel({x,s*(y-1.87),r+.24},s,r,4.02,true);
            plate({x,s*(y-1.87),2*r+.84},r*2.04,5.1,.46,HUB);
            for(double a:sides){
                V p={x+a*r,s*(y-1.87),2*r+.84};
                strip(p,p+V{a*.96,0,-1.34},Y,5.1,.41,HUB);
            }
        }
    }
    double tail=-length*.5;
    box({tail,0,6.37},1.13,width,1.98,HUB,.31,.09);
    for(double s:sides){
        plate({tail-.62,s*(y-3.1),6.46},.21,3.19,1.03,RED);
        plate({tail+.13,s*(y-1.9),3.48},.37,4.61,4.66,RUBBER);
    }
}
inline void steps(V p,double s,double h,double w,int frames,int mat=HUB){
    for(double k:sides)line(p+X*(k*w*.5),p+V{k*w*.5,0,h},.19,mat);
    for(int j=0;j<=frames;j++)
        plate(p+Z*(h*j/frames)+Y*(s*.11),w,.76,.27,mat);
}
// Broad planar door patches read through fog and under changing sunlight.
inline void cabOver(double x,double low,double width,double h,int mat,int panes,bool snout=false){
    double top=low+h,front=x+6.66,mid=low+h*.494;
    block(x,0,low+h*.233,13.51,width,h*.484,mat,.77,.23);
    shape({rect({x,0,mid-.34},13.39,width,.81),rect({x-.94,0,top-.44},11.23,width-1.19,.52)},SHADE);
    box({x-.82,0,top-.05},12.06,width+.16,.82,mat,.91,.23);
    box({x-.87,0,top+.37},10.2,width-2,.28,PANEL,.64);
    for(double k:sides){
        plate({x-.83,k*(width*.5-1.6),top+.61},9.47,.36,.23,HUB);
        for(int j=0;j<4;j++)line({x-4.58+2.6*j,k*(width*.5-1.6),top+.63},
                               {x-4.58+2.6*j,k*(width*.5-1.6),top+.81},.104,STEEL);
    }
    box({x-1.16,-.38,top+.63},5.49,7.28,.26,SHADE,.38,.12);
    box({x-1.16,-.38,top+.81},5.18,6.98,.19,HULL,.38,.08);
    for(double k:sides)plate({x-3.72,-.38+k*1.77,top+.96},.77,1.21,.23,HUB);
    V rise=V{-2.,0,h*.52}.unit(),out=Y.cross(rise);
    double px=(width-2.04)/panes;
    for(int j=0;j<panes;j++){
        V p={front-.91,(j-(panes-1)*.5)*px,(mid+top)*.5};
        box(p,px-.13,.465*h,.57,HUB,.19,.055,Y,rise);
        box(p+out*.31,px-.79,.402*h,.31,WINDOW,.12,.043,Y,rise);
        V hinge=p+out*.58-rise*(h*.184);
        line(hinge-Y*(px*.33),hinge+rise*(h*.22)-Y*(px*.11),.087,LINK);
        line(hinge+rise*(h*.22)-Y*(px*.29),hinge+rise*(h*.22)+Y*(px*.22),.081,LINK);
    }
    double side=width*.5;
    for(double s:sides){
        V glass={x-.91,s*(side-.21),mid+h*.212};
        plate(glass,9.18,.419*h,.65,HUB,X,Z);
        box(glass+Y*(.23*s),8.83,.32*h,.37,WINDOW,.19,.04,X,Z);
        plate(glass+Y*(.51*s)-X*1.1,.28,.31,.387*h,LINK);
        box({x-.81,s*side,low+.242*h},9.89,.36,h*.434,TEAM,.085);
        plate({x-.81,s*(side+.21),low+.078*h},9.78,.15,.16,HUB);
        plate({x-.81,s*(side+.21),low+.43*h},9.78,.15,.21,LINK);
        for(double k:sides){
            V hinge={x+.87+2.53*k,s*(side+.23),low+.441*h};
            tube(hinge-X*.46,X,.92,.119,STEEL,-1,7);
            V stud={x-.81+4.01*k,s*(side+.16),low+.12*h};
            tube(stud,Y*s,.16,.128,LINK,-1,6);
        }
        plate({x-2.89,s*(side+.22),low+.356*h},1.87,.29,.28,HUB);
        line({x-3.82,s*(side+.21),low+.344*h},{x-3.82,s*(side+.44),low+.344*h},.145,STEEL);
        V mirror=glass+X*4.22+Z*(h*.156);
        V arm=mirror+Y*(s*2.66);
        bow(mirror,arm,arm-Z*3.11,.113,HUB);
        box(arm-Z*1.66,.61,1.54,2.21,HUB,.19);
        plate(arm-Z*1.66-X*.326,.14,1.21,1.96,WINDOW);
        V light={x+3.37,s*(side-2.03),top+.52};
        tube(light,Z,.43,.72,HUB,-1,9);
        tube(light+Z*.39,Z,.5,.59,AMBER,.49,10);
        strip({front,side*s,low+.61},{x-6.,side*s,low+.61},Y,2.67,.57,HUB);
    }
    double nose=snout?5.47:0;
    if(snout)box({front+2.42,0,low+.229*h},6.17,width*.62,h*.457,mat,.58,.21);
    box({front+nose,0,low+h*.229},1.22,width*.473,.47*h,HUB,.33,.16);
    plate({front+nose+.69,0,low+h*.229},.21,width*.433,.392*h,GRILLE);
    for(int j=-4;j<=4;j++)plate({front+nose+.86,j*width*.044,low+h*.229},.26,.216,h*.383,STEEL);
    box({front+nose+.48,0,low-.68},2.11,width+1.64,1.78,SHADE,.37,.19);
    lampPair({front+nose+.38,0,low+.23*h},side-2.58);
    for(double k:sides){
        hoop({front+nose+1.59,k*width*.263,low-1.27},.77,.125,Y,Z,STEEL);
        plate({front+nose+1.71,k*width*.314,low-.68},.52,.77,1.75,HUB);
    }
}
inline void crane(){
    rolling(63.5,26.13,5.41,{-24.75,-12.,.32,21.65});
    cabOver(23.27,10.65,23.44,13.85,HULL,3);
    block(-8.9,0,12.39,45.91,25.34,2.41,HULL,.54,.22);
    for(double s:sides){
        plate({-8.9,12.72*s,12.35},45.8,.43,2.67,LINK);
        for(int j=0;j<12;j++){
            V p={-30.9+3.68*j,12.96*s,11.25};
            strip(p,p+V{1.5,0,2.19},Y,.19,1.39,OCHRE);
        }
        plate({-9.1,s*12.07,13.82},45.28,.57,.31,STEEL);
        steps({11.81,s*12.57,4.91},s,9.62,4.31,4);
        straps({10.93,s*6.6,15.13},6.09,6.72,3.54);
        for(int j=0;j<4;j++)plate({-28.27+j*4.18,6.49*s,13.66},3.89,8.65,.27,HUB);
        railSide(8.96,15.92,12.16*s,14.03,5.12,2);
        line({13.56,9.24*s,12.04},{13.56,9.24*s,25.53},.73,HUB,12);
        tube({13.56,9.24*s,19.57},Z,3.06,1.06,STEEL);
        aperture({13.56,9.24*s,25.48},Z,.73);
    }
    disk(1.9,0,14.47,7.77,1.79,HUB,28);
    disk(1.9,0,15.47,6.97,.72,OCHRE,28);
    disk(1.9,0,15.9,6.91,.3,LINK,28);
    for(int j=0;j<16;j++)line({1.9+6.24*cos(j*TAU/16),6.24*sin(j*TAU/16),15.97},
                            {1.9+6.24*cos(j*TAU/16),6.24*sin(j*TAU/16),16.24},.28,STEEL);
    V foot={2.93,0,19.18},elbow={-19.94,0,28.7},tip={-28.5,0,23.08};
    block(2.63,0,17.96,6.19,8.43,4.31,OCHRE,.65);
    strip(foot,elbow,Y,5.43,4.47,OCHRE);
    strip(elbow,tip,Y,4.87,3.16,OCHRE);
    for(auto a:{foot,elbow,tip}){
        tube(a-Y*3.36,Y,6.72,1.96,OCHRE,-1,16);
        for(double s:sides){
            tube(a+Y*(3.34*s),Y*s,.29,1.37,LINK,-1,14);
            tube(a+Y*(3.62*s),Y*s,.22,.83,PEWTER,-1,14);
        }
    }
    for(double s:sides){
        V root=foot+Y*(2.82*s),end=elbow+Y*(2.82*s);
        strip(root,end,Y,.23,.59,HUB);
        line(root-X*3.76-Z*3.11,end+X*2.04-Z*1.87,.54,HUB,10);
        line(root-X*3.76-Z*3.11,root-X*11.04+Z*.29,.74,STEEL,10);
        V top=foot+Y*(1.86*s)+Z*2.34;
        line(top,elbow+Y*(1.86*s)+Z*2.34,.158,HUB);
    }
    Joint hook(24,tip);
    line(tip,tip-Z*3.74,.24,HUB);
    hoop(tip-Z*4.49,1.04,.27,X,Z,BRONZE);
}
// HARV and HORV are separate actor IDs. The detached state exposes rollers
// and the frame. An empty bed must never imply a particular ore load.
inline void miner(bool bare){
    rolling(52.1,24.14,5.14,{-19.64,-7.36,16.43});
    cabOver(17.33,10.45,20.89,11.92,TEAM,2);
    for(double s:sides){
        V p={24.33,11.82*s,4.27};
        steps(p,s,8.4,2.41,4,OCHRE);
        railSide(11.24,25.33,11.76*s,11.31,4.66,4);
        V pipe={9.21,9.71*s,10.42};
        tube(pipe,Z,10.28,.62,HUB);
        tube(pipe+Z*6.63,Z,.62,.79,STEEL);
        aperture(pipe+Z*10.18,Z,.64);
        box({-7.74,s*8.47,11.56},33.99,3.17,1.78,PANEL,.23);
        for(int j=0;j<7;j++){
            double x=-21.18+j*4.58;
            V p={x,8.46*s,12.46};
            tube(p-Y*.94,Y,1.92,.82,STEEL,-1,8);
            plate(p+Y*(s*1.44),2.27,.82,1.07,HUB);
        }
    }
    if(!bare){
        box({-7.29,0,13.61},29.92,20.11,1.24,HUB,.76);
        for(double s:sides){
            V o={-7.26,10.8*s,17.11};
            V lateral=V{0,.26*s,1}.unit();
            box(o,32.13,8.52,1.04,BRONZE,.5,.17,X,lateral);
            for(int j=0;j<7;j++){
                V p=o+X*(j*4.83-14.51);
                plate(p+Y*(s*.65),1.1,8.51,.94,OCHRE,X,lateral);
            }
            box(o+lateral*4.13,36.18,1.46,.87,OCHRE,.2);
            for(double q:sides)box(o+X*(q*15.6),1.09,8.14,1.04,TEAM,.2,.06,X,lateral);
        }
        for(double k:sides){
            V f={-7.21+15.62*k,0,17.07};
            V rise=V{.27*k,0,1}.unit();
            plate(f,21.27,8.43,1.1,BRONZE,Y,rise);
            box(f+rise*4.21,1.48,24.83,.87,OCHRE,.3);
            for(double s:sides)plate(f+X*(k*.77)+Y*(s*5.76),1.42,7.81,.74,HUB,Y,rise);
        }
        for(int j=-4;j<=4;j++)plate({-7.33,j*2.11,14.29},29.6,.33,.17,LINK);
    }else{
        for(int j=0;j<6;j++){
            V p={-21.43+j*5.09,0,10.55};
            box(p,1.42,18.67,1.48,HUB,.13);
            plate(p+Z*.77,.94,16.1,.22,OCHRE);
        }
        for(double s:sides){
            box({-20.34,s*10.45,13.42},7.79,2.06,3.22,TEAM,.47);
            for(double u:sides)plate({-20.34+u*2.01,s*10.45,15.06},.42,2.12,.24,HUB);
            box({4.64,s*7.42,14.77},6.75,5.19,4.33,PANEL,.54);
            plate({4.64,s*7.42,16.98},6.37,4.92,.27,OCHRE);
        }
    }
    // A low round dome, pivoted at the actor's anchor. Keep its movement
    // centred over the front edge of the hopper instead of the cab roof.
    block(7.38,0,21.09,5.68,10.31,3.81,SHADE,.57);
    box({3.31,0,22.68},12.18,11.2,1.39,HUB,.63);
    Joint crown(1);
    disk(0,0,23.42,4.61,.91,LINK,20);
    shape({rect({0,0,23.83},8.95,8.07,1.35),rect({-.49,0,26.47},7.44,6.31,.95)},HULL);
    disk(0,0,26.69,2.17,.53,HUB,16);
    tube({3.08,0,25.01},X,7.56,.59,LINK,.38,12);
    for(double s:sides)box({0,s*3.77,25.09},4.68,.36,1.31,TEAM,.21);
}
inline void halftrack(){
    block(-.93,0,5.68,41.18,15.14,5.68,SHADE,1.33);
    for(double s:sides){
        tread(-10.56,24.14,9.18*s,4.39,6,3.17);
        wheel({14.72,8.84*s,4.66},s,4.41,3.78,true);
        box({14.82,s*8.97,9.62},9.89,5.17,.41,HULL,.5);
        for(double k:sides){
            V p={14.82+4.76*k,8.97*s,9.58};
            strip(p,p+X*(1.91*k)-Z*1.71,Y,5.17,.48,HULL);
        }
        canister({-15.63,9.41*s,9.84},9.21,1.44,HUB);
        box({-5.04,9.26*s,9.67},6.91,4.07,3.36,PANEL,.33);
        plate({-5.04,11.31*s,9.41},5.4,.22,1.17,TEAM);
        steps({4.46,10.28*s,3.37},s,5.13,4.77,2);
    }
    shape({rect({-1.04,0,7.23},43.14,17.96,1.32),rect({-1.07,0,10.29},41.76,17.48,1.55),
           rect({-5.11,0,13.12},31.61,15.32,1.16)},HULL);
    shape({rect({.19,0,12.31},21.29,15.74,1.23),rect({.42,0,16.61},16.91,13.26,1.41)},HULL);
    box({.47,0,16.67},17.12,13.38,.46,HUB,.93);
    for(double s:sides){
        V wall=V{-.412,0,.911}.unit();
        V gl={9.73,s*3.19,14.67};
        box(gl,5.39,2.94,.45,HUB,.19,.09,Y,wall);
        box(gl+X*.21,4.84,2.46,.29,WINDOW,.14,.07,Y,wall);
        plate(gl+wall*1.47,5.62,.26,1.16,HUB,Y,wall);
        for(int j=0;j<4;j++){
            V q={13.67+j*1.56,s*6.94,12.13-j*.478};
            line(q,q+Z*.32,.11,HUB);
        }
        V b=V{0,-.36*s,1}.unit();
        V base={3.48,s*7.41,13.09};
        plate(base,7.53,6.29,.53,TEAM,X,b);
        box(base+V{.55,.07*s,1.48},5.54,2.09,.73,WINDOW,.23,.09,X,b);
    }
    lampPair({18.14,0,11.14},7.44);
    tube({21.33,-4.14,6.54},Y,8.28,1.01,HUB,-1,10);
    for(int j=-4;j<=4;j++)tube({21.33,j*.81,6.54},Y,.32,1.12,STEEL,-1,10);
    vents({-14.24,0,13.23},8.41,12.37,9);
    Joint head(1);
    disk(0,0,17.12,6.86,.77,LINK,24);
    shape({rect({0,0,17.41},12.63,11.24,2.67),rect({-.86,0,22.21},9.58,8.61,1.76)},TEAM);
    block(-.77,0,22.43,9.87,8.89,.44,HUB,1.57);
    disk(-1.23,0,22.77,2.37,.36,HUB,16);
    disk(-1.23,0,23.13,2.21,.48,HULL,16);
    plate({-1.41,0,23.45},.63,2.24,.32,HUB);
    for(double s:sides)line({-1.34,s*.9,23.38},{-1.34,s*.9,23.78},.141,STEEL);
    for(double s:sides){
        for(int j=0;j<4;j++)plate({-.92,s*(4.68+.11*j),21.16-j*.61},4.59,.46,.38,LINK);
    }
    for(int j=0;j<4;j++){
        V p={4.61,.84*(j%2?1.:-1.),19.78+.63*(j<2?1.:-1.)};
        tube(p,X,6.56,.58,HUB,-1,10);
        aperture(p+X*6.53,X,.58);
    }
    Joint rodPart(23,{-4.12,-2.82,22.5});
    whip({-4.12,-2.82,22.5},6.27);
}
inline void drone(){
    shape({rect({-.52,0,5.02},9.83,7.61,1.68),rect({-.11,0,7.88},13.93,10.02,2.61),
           rect({-.91,0,11.23},10.46,8.03,1.31)},HULL);
    box({-.84,0,11.26},9.87,7.98,.92,TEAM,.9,.17);
    vents({-1.42,0,11.85},6.56,4.77,7);
    tube({4.46,0,8.34},X,2.58,2.94,HUB,2.21,18);
    tube({6.88,0,8.34},X,.55,1.86,STEEL,1.75,16);
    tube({7.36,0,8.34},X,.43,1.36,AMBER,1.08,16);
    tube({7.78,0,8.34},X,.14,.91,LIGHT,-1,16);
    // A curved carapace straddles the vent, leaving the team saddle visible.
    for(double s:sides){
        V a={-5.44,s*3.79,10.87},b={-1.71,s*4.17,12.62},c={3.33,s*3.46,11.56};
        strip(a,b,Y,2.14,1.18,SHADE);
        strip(b,c,Y,2.41,1.37,TEAM);
        line(a+Z*.6,b+Z*.7,.23,STEEL);
        line(b+Z*.7,c+Z*.8,.23,STEEL);
        tube({4.06,s*2.29,10.11},X,1.77,1.22,HUB,.97,10);
        tube({5.79,s*2.29,10.11},X,.51,.777,SIGNAL,.52,10);
        for(int j=0;j<3;j++)
            plate({-3.96+1.59*j,s*5.78,9.55},.78,.24,.81,AMBER);
    }
    for(double s:sides){
        box({-2.01,4.31*s,9.39},6.83,2.58,3.03,TEAM,.67,.19);
        for(int i=0;i<4;i++)plate({-4.41+1.43*i,5.59*s,9.34},.77,.26,1.85,LINK);
        V p={-4.55,2.48*s,11.27};
        line(p,p+V{-1.36,0,3.2},.19,HUB);
        for(double k:sides){
            V hip={3.42*k,3.81*s,7.18};
            V knee={7.77*k,7.03*s,10.14};
            V ankle={10.48*k,9.34*s,5.27};
            V foot={11.57*k,10.42*s,.04};
            Joint leg(21,hip);
            V side=V{-s*.78,k*.94,0}.unit();
            strip(hip,knee,side,2.17,1.88,HUB);
            strip(knee,ankle,side,2.51,2.26,SHADE);
            strip(knee+Z*.49,ankle+Z*.49,side,2.21,1.74,HULL);
            for(auto q:{hip,knee,ankle}){
                tube(q-side*1.55,side,3.11,1.43,LINK,-1,12);
                for(double h:sides){
                    V out=side*h;
                    tube(q+out*1.47,out,.26,1.21,q.z>9?BRONZE:TEAM,-1,12);
                    tube(q+out*1.71,out,.22,.57,HUB,-1,8);
                }
            }
            V pad=knee+(ankle-knee)*.32;
            strip(knee+Z*1.21,pad+Z*1.34,side,3.1,1.11,TEAM);
            strip(pad+Z*1.37,ankle+Z*.72,side,2.9,.83,PANEL);
            for(double q:sides){
                V edge=side*(q*1.3);
                line(hip+edge,knee+edge,.27,STEEL);
                line(pad+edge+Z*.79,ankle+edge,.2,BRONZE);
            }
            rod(ankle,foot,.89,HUB,8,.104,.04);
            line(hip-Z*.93,knee-Z*.93,.19,STEEL);
            V c=(hip+knee)*.5-Z*2.42;
            bow(hip-Z*.41,c,knee-Z*.3,.157,LINK);
        }
    }
}
inline void truck(){
    rolling(45.,19.32,4.39,{-17.19,-6.97,13.91});
    cabOver(10.11,8.66,15.87,10.1,HULL,2,true);
    box({-10.14,0,10.45},24.72,19.42,2.22,HUB,.42);
    box({-10.34,0,14.65},24.34,18.78,6.71,HULL,.63);
    // Uneven canvas spans over ribbed bows. The long drape breaks up
    // repeated specular lines when the vehicle turns.
    auto fabric=[](double x,double sag){
        Ring r;
        for(V p:Ring{{0,-9.66,14.85},{0,-9.75,19.96},{0,-8.68,22.27},{0,-2.24,23.43},
                     {0,2.24,23.43},{0,8.68,22.27},{0,9.75,19.96},{0,9.66,14.85}}){
            p.x=x;
            p.z-=sag*(.62+.3*cos(p.y+x*.23));
            p.y*=1.-sag*.042;
            r.push_back(p);
        }
        return r;
    };
    vector<Ring> skin;
    for(int i=0;i<=20;i++)skin.push_back(fabric(-22.51+1.22*i,.57*sin((i%4)*TAU/8)));
    shape(skin,CANVAS);
    for(double s:sides){
        for(int j=0;j<10;j++){
            V a={-22.47+2.42*j,9.71*s,15.21},b=a+V{1.21,0,-1.82};
            bow(a,b,a+X*2.42,.091,BRONZE);
            line(a-Y*(s*.43),a+Y*(s*.19),.19,STEEL);
        }
        V diag=(X+Z).unit(),ortho=(Z-X).unit();
        V sign={-10.41,9.83*s,18.98};
        box(sign,5.17,5.17,.21,DARK,.26,.06,diag,ortho);
        plate(sign+Y*(s*.141),4.66,4.66,.14,AMBER,diag,ortho);
        plate(sign+Y*(s*.23)+Z*.33,.42,.12,2.13,DARK);
        line(sign-Z*.99,sign+Y*(.279*s)-Z*.99,.267,DARK);
        steps({2.51,9.54*s,4.47},s,5.02,3.44,2);
    }
    tube({2.53,7.67,10.1},Z,11.03,.69,HUB);
    tube({2.53,7.67,13.62},Z,4.36,.96,STEEL);
    aperture({2.53,7.67,21.11},Z,.71);
}
inline void v3(){
    rolling(57.83,20.33,4.29,{-23.44,-12.94,-2.73,8.32,21.11});
    cabOver(21.18,9.31,18.93,10.31,HULL,2);
    block(-7.82,0,10.66,41.55,19.79,2.36,HULL,.62);
    for(double s:sides){
        plate({-7.72,s*9.88,11.02},39.32,.46,1.13,TEAM);
        box({6.52,s*7.29,14.49},9.67,4.87,5.27,HULL,.33);
        for(int j=0;j<6;j++)plate({6.42,9.84*s,12.69+.69*j},7.55,.27,.31,LINK);
        for(int j=0;j<4;j++)plate({-24.99+j*7.41,s*10.21,10.77},.62,.44,2.21,HUB);
        for(int j=0;j<3;j++)box({-17.62+j*6.57,s*7.77,13.3},6.12,4.71,2.56,PANEL,.21,.09);
        railSide(-28.89,-21.84,s*9.56,11.96,3.72,2);
        steps({13.19,s*10.63,4.55},s,6.64,3.34,3);
    }
    V axis=V{1.,0,.151}.unit(),up=axis.cross(Y);
    V tail={-27.84,0,17.8};
    strip(tail-up*4.93,tail+axis*37.3-up*4.93,Y,10.48,1.47,LINK);
    for(double x:{4.,13.,26.,35.}){
        V q=tail+axis*x;
        for(double k:sides){
            V o=q+Y*(k*6.);
            strip({o.x-3.61,o.y,11.36},o,Y,.67,.81,HUB);
            strip({o.x+3.61,o.y,11.36},o,Y,.67,.81,HUB);
        }
    }
    tube(tail,axis,39.38,4.35,ALLOY,4.58,22);
    for(double s:sides)strip(tail+Y*(s*4.36),tail+axis*38.96+Y*(s*4.62),up,.29,.24,HUB);
    for(double v:{1.,10.,20.,31.,38.}){
        V q=tail+axis*v;
        tube(q,axis,.61,4.39+v*.0068,HUB,-1,20);
    }
    tube(tail+axis*39.28,axis,6.51,4.58,TEAM,3.86,22);
    tube(tail+axis*45.75,axis,6.11,3.86,TEAM,2.31,22);
    tube(tail+axis*51.78,axis,5.38,2.31,TEAM,.12,22);
    for(int j=0;j<4;j++){
        double a=TAU*j/4;
        V n=Y*cos(a)+up*sin(a),v=axis.cross(n),o=tail+n*4.;
        Ring r={o-axis*1.91,o+axis*8.,o+axis*2.41+n*3.33,o-axis*1.49+n*3.33};
        Ring cap;for(auto p:r)cap.push_back(p+v*.29);
        shape({r,cap},HUB);
    }
}
inline void build(const char *id){
    // The shared exporter resets the mesh before this call. This reset also
    // gives offline inspectors an independent, reusable entry point.
    m=Mesh{};
    if(!strcmp(id,"APOC"))apocalypse();
    else if(!strcmp(id,"HTNK"))rhino();
    else if(!strcmp(id,"SMCV"))crane();
    else if(!strcmp(id,"HARV"))miner(false);
    else if(!strcmp(id,"HORV"))miner(true);
    else if(!strcmp(id,"HTK"))halftrack();
    else if(!strcmp(id,"TTNK"))tesla();
    else if(!strcmp(id,"DRON"))drone();
    else if(!strcmp(id,"DTRUCK"))truck();
    else if(!strcmp(id,"V3"))v3();
}
} // namespace soviet
