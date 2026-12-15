// Aurora architecture. Include after studio/world.hpp in the C++17 asset compiler.
#pragma once
#include <cstring>
namespace structures {
struct Entry{const char *id;int slot,family,x,y,narrow;};
inline constexpr Entry list[]={
#define AU_FOOTPRINT(id,slot,f,x,y,narrow) {#id,slot,f,x,y,narrow},
#include "footprints.inc"
#undef AU_FOOTPRINT
};
enum Surface{Nickel=116,Brick,Copper,Sandstone,Slate,Plum,Jade,Brass,Prism,Carbon,Glaze,Canvas,Lime,Mosaic,Tarnish};
using accent::ArcGlass;
using accent::Serum;
enum Pose{Floor=60,Base,Wall,Cap,Trim,Boom,Pennant,Fan,Dish,Pump,Halo,Turn,Bob,Spool};
struct Part {
    int old; V pin;
    explicit Part(int code,V p={}):old(m.part),pin(m.joint){m.part=code;m.joint=p;}
    ~Part(){m.part=old;m.joint=pin;}
};
inline V radial(double t){return {cos(t),sin(t),0};}
inline void panel(V p,double l,double w,double h,int mat,V x=X,V y=Y){
    V a=x*(l*.5),b=y*(w*.5),u=x.cross(y)*(h*.5);
    Ring lo={p-a-b-u,p+a-b-u,p+a+b-u,p-a+b-u};
    shape({lo,{lo[0]+u*2,lo[1]+u*2,lo[2]+u*2,lo[3]+u*2}},mat);
}
inline void beam(V a,V b,double w,double h,int mat,V up=Z){
    V d=(b-a).unit(),r=up.cross(d).unit();
    if(r.len()<.5)r=X;
    panel((a+b)*.5,(b-a).len(),w,h,mat,d,r);
}
inline void pipe(V a,V b,double r,int mat,int n=7,double top=-1){rod(a,b,r,mat,n,top,0);}
inline void column(V p,double r,double h,int mat,double r2=-1,int n=22){pipe(p,p+Z*h,r,mat,n,r2);}
inline void strip(V p,double x,double y,double h,int mat,double c=.34){box(p,x,y,h,mat,c,.11);}
inline void rim(V p,double r,double wire,int mat,int n=18,V x=X,V y=Y){
    for(int i=0;i<n;i++){
        double a=TAU*i/n,b=TAU*(i+1)/n;
        pipe(p+(x*cos(a)+y*sin(a))*r,p+(x*cos(b)+y*sin(b))*r,wire,mat,5);
    }
}
inline void rung(V p,double h,V right=X,int mat=STRIPE){
    for(double k:sides)pipe(p+right*(k*1.08),p+right*(k*1.08)+Z*h,.145,mat);
    for(double z=.7;z<h;z+=1.4)pipe(p+Z*z-right*1.12,p+Z*z+right*1.12,.105,RIB,5);
}
inline void guard(V a,V b,int mat=RIB,double h=2.12){
    int count=max(2,int((b-a).len()/4));
    for(int j=0;j<=count;j++){V p=a+(b-a)*(double(j)/count);pipe(p,p+Z*h,.103,mat,5);}
    for(double t:{.48,1.})pipe(a+Z*(t*h),b+Z*(t*h),.102,mat,5);
}
inline void post(V p,int paint=STRIPE){
    column(p,.64,2.63,IRON,-1,10);column(p+Z*1.16,.69,.67,paint,-1,10);column(p+Z*2.59,.66,.13,STEEL,-1,10);
}
inline void grate(V p,double l,double w,int count){
    panel(p,l,w,.26,SEAL);
    for(int i=0;i<count;i++)panel(p+X*((i+.5)*l/count-l*.5)+Z*.18,l*.45/count,w*.97,.23,RIB);
}
inline void crate(V p,double size=4.1,int mat=Slate){
    box(p+Z*(.47*size),size,size*.81,size*.94,mat,.38,.19);
    for(double k:sides){
        panel(p+X*(size*.33*k)+Z*(.47*size),.33,size*.83,size*.98,RIB);
        panel(p+Y*(size*.26*k)+Z*(.47*size),size*1.017,.28,size*.968,PIPE);
    }
    panel(p+X*(size*.245)+Y*(size*.41)+Z*(size*.57),size*.20,.09,size*.17,IVORY);
}
inline void fanUnit(V p,double r){
    column(p,r,1.11,IRON,-1,22);column(p+Z*1.07,r*.93,.23,SEAL);
    rim(p+Z*1.55,r*.94,.27,RIB,20);
    {Part g(Fan,p);
        for(int j=0;j<8;j++){
            V u=radial(TAU*j/8),v=Z.cross(u);
            panel(p+u*(r*.47)+Z*1.52,r*.73,r*.23,.16,LINK,u,v*.96+Z*.28);
        }
        column(p+Z*1.24,r*.21,.73,PIPE);
    }
    for(int j=-3;j<=3;j++){
        double s=j*.225*r,w=sqrt(r*r*.9025-s*s);
        pipe(p+X*s-Y*w+Z*2.03,p+X*s+Y*w+Z*2.03,.086,RIB,5);
    }
}
inline void flag(V p,double h=14,double w=9,bool bright=false){
    pipe(p,p+Z*h,.19,PIPE,8,.127);column(p+Z*h,.34,.76,Brass,-1,8);
    V q=p+Z*(h-.67);Part g(Pennant,q);
    for(int i=0;i<9;i++){
        double a=i*w/9,b=(i+1)*w/9;
        auto edge=[&](double u,double z){return q+V{u,.57*sin(u*.87),z-.22*u/w+.19*sin(u*.84)};};
        for(int j=0;j<3;j++){
            int mat=bright?(j==1?IVORY:TEAM):(j==1?int(TEAM):int(Slate));
            double d=-.15*w*j;
            V a1=edge(a,d),a2=edge(a,d-.15*w),b1=edge(b,d),b2=edge(b,d-.15*w);
            face(a1,b1,b2,mat);face(b2,a2,a1,mat);
        }
    }
    m.finish();
}
inline void foundation(bool yard=false,int type=0){
    Part g(Floor);double depth=yard?68:67.7;
    box({0,0,1.28},68,depth,2.56,CONCRETE,3.1,.31);
    strip({0,0,2.59},67.1,depth-.89,.85,APRON,2.91);
    for(double k:sides){
        for(int i=-3;i<=3;i++){
            double t=i*8.7;
            panel({t,32.94*k,3.05},8.57,.88,.25,PATCH);
            panel({32.94*k,t,3.05},.88,8.57,.25,PATCH);
        }
        for(double j:sides)for(double a:{.0,2.5}){
            panel({(28.1-a)*j,30.92*k,3.08},1.85,.49,.18,STRIPE);
            panel({30.92*j,(28.1-a)*k,3.08},.49,1.85,.18,STRIPE);
        }
        if(type!=2)grate({k*22.5,30.82,3.1},5.2,1.34,9);
    }
}
inline void apron(V p,double w,double d,bool slope=false,bool marked=false){
    Part g(Base);
    double high=slope?2.92:.16;
    V at=p+Z*.11;
    V v=(Y*d-Z*high).unit();double l=hypot(d,high);
    V top=at+Z*(high+.49);
    V center=top+v*(l*.5);
    panel(center,w,l,.92,ASPHALT,X,v);
    for(int j=0;j<11;j++)panel(top+v*((j+.5)*l/11.)+Z*.5,w-.72,l*.085,.18,DECK,X,v);
    if(marked){
        // Paired painted chevrons on the ramp travel with the concrete pad.
        for(double t:{.39,.66})for(double k:sides){
            V start=top+v*(l*t)+Z*.78;
            V end=start+v*(l*.116)+X*(k*w*.19);
            beam(start,end,1.08,.14,STRIPE,X.cross(v));
        }
    }
    for(double k:sides){
        for(double f:{.43,.26}){
            panel(center+X*(k*w*f)+Z*.61,.87,l,.18,IRON,X,v);
            panel(center+X*(k*w*f)+Z*.73,.28,l,.18,RIB,X,v);
        }
        for(int i=0;i<7;i++)panel(top+v*(l*(i+.5)/7)+X*(k*w*.479)+Z*.65,.57,l/12,.16,STRIPE,X,v);
        post(p+X*((w*.5+1.29)*k)+Y*(d-2.2));
    }
}
inline void windowBand(V p,double w,double h,int panes,V u=X,V n=Y){
    panel(p,w,.32,h,SEAL,u,n);
    for(int j=0;j<panes;j++){
        V s=p+u*((j+.5)*w/panes-w*.5)+n*.21;
        panel(s,w/panes-.33,.15,h-.38,Glaze,u,n);
        panel(s+Z*(h*.28)+n*.09,w/panes-.4,.08,.12,RIB,u,n);
    }
    panel(p-Z*(h*.53),w+.48,.87,.31,RIB,u,n);
}
inline int wallMat(int f){return f==0?int(Nickel):f==1?int(Brick):f==2?int(Plum):int(Sandstone);}
inline int trimMat(int f){return f==0?int(Slate):f==1?int(IRON):f==2?int(Brass):int(RIB);}
inline void workshop(V p,double w,double d,double h,int f,bool roofFan=true,bool windows=true){
    int wall=wallMat(f),trim=trimMat(f);
    {Part b(Base);box(p+Z*1.21,w+.8,d+.91,2.52,IRON,.84,.23);}
    {Part b(Wall);
        box(p+Z*(.5*h),w,d,h,wall,1.08,.24);
        strip(p+Z*(h-1.2),w+.61,d+.68,1.54,TEAM);
        if(windows){
            for(double k:sides){
                windowBand(p+Y*(k*d*.5)+Z*(h*.64),w-3,min(4.1,h*.24),max(3,int(w/4)),X,Y*k);
                windowBand(p+X*(k*w*.5)+Z*(h*.64),d-3,min(4.1,h*.24),max(3,int(d/4)),Y,X*k);
            }
        }
        for(double k:sides)for(double j:sides){
            V q=p+X*((w/2-.57)*k)+Y*((d/2-.61)*j);
            strip(q+Z*(h*.49),1.74,1.61,h*.91,trim);
            pipe(q+X*(k*1.17)+Z*3.,q+X*(k*1.17)+Z*(h-.81),.26,PIPE,6);
            strip(q+Z*2.,2.27,2.11,3.63,CONCRETE);
        }
    }
    {Part b(Cap);strip(p+Z*h,w+1.3,d+1.32,.98,trim);
        strip(p+Z*(h+.58),w-.64,d-.61,.61,DECK);
        if(roofFan)fanUnit(p+Z*(h+.88),min(w,d)*.288);
        if(w>=24.&&d>=12.)for(double k:sides){
            V q=p+V{k*(w*.5-3.13),0,h+1.18};
            grate(q,3.44,d*.56,6);
            if(d>21.)guard(q-Y*(d*.33)+X*(1.84*k),q+Y*(d*.33)+X*(1.84*k),PIPE,1.37);
        }
    }
}
inline void shutter(V p,double w,double h,int f,bool open=false,bool folding=false){
    Part b(Wall,folding?p:V{});int trim=trimMat(f);
    panel(p+Z*(h*.51),w+.98,1.56,h*1.04,SEAL);
    int n=max(5,int(h/1.15));
    int stop=open?n*3/4:0;
    for(int i=stop;i<n;i++){
        V q=p+Z*((i+.5)*h/n)+Y*.92;
        panel(q,w-.68,.35,h*.84/n,(open||folding)?int(LOUVER):int(DECK));
        panel(q+Z*(h*.335/n)+Y*.21,w-.91,.15,.11,RIB);
    }
    if(open){
        for(int i=1;i<=3;i++){
            V q=p+Y*(.8+.09*i)+Z*(.5*h);
            double a=w*.5-i*.97;
            for(double k:sides)panel(q+X*(k*a),.53,.24,h-.3,IRON);
            panel(q+Z*(h*.18-i*.56),a*2,.21,.51,IRON);
        }
        for(double k:sides){
            panel(p+X*(w*.28*k)+Y*1.22+Z*(h*.56),1.46,.11,.41,AMBER);
            V q=p+X*(w*.23*k)+Y*1.23;
            panel(q+Z*(h*.21),.31,.32,h*.38,OXIDE);
            for(int j=0;j<4;j++)panel(q+Z*(1.31+j*1.19),.48,.46,.27,BRONZE);
        }
        for(int j=-3;j<=3;j++)panel(p+X*(j*w*.11)+Y*1.29+Z*(h*.65),w*.091,.27,.73,Copper);
    }
    for(double k:sides){
        V q=p+X*(k*(w*.5+.52));
        strip(q+Z*(h*.51)+Y*.92,1.68,2.63,h*1.06,trim);
        strip(q+Z*2.42+Y*.88,2.11,3.21,4.8,IRON);
        for(int j=0;j<3;j++)panel(q+Z*(.65+j*1.49)+Y*2.54,1.81,.15,.65,STRIPE);
        panel(q+Z*(h*.89)+Y*2.32,.73,.48,1.31,LIGHT);
    }
    panel(p+Y*1.1+Z*h,w+3.91,2.72,.96,trim);
    panel(p+Y*2.59+Z*(h-.5),w*.34,.61,.49,LIGHT);
}
// Corrugated sheet vault with stepped ribs, glass skylight and independently
// capped front and rear. The shutter and canopy sit proud of the front arch.
inline void vault(V p,double w,double d,double h,int f,bool open=false,bool folding=false){
    const bool heavy=f==0&&open&&w>40.;
    const double r=w*.5,top=r*(f==2?.99:heavy?.63:folding?.87:.76),end=d*.5;
    auto arch=[&](double y,double width,double lift,int mat){
        Ring a,b;
        for(int i=0;i<=20;i++){
            double t=TAU*.5*i/20;
            V q=p+V{-(r+lift)*cos(t),y-width*.5,h+(top+lift)*sin(t)};
            a.push_back(q);b.push_back(q+Y*width);
        }
        shape({a,b},mat,true);
    };
    {Part z(Wall,folding?p:V{});
        strip(p+Z*(h*.49),w-.58,d-.25,h,wallMat(f),.63);
        for(double k:sides){
            V q=p+X*(r*k);
            windowBand(q+Z*(h*.66),d-1.37,h*.245,max(4,int(d/4)),Y,X*k);
            panel(q+Z*(h*.84),1.02,d-.3,f==0?2.67:1.38,TEAM);
            panel(q+Z*1.54,1.86,d+.23,2.96,IRON);
            for(int j=0;j<=5;j++){
                V c=q+Y*((d-1.1)*(j*.2-.5));
                strip(c+Z*(h*.48),1.91,1.32,h,trimMat(f));
                strip(c+Z*2.7,2.35,2.03,5.21,CONCRETE);
            }
        }
    }
    shutter(p+Y*end,w*.68,h*.975,f,open,folding);
    {Part z(Cap,folding?p+Y*end:V{});
        arch(0,d,0,f==2?int(Mosaic):int(Nickel));
        // Separate the copper arch reveal and raised flashing from the face.
        for(int j=0;j<20;j++){
            auto point=[&](int i,double t){
                double a=TAU*i/40.;
                return p+V{(r-t)*cos(a),end+.94,h+(top-t)*sin(a)};
            };
            beam(point(j,.58),point(j+1,.58),.62,.57,f==2?int(Plum):int(RIB),Y);
            beam(point(j,1.77),point(j+1,1.77),.47,.61,f==2?int(Plum):int(IRON),Y);
            if(j%2==0)pipe(point(j+1,.76),point(j+1,1.62),.14,RIB,5);
        }
        for(int j=1;j<12;j++){
            int fat=(j%4==0);
            double width=heavy?4.76:folding?2.91:f==0?2.37:1.51;
            arch(-end+d*j/12.,fat?width:.19,fat?.59:.18,fat?int(TEAM):int(RIB));
        }
        for(double k:sides){
            arch(end*k,heavy?3.9:1.53,.84,heavy?int(TEAM):f==2?int(Plum):trimMat(f));
            arch((end-.95)*k,.42,.667,RIB);
            for(int i=1;i<4;i++){
                double t=i*TAU/18.;
                pipe(p+V{r*k*cos(t),-end,h+top*sin(t)},p+V{r*k*cos(t),end,h+top*sin(t)},.115,PIPE,5);
            }
            panel(p+X*(k*2.48)+Z*(h+top+.49),.39,d+.44,.41,RIB);
        }
        panel(p+Z*(h+top+.11),5.27,d+.23,.83,IRON);
        for(int i=0;i<10;i++)panel(p+Y*((i-4.5)*d/10.)+Z*(h+top+.57),4.46,d*.088,.21,Glaze);
        for(double k:sides)panel(p+X*(k*r)+Z*h,1.11,d+1.78,1.42,IRON);
        V badge=p+Y*(end+1.02)+Z*h;
        if(f==2){
            for(int i=-4;i<=4;i++)beam(badge+Z*1.92,badge+X*(i*r*.173)+Z*(top*(.935-.028*i*i)),.86,.57,Brass,Y);
            pipe(badge+Z*1.89,badge+Z*1.89+Y*.83,2.01,Brass,16);
            pipe(badge+Z*1.89+Y*.82,badge+Z*1.89+Y*1.03,1.31,Prism,14);
        }else{
            windowBand(badge+Z*(top*.32),w*.51,top*.445,6);
            // A cast wing badge and inset gold diamond read at map zoom.
            V crest=badge+Y*(heavy?1.52:.83)+Z*(top*.41);
            for(double k:sides){
                for(int j=0;j<3;j++){
                    V tip=crest+X*(w*k*(.21-.034*j))+Z*(top*(.18-.104*j));
                    beam(crest+X*(w*k*.041)-Z*(j*top*.097),tip,.73,top*.083,IVORY,Y);
                }
            }
            V diag=(X+Z).unit();
            panel(crest+Y*.28,top*.36,1.04,top*.36,TEAM,diag,Y);
            panel(crest+Y*.86,top*.221,.36,top*.221,STRIPE,diag,Y);
        }
    }
}
inline void foundry(V p,double w,double d,double h,bool open=false){
    workshop(p,w,d,h,1,false,true);
    shutter(p+Y*(d*.5+.61),w*.66,h*.93,1,open);
    Part z(Cap);
    double width=d*.25;
    for(int i=0;i<4;i++){
        V o=p-Y*(d*.5)+Y*(width*i)+Z*(h+.91);
        V q=o+Y*(width*.86)+Z*5.38;
        for(double k:sides){
            V t=X*((w*.5-.21)*k);
            face(o+t,q+t,o+Y*width+t,Brick);m.finish();
            beam(o+t,q+t,.53,.68,RIB,X);
        }
        beam(o,q,w-1.3,.61,Slate);
        beam(q,o+Y*width,w-.77,.63,Glaze);
        for(int j=0;j<9;j++){
            V t=X*((j/8.-.5)*(w-1.02));
            beam(o+t,q+t,.26,.42,RIB);
            beam(q+t,o+Y*width+t,.31,.72,IRON);
        }
        panel(q,w+1.26,3.42,1.72,TEAM);
        panel(q-Y*1.87-Z*.46,w+.96,.61,.62,Brass);
    }
    V front=p+Y*(d*.5+1.01)+Z*(h-1.23);
    for(double s:sides){
        beam(front+X*(s*w*.45),front+Z*3.07,1.62,1.89,Sandstone,Y);
        panel(front+X*(s*w*.45)-Z*(h*.46),2.38,1.88,h*.98,Sandstone);
    }
    pipe(front,front+Y*1.1,2.16,Brass,10);pipe(front+Y*1.1,front+Y*1.51,1.73,TEAM,10);
}
inline void spire(V p,double h,int mat=Brass){
    column(p,1.17,h*.38,IRON,.91,9);column(p+Z*(h*.34),.89,h*.63,mat,.33,9);
    column(p+Z*(h*.77),.82,.65,mat,-1,10);column(p+Z*(h*.97),.79,1.62,mat,.16,9);
}
inline void dome(V p,double r,double h,int mat,int trim,bool point);
inline void stackTower(V p,double r,double h,int f){
    int shell=f==0?int(Nickel):f==1?int(Copper):int(Plum);
    {Part b(Wall);column(p,r*1.4,h*.21,IRON,r*1.01);column(p+Z*(h*.2),r*1.07,h*.73,shell,r*.73);
        for(double a:{.22,.48,.71,.915})column(p+Z*(a*h),r*(1.3-a*.46),.86,a==.71?int(TEAM):trimMat(f));
    }
    {Part c(Trim);
        column(p+Z*(h*.925),r*.87,h*.08,RIB,r*.98);
        // Thin split bands, fasteners, and separately painted service walk.
        for(double z:{.30,.40,.565,.625,.845}){
            double rad=r*(1.188-.46*z);
            column(p+Z*(h*z),rad,.32,RIB);
        }
        if(r>4.){
            V q=p+Z*(h*.292);
            column(q,r*1.36,.72,IRON,-1,24);
            rim(q+Z*2.29,r*1.31,.119,Brass,20);
            for(int i=0;i<10;i++){
                V a=q+radial(i*TAU/10)*r*1.31;
                pipe(a+Z*.51,a+Z*2.29,.105,Brass,5);
            }
        }
        column(p+Z*h,r,.59,trimMat(f));
        column(p+Z*(h+.57),r*.81,.17,SEAL);
        if(f==1){
            column(p+Z*(h*.448),r*1.13,h*.228,TEAM,r);
            column(p+Z*(h*.68),r*1.047,h*.118,IVORY,r*.989);
            column(p+Z*(h*.793),r*.996,h*.171,TEAM,r*.94);
            column(p+Z*(h-.96),r*1.17,1.76,IRON);
            column(p+Z*(h+.73),r*1.18,1.24,Brass);
            column(p+Z*(h+1.94),r*.87,.41,SEAL);
            rim(p+Z*(h+2.21),r*.65,.29,AMBER);
        }else if(f==2){
            column(p+Z*(h*.59),r*1.08,h*.28,TEAM,r*.935);
            rim(p+Z*(h*.865),r*.986,.76,Brass);
            dome(p+Z*(h+.64),r,5.4,Lime,Brass,false);
        }else if(f==0&&r>5.){
            column(p+Z*(h*.64),r*.988,h*.147,TEAM,r*.93);
            column(p+Z*(h*.79),r*.944,1.17,IVORY);
            column(p+Z*(h-.77),r*1.12,1.52,TEAM);
            column(p+Z*(h+.73),r*1.13,.67,Nickel);
            column(p+Z*(h+1.39),r*.85,.32,SEAL);
            column(p+Z*(h+1.69),r*.66,.13,IRON);
            rim(p+Z*(h+1.87),r*.75,.36,SAFETY);
        }
        for(int i=0;i<10;i++){
            V u=radial(i*TAU/10.);
            pipe(p+u*(r*1.21)+Z,p+u*(r*.99)+Z*(h*.26),r*.093,trimMat(f));
        }
    }
}
inline void dome(V p,double r,double h,int mat,int trim=Brass,bool point=true){
    constexpr int n=28;
    vector<Ring> rings;
    for(int j=0;j<8;j++){
        double t=j*1.45/7;Ring ring;
        for(int i=0;i<n;i++)ring.push_back(p+radial(i*TAU/n)*(r*cos(t))+Z*(h*sin(t)));
        rings.push_back(ring);
    }
    shape(rings,mat,true);
    column(p-Z*.52,r*1.055,.9,trim,-1,28);
    for(int i=0;i<8;i++){
        V u=radial(i*TAU/8);
        for(int j=0;j<6;j++){
            auto pos=[&](double a){return p+u*(r*cos(a))+Z*(h*sin(a));};
            pipe(pos(j*.24),pos((j+1)*.24),r*.032,trim,5);
        }
    }
    column(p+Z*(h*.96),r*.19,.93,trim);
    if(point)spire(p+Z*h,r*.81,trim);
}
inline void chimneyPod(V p,double r,double h,int f){
    {Part b(Wall);
        column(p,r,h,wallMat(f),r*.95);
        for(double v:{.03,.18,.69,.92})column(p+Z*(h*v),r*1.063,1.34,v==.69?int(TEAM):trimMat(f));
        for(int j=0;j<12;j++){
            V u=radial(j*TAU/12),v=Z.cross(u);
            panel(p+u*r+Z*(h*.49),r*.24,.44,h*.46,f==2?int(Prism):int(Glaze),v,u);
        }
        rung(p+Y*(r+1.03),h,X);
    }
    {Part c(Cap);dome(p+Z*h,r,r*.65,f==2?int(Jade):int(Nickel),f==2?int(Brass):int(RIB),f==2);}
}
inline void crane(V p,int f,double reach=30.){
    int paint=f==0?int(SAFETY):int(TEAM),edge=f==2?int(Brass):int(IRON);
    {Part b(Base);
        column(p,8.63,2.51,IRON,7.74);column(p+Z*2.41,8.11,.93,RIB);
        for(int i=0;i<12;i++)column(p+radial(i*TAU/12)*7.41+Z*3.32,.38,.52,PIPE,-1,7);
    }
    {Part c(Wall);
        if(f==0){
            column(p+Z*3,5.51,19.,Slate);column(p+Z*4,5.71,13.62,TEAM);
            column(p+Z*6,6.02,9.,SAFETY);
            // A narrow, fluted neck underneath the slewing ring.
            column(p+Z*21.,5.46,5.22,IRON);
            for(int i=0;i<18;i++){
                V u=p+radial(i*TAU/18)*5.48;
                pipe(u+Z*21.42,u+Z*26.2,.255,PIPE,7);
            }
            for(double z:{22.23,25.6})column(p+Z*z,5.89,.61,SAFETY);
            column(p+Z*16.1,6.71,2.13,STRIPE,6.24);
            for(int i=0;i<18;i++){
                V q=p+radial(i*TAU/18)*5.7;
                pipe(q+Z*4.9,q+Z*18.77,.192,RIB,6);
            }
            for(double z:{4.,16.,17.2,21.3})column(p+Z*z,6.13,.88,z>20?int(RIB):paint);
        }else{
            for(double k:sides)for(double j:sides){
                V u=p+X*(k*5.38)+Y*(j*3.71)+Z*3.;
                V v=p+X*(k*1.5)+Y*(j*1.78)+Z*21;
                beam(u,v,1.95,1.47,paint);
                beam(u+Z*3,p-X*(k*2.89)+Y*(j*2.82)+Z*15,.83,.8,edge);
                panel(u,2.6,2.6,1.19,RIB);
            }
            guard(p+V{-6,5,4},p+V{6,5,4},STRIPE);
            strip(p+Z*20.9,7.42,6.2,1.7,edge);
        }
        rung(p+Y*6.08+Z*3.1,15.28,X,STRIPE);
    }
    V hub=p+Z*(f==0?28.57:21.61);
    Part arm(Boom,hub);
    column(hub-Z*1.52,4.86,3.41,paint);
    column(hub+Z*1.79,4.27,1.17,TEAM);
    column(hub+Z*2.9,3.41,.71,Nickel,2.36);
    if(f==0){
        column(hub-Z*2.42,6.32,1.43,IRON,6.78);
        column(hub+Z*1.42,6.11,2.23,TEAM,5.21);
        column(hub+Z*3.61,5.27,1.18,IVORY,4.64);
        column(hub+Z*4.77,4.58,1.64,TEAM,2.76);
        column(hub+Z*6.38,1.83,.42,LIGHT);
        for(double s:sides){
            V peak=hub+V{-.48,s*1.54,10.03};
            beam(hub+V{-5.9,s*1.75,2.3},peak,.59,.56,SAFETY);
            beam(hub+V{6.,s*1.75,1.95},peak,.61,.57,SAFETY);
            pipe(peak,hub+V{reach-1.74,s*1.66,1.43},.148,SEAL);
            pipe(peak,hub+V{reach*.52,s*1.66,1.73},.129,PIPE);
        }
        pipe(hub+V{-.48,-1.79,10.03},hub+V{-.48,1.79,10.03},.54,IRON);
        column(hub+V{-.48,0.,10.48},.49,.81,AMBER);
    }else{
        column(hub-Z*2.1,6.4,4.82,TEAM,6.18);
        column(hub+Z*2.64,6.22,1.37,Brass,5.82);
        dome(hub+Z*3.95,5.65,f==1?2.41:5.96,f==1?int(TEAM):int(Lime),Brass,false);
        for(double k:sides)beam(hub+V{3.,k*1.71,1.9},hub+V{reach,k*1.71,1.53},1.39,1.41,Brass);
    }
    strip(hub-X*6.34,6.67,6.17,4.84,edge,.61);
    for(int i=0;i<4;i++)panel(hub-X*(4.83+i*1.32),.38,6.68,5.16,RIB);
    for(double k:sides){
        V o=hub+Y*(k*1.69);
        double girder=f==0?1.04:1.33;
        for(double j:sides)beam(o+X*2.5+Z*(j*1.61),o+X*reach+Z*(j*1.16),girder,girder,paint);
        for(int i=0;i<10;i++){
            double s=(i&1)?1.:-1.;
            double step=(reach-2.75)*.1;
            beam(o+X*(2.75+i*step)+Z*(s*1.36),o+X*(2.75+(i+1)*step)-Z*(s*1.36),.44,.47,f==2?int(Brass):paint);
        }
        pipe(o+X*3+Z*1.84,o+X*reach+Z*1.49,.18,RIB);
    }
    V q=hub+X*(reach-.31);
    // Only the Allied tower has space for a longer drop.
    double drop=f==0?4.72:0.;
    pipe(q-Y*2.19,q+Y*2.19,1.57,paint,14);
    for(double k:sides){
        pipe(q+Y*(k*2.09),q+Y*(k*2.39),.73,IRON,12);
        pipe(q+X*(k*.75),q+X*(k*.51)-Z*(6.51+drop),.126,SEAL);
    }
    q=q-Z*drop;
    pipe(q-Y*.86-Z*6.5,q+Y*.86-Z*6.5,1.11,STRIPE,10);
    if(f==0){
        strip(q-Z*6.7,2.49,3.58,2.46,SAFETY,.39);
        for(double s:sides)pipe(q+Y*(s*1.76)-Z*6.7,q+Y*(s*1.94)-Z*6.7,.63,SEAL,9);
    }
    V old=q-Z*7.45;
    for(int i=0;i<=9;i++){
        double t=i*TAU*.81/9;
        V u=q-Z*8.73+X*(sin(t)*1.16)+Z*(cos(t)*1.12);
        pipe(old,u,f==0?.42:.27,f==0?int(STRIPE):int(Brass));old=u;
    }
}
// Paired, swept-back cooling cowls. The changing section keeps the
// negative space between them when the camera looks down at the yard.
inline void sweptIntakes(V p){
    Part g(Wall);
    for(double s:sides){
        V root=p+Y*(6.28*s);
        auto band=[&](double z,double x,double w,double d,double shift){
            return rect(root+V{x,s*shift,z},w,d,.96);
        };
        shape({band(0,1.,8.9,10.,0.),band(14,1.,8.9,10.,0.),
               band(21.,-1.,7.9,10.,.46),band(26.,-3.5,6.9,10.,1.),
               band(38.,-4.2,6.9,10.,1.2),band(43.,-4.2,7.4,11.,1.2)},TEAM);
        V lip=root+V{-4.2,s*1.2,42.};
        for(int i=0;i<3;i++){
            V a=root+V{5.47-i*1.23,s*(.1+i*.29),14.73+i*3.07};
            beam(a-Y*4.72,a+Y*4.72,.51,.48,Slate);
            beam(a-Y*4.72+Z*.33,a+Y*4.72+Z*.33,.36,.21,RIB);
        }
        for(double k:sides){
            pipe(lip+V{.5,k*5.01,-1.},lip+V{.5,k*5.01,-10.},.48,PIPE);
            for(double v:{-3.,-8.})column(lip+V{.5,k*5.01,v},.63,.61,STRIPE);
        }
        column(lip+V{-3.4,4.78*s,1.47},.48,1.16,SEAL);
        column(lip+V{-3.4,4.78*s,2.59},.41,.68,AMBER);
        strip(lip,8.16,11.6,1.95,Slate,.91);
        strip(lip+Z*1.24,8.64,11.94,.85,Nickel,.95);
        grate(lip+Z*1.79,7.14,10.,7);
        for(int j=0;j<5;j++)panel(lip+V{3.62,0.,-2.48-j*.93},.54,7.7,.62,SEAL);
        panel(lip+V{4.07,0.,-11.88},.83,7.81,5.77,TEAM);
        label(lip+V{4.55,0.,-11.82},Y*(-1),Z,4.2,s>0?2:1);
        for(int j=0;j<2;j++)panel(lip+V{3.62,0.,-7.3-j*.86},.32,8.14,.44,IVORY);
        for(double k:sides){
            V v=root+Y*(k*4.84);
            rail({v+V{5.46,0.,4.},v+V{5.46,0.,14.},v+V{3.,s*.46,21.},
                  v+V{.03,s,26.},v+V{-.71,s*1.2,38.},v+V{-.51,s*1.2,41.}},.44,RIB);
        }
        strip(root+Z*2.,13.,11.52,4.1,Slate,.86);
    }
}
inline void alliedYard(){
    foundation(true);
    apron({9.,10.2,3.02},25.1,20.72,false,true);
    vault({10.,-10.,3.},34,40,16.4,0,false,true);
    crane({-18.,22.,3.},0,32.);
    workshop({-19.,-12.,3.},19.5,30,13,0,false);
    sweptIntakes({-23,-13,3});
    for(double k:sides)fanUnit({-14.,-12.+k*6.61,17.1},4.68);
    flag({-7,-24,3},43.,14.35,true);
    Part d(Trim);
    for(int i=0;i<3;i++)crate({27.36,13.4+i*5.91,3},4.56,i%2?int(TEAM):int(Slate));
    for(double k:sides){
        V a={28.47,-20.4+k*9.,3.};
        pipe(a,a+Z*7.,.72,PIPE);pipe(a+Z*7.,a+Z*9.+Y*2.,.72,PIPE);
        pipe(a+Z*9.+Y*2.,a+Z*9.+Y*8.38,.72,PIPE);
        pipe(a+Z*9.+Y*8.38,a+X*(-3.)+Z*9.+Y*8.38,.72,PIPE);
    }
    guard({-26,31,3},{-10,31,3});grate({-18,32,3.07},15,1.87,23);
    // A small service deck between the lifting tower and the intakes.
    strip({-19.,8.01,4.43},16.24,8.,2.84,Slate,.46);
    grate({-19.,8.01,5.95},15.47,7.22,18);
    guard({-26.61,4.54,6.12},{-26.61,11.71,6.12},STRIPE);
    for(double x:{-22.,-16.}){
        pipe({x,8.,6.},{x,8.,12.6},.88,PIPE);
        pipe({x,8.,12.6},{x,2.9,12.6},.88,PIPE);
        for(double z:{7.,11.6})column({x,8.,z},1.14,.45,SAFETY);
    }
}
inline void alliedFactory(){
    constexpr int f=0;
    foundation();
    V shop={1.,-1.,3.};
    vault(shop,43.,40.,16.,f,true);
    for(int j=0;j<4;j++)crate({-23.44,15.-j*5.2,3.},4.63,j==2?int(TEAM):int(IRON));
    guard({-26.,-9.,6.93},{-26.,17.,6.93},f==2?int(Brass):int(STRIPE));
    for(double k:sides){
        V a={1.+k*17.56,20.21,3.};
        pipe(a,a+Z*12.,.45,PIPE);pipe(a+Z*12.,a+X*(-1.46*k)+Z*14.,.45,PIPE);
        strip(a+Z*1.39,1.37,1.27,2.93,IRON);
    }
    apron({1.,19.,3.},30.,13.8,true,f==0);
    workshop({-2.,-26.,3.},41.,10.,16.,f,false);
    {
        chimneyPod({-23.,-23.,3.},7.22,23.,0);
        // Two armoured turbine housings break the long factory roofline.
        V crown=shop+Z*29.43;
        {Part z(Cap);
            strip(crown,15.8,37.6,2.91,Slate,2.2);
            for(double k:sides){
                V fan=crown+Y*(k*8.93)+Z*1.45;
                column(fan,8.11,1.46,TEAM,7.77);
                column(fan+Z*1.41,7.64,.82,STRIPE,7.07);
                fanUnit(fan+Z*2.17,6.93);
                V post=shop+V{19.23*k,20.66,0};
                shape({rect(post,6.32,10.,1.13),rect(post+Z*4,6.32,10.,1.13),
                       rect(post+Z*18.,4.16,4.56,.82)},TEAM);
                for(int j=0;j<3;j++)panel(post+V{0.,5.02,1.+j*1.09},4.84,.31,.61,STRIPE);
                panel(post+V{0.,2.62,16.},2.36,.69,1.31,LIGHT);
            }
        }
        flag({-22.,-23.,31.1},15.1,13.6,true);
    }
    for(int i=0;i<4;i++)crate({25.91,13.2-i*7.2,3.},5.22,i==1?int(TEAM):int(Slate));
    guard({27.7,-17.7,3.},{27.7,14.4,3.});
}
inline void bin(V p,int f,bool ore){
    int trim=trimMat(f);
    {Part a(Wall);
        for(double j:sides)for(double k:sides){
            V q=p+X*(k*9.36)+Y*(j*9.76);strip(q+Z*10.1,2.4,2.37,20.14,trim);strip(q+Z*2.71,3.51,3.41,5.34,CONCRETE);
            beam(q+Z*3.13,q-X*(k*17.93)+Z*16,1.01,1.3,TEAM);
        }
        shape({rect(p+Z*7.5,8.6,8.6,.54),rect(p+Z*19.1,21.76,21.76,.58)},f==1?int(Copper):int(Brass));
        for(int i=-2;i<=2;i++)for(double k:sides){
            beam(p+V{i*1.93,k*4.32,7.5},p+V{i*4.92,k*11.,19.2},.75,.77,trim);
            beam(p+V{k*4.32,i*1.93,7.5},p+V{k*11.,i*4.92,19.2},.75,.77,trim);
        }
        strip(p+Z*19.38,22.85,22.85,1.37,trim);panel(p+Z*20.15,21.41,21.41,.24,SEAL);
    }
    Part a(Cap);
    for(double k:sides){
        guard(p+V{-10.97,10.97*k,20.1},p+V{10.97,10.97*k,20.1},Brass);
        guard(p+V{10.97*k,-10.97,20.1},p+V{10.97*k,10.97,20.1},Brass);
    }
    if(ore)for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++){
        double z=20.3+max(0.,6.-hypot(double(i),double(j))*1.98)+.82*sin(i*42.+j*2.);
        V q=p+V{i*2.7+.62*cos(i*13+j),j*2.64+.46*sin(i-j*91),z};
        pipe(q-Z*6,q+V{.47*sin(i*3.),.37*cos(j*7.),1.4+.55*cos(i*9+j)},2.83,
             f==2?((i+j)%3?int(Lime):int(Prism)):((i+j)%3?int(STRIPE):int(AMBER)),5,.59);
    }
}
inline void refinery(int f){
    foundation();
    apron({-4,12.7,3.},23.6,19.03,true,f==0);
    V shop={-6.,-3.,3.};
    if(f==1)foundry(shop,22.,29.,13.72,true);else vault(shop,23.,31.,10.1,f,true);
    for(int i=0;i<2;i++){
        V c={-24.6,-19.6+i*18.,3.};
        stackTower(c,5.44,36.+4*i,f);
        for(double z:{12.,15.}){
            pipe(c+X*4.35+Z*z,c+X*9.3+Z*z,1.13,PIPE);
            pipe(c+X*9.3+Z*z,c+X*11.+Z*(z-1.68),1.13,PIPE);
        }
    }
    bin({18.47,-16.,3.},f,true);
    {Part g(Wall);
        V a={9.7,5.,9.},b={17.8,-12.,25.6};
        beam(a,b,6.33,1.2,IRON);
        for(double k:sides)beam(a+X*(k*3.21)+Z*.53,b+X*(k*3.21)+Z*.53,.59,.79,STRIPE);
        for(int j=0;j<12;j++)panel(a+(b-a)*(j/12.)+Z*.82,5.79,.79,.58,RIB);
    }
    workshop({17.3,13.,3.},18.62,16.7,9.55,f,true);
    if(f==2)chimneyPod({-23.,17.,3.},7.52,12.,f);
    else for(int i=0;i<3;i++)crate({-24.,9.11+i*6.3,3.},5.5,i?int(TEAM):int(IRON));
    if(f==0)for(int j=-1;j<=1;j++){
        V q={-6.,j*5.-5.,22.08};column(q,2.17,1.07,IRON);
        column(q+Z*1.01,1.73,.53,RIB);
    }
    for(double k:sides){
        V a={-6.+k*3.41,2.78,20.78};
        pipe(a,a+Y*4.7,.91,PIPE);pipe(a+Y*4.7,a+Y*6.91-Z*2.22,.91,PIPE);
        pipe(a+Y*6.91-Z*2.22,a+Y*6.91-Z*7.42,.91,PIPE);
    }
    flag({8.,-27.,3.},36.,13.,true);
}
inline void energyStem(V p,double h,double r,int f){
    int shell=wallMat(f),trim=trimMat(f);
    {Part a(Wall);column(p,r*1.12,4.1,IRON,r*.99);column(p+Z*4,r,h*.42,shell,r*.78);
        column(p+Z*(4+h*.42),r*.8,h*.38,f==0?int(AMBER):f==1?int(Copper):int(Jade),r*.83);
        for(int i=0;i<10;i++){
            V u=radial(i*TAU/10);
            pipe(p+u*r+Z*4.7,p+u*(r*.79)+Z*(4+h*.42),.37,trim);
            pipe(p+u*(r*.79)+Z*(3.94+h*.42),p+u*(r*.87)+Z*(4+h*.79),.28,trim);
        }
        column(p+Z*(3.4+h*.42),r*.91,2.01,TEAM);
    }
    Part c(Cap);V a=p+Z*(3.25+h*.80);
    column(a,r*.963,1.87,trim);column(a+Z*1.82,r*.82,1.35,shell,r*.65);
    column(a+Z*3.13,r*.61,.23,f==2?int(Lime):int(SEAL));
    if(f==0){
        column(a-Z*1.18,r*1.04,2.22,TEAM,r*1.10);
        column(a+Z*1.02,r*1.10,1.13,Nickel,r*1.06);
        column(a+Z*2.14,r*1.04,1.57,TEAM,r*.84);
        column(a+Z*3.69,r*.76,.4,Slate);
        column(a+Z*4.07,r*.51,.44,STRIPE);
        for(int i=0;i<3;i++)column(p+Z*(h*.42+8.4+3.52*i),r*.854,.61,STRIPE);
    }
}
inline void alliedPower(){
    foundation();
    {
        V p={0.,0.,3.};
        column(p,26,4,IRON);column(p+Z*3,23,11,Nickel,18.);
        column(p+Z*13,19,2.5,TEAM);column(p+Z*15.48,17,.7,SEAL);
        column(p+Z*16,15.9,1.22,SAFETY);
        for(int j=0;j<3;j++){
            V u=radial(TAU*(j+.5)/3.-.37);
            V at=p+u*22.8+Z*8.61;
            pipe(at-u*2.38,at+u*.86,5.41,Slate,12);
            pipe(at+u*.85,at+u*1.36,4.74,TEAM,12);
            V v=Z.cross(u),q=at+u*1.7;
            beam(q+v*.96+Z*3.86,q-v*1.32-Z*.23,.64,1.44,STRIPE,u);
            beam(q-v*1.82,q+v*1.72,.64,1.07,STRIPE,u);
            beam(q+v*1.32+Z*.23,q-v*.96-Z*3.86,.64,1.44,STRIPE,u);
        }
        {Part a(Bob,p);dome(p+Z*17,13.86,11.9,AMBER,STRIPE,false);}
        for(int i=0;i<3;i++)energyStem(p+radial(TAU*i/3.-.37)*19.7,40.,8.1,0);
        for(int i=0;i<3;i++)for(int j=0;j<3;j++){
            V u=radial(TAU*(i+.44)/3+j*.096);
            pipe(p+u*25.+Z*3,p+u*19.+Z*14,.72,PIPE);
        }
    }
}
inline void barracks(int f){
    foundation();
    if(f==0){
        for(double k:sides){
            V wing={k*14.67,-4.,3.};
            vault(wing,24.3,43.,12.3,0);
            V front=wing+Y*23.;
            for(int j=0;j<4;j++)strip(front+V{0.,7.-j*2.,.44+j*.62},16.7,3.11,.92,Nickel);
            strip(front+Z*6.25,13.31,2.,12.55,Slate);
            for(double s:sides){
                panel(front+V{s*2.55,1.2,6.42},4.86,.44,8.11,TEAM);
                panel(front+V{s*2.55,1.47,8.55},3.75,.17,2.43,Glaze);
                panel(front+V{s*.81,1.55,5.31},.41,.38,1.7,STRIPE);
            }
            strip(front+V{0.,1.86,11.04},15.47,6.32,1.17,TEAM);
            panel(front+V{0.,5.07,11.01},14.41,.32,.65,IVORY);
        }
        stackTower({1.,-23.,3.},4.15,32.,0);
        flag({1.,-23.,35.61},16.62,16.7,true);
    }else if(f==1){
        workshop({0.,-3.,3.},46.,42.,22.,1,false);
        shutter({0.,18.62,3.},22.,17.,1);apron({0.,20.,3.},25.,11.);
        {Part k(Cap);
            // Monumental bronze clenched hand on a banded stone pedestal.
            V p={0.,-5.,26.};
            column(p,16.,4.,Sandstone,14.7,12);
            column(p+Z*3.65,13.,2.1,TEAM,-1,12);
            pipe(p+Z*5,p+V{-2.,0,22.},9.,Copper,10,11.31);
            box(p+V{0.,0.,24.},23.,15.,15.,Copper,3.02,1.23);
            for(int i=0;i<4;i++){
                V a=p+V{-8.43+i*5.56,3.82,28.-.52*abs(i-1)};
                box(a,5.64,10.8,11.28,Copper,1.45,.91);
                box(a+Y*3.33-Z*4.08,5.46,5.35,6.,Tarnish,1.19,.88);
            }
            beam(p+V{11.,8.,19.},p+V{-1.4,10.,25.},6.2,5.3,Copper,Y);
        }
        for(double k:sides)stackTower({k*24.,-20.,3.},4.,28.,1);
    }
}
inline void lattice(V p,double h,double w,int mat=IRON){
    for(double k:sides)for(double j:sides){
        V r=X*k+Y*j;
        beam(p+r*w,p+r*(w*.28)+Z*h,1.1,1.12,mat);
        for(int i=0;i<5;i++){
            double a=(1.-.144*i)*w,b=a-.144*w;
            V dir=(i%2)?X*k-Y*j:r;
            beam(p+dir*a+Z*(h*i/5.),p+(X*k*2.-dir)*b+Z*(h*(i+1)/5.),.49,.47,RIB);
        }
    }
    for(int i=0;i<=5;i++)strip(p+Z*(h*i/5.),w*(2.-.288*i)+1.,w*(2.-.288*i)+1.,.78,i%2?int(TEAM):mat);
}
inline void aerial(V p,double r,int f){
    Part a(Dish,p);
    V u=V{.36,.73,.58}.unit(),x=Z.cross(u).unit(),y=u.cross(x);
    pipe(p-Z*4,p,2.2,IRON,14);
    pipe(p,p+u*(r*.32),r*.16,trimMat(f),20,r*.74);
    pipe(p+u*(r*.32),p+u*(r*.51),r*.74,Nickel,26,r);
    pipe(p+u*(r*.51),p+u*(r*.56),r,IVORY,26,r*.77);
    if(f==1){
        rim(p+u*(r*.51),r,1.29,TEAM,26,x,y);
        rim(p+u*(r*.56),r*.8,.54,Brass,26,x,y);
    }else rim(p+u*(r*.52),r,.37,trimMat(f),26,x,y);
    for(int i=0;i<4;i++){
        V v=x*cos(i*TAU/4)+y*sin(i*TAU/4);
        pipe(p+u*(r*.56)+v*(r*.73),p+u*(r*1.13),.28,IRON);
    }
    pipe(p+u*r,p+u*(r*1.19),r*.114,TEAM,12);
}
inline void comms(int id,int f){
    foundation();
    if(id==314){
        column({0,0,3},22,7,IRON,17);column({0,0,10},17.,9.,TEAM,12.);
        lattice({0.,0.,18.},38.,8.2);
        for(int j=0;j<4;j++)column({0,0,46.+j*3.55},11.-j,1.1,j%2?int(TEAM):int(Nickel));
        spire({0.,0.,56.},12.,Nickel);
    }else if(id==320){
        workshop({1.,-1.,3.},48.,45.,17.,0,false);
        for(double k:sides)energyStem({21.*k,-16.,10.},23.,7.,0);
        dome({0.,5.,21.},13.7,10.8,Glaze,Nickel,false);
        for(int j=0;j<3;j++)rim({0.,5.,27.+j*1.3},14.58-j*.7,.46,SIGNAL);
        shutter({1.,22.,3.},21.,13.,0);
    }else{
        workshop({-6.,-4.,3.},34.,38.,14.7,f,true);
        workshop({18.,7.,3.},16.,34.,11.,f);
        V p={-7.,-11.,18.};
        double height=id==333?23.:id==371?15.:8.;
        lattice(p,height,7.87);aerial(p+Z*(height+4.),id==313?18.71:id==333?18.94:14.31,f);
        if(id==371)aerial({17.,13.,19.},8.19,3);else flag({20.,-7.,14.},16.);
        for(int j=0;j<3;j++)crate({-14.+j*6.,21.,3.},5.17);
    }
}
inline void pad(V p,double r,int f,bool cross){
    Part a(Base);column(p,r,.77,IRON,-1,24);column(p+Z*.72,r*.921,.34,DECK,-1,24);
    rim(p+Z*1.11,r*.81,.18,STRIPE);
    for(double k:sides){
        if(cross)panel(p+Z*1.15+X*(k*r*.31),r*.17,r*.95,.16,IVORY);
        else panel(p+Z*1.15+X*(k*r*.34),r*.28,r*1.54,.27,LOUVER);
        for(double j:sides)column(p+V{r*.67*k,r*.67*j,.79},.43,.5,f==2?int(Prism):int(LIGHT),-1,8);
    }
    if(cross)panel(p+Z*1.18,r*.53,r*.165,.17,IVORY);
}
inline void depot(int f,bool outpost=false){
    foundation();
    pad({0.,5.,3.},24.79,f,false);
    workshop({0.,-23.5,3.},39.,12.,10.85,f,false);
    for(double k:sides){
        V p={24.1*k,-4.,3.};
        strip(p+Z*5.5,7.7,31.,11.1,wallMat(f));
        panel(p+Z*11.39,8.3,32.5,1.38,TEAM);
        for(int i=-1;i<=1;i++)fanUnit(p+Y*(i*9.)+Z*12.09,3.23);
        for(int i=-1;i<=1;i++)beam(p+Y*(i*5.)+Z*9.,p+Y*(i*5.)+Z*3.-X*(k*6.),1.18,1.32,STRIPE);
    }
    if(outpost){lattice({-10.,-23.,14.},16.,4.6);aerial({-10,-23,33.},7.,3);flag({11.,-24.,14.},16.);}
    else if(f==1)crane({-20.,-20.,3.},1,23.);
    else if(f==2)chimneyPod({0.,-21.,9.},8.,11.,2);
    else for(double k:sides)guard({k*17.,-17.,14.8},{k*4.,-17.,14.8},STRIPE);
}
// The two Air Command variants use the same 3 x 2 footprint. One map cell
// projects to (30,15), so a local step is 30*sqrt(2) before the 45-degree
// turn. The four dock offsets are (0,+/-0.5) and (1,+/-0.5) cells.
inline void airCommand(bool american){
    constexpr double pitch=42.42640687119285/(5.*26.25/97.);
    {Part floor(Floor);
        box({0,0,1.28},93.,61.7,2.56,CONCRETE,2.5,.31);
        strip({0,0,2.59},92.1,60.81,.85,APRON,2.37);
        for(double k:sides){
            for(int i=-5;i<=5;i++)panel({i*7.7,29.77*k,3.04},7.61,.88,.23,PATCH);
            for(int j=-3;j<=3;j++)panel({45.16*k,j*7.67,3.04},.88,7.51,.23,PATCH);
        }
    }
    for(double k:sides)for(int row=0;row<2;row++){
        V p={row*pitch,k*pitch*.5,3.};
        pad(p,13.35,0,true);
        for(int j=-1;j<=1;j++)panel(p+V{j*2.69,k*13.36,.33},1.12,1.81,.23,IVORY);
    }
    // All tall scenery stays in the free column alongside the apron.
    V q={-31.2,-15.9,3.};
    workshop({-31.,10.,3.},22.,34.9,11.2,0,false);
    column(q,8.15,3.14,Slate,7.32,12);
    column(q+Z*3.1,6.13,19.2,Nickel,4.86,10);
    column(q+Z*21.84,5.28,3.09,TEAM,8.42,10);
    column(q+Z*24.73,8.,5.,Glaze,9.02,10);
    column(q+Z*29.53,9.1,1.61,IRON,-1,10);
    for(int j=0;j<10;j++)pipe(q+radial(j*TAU/10)*8.+Z*25.,q+radial(j*TAU/10)*9.+Z*30.,.23,PIPE);
    aerial(q+Z*35.,6.55,0);
    flag({-41.,22.,14.},american?24.:14.5);
    Part roof(Cap);
    for(double k:sides){
        V p={-31.+k*6.3,9.4,15.};
        beam(p-Y*10.,p+Y*8.+Z*4.,3.97,3.54,TEAM);
        for(int j=0;j<4;j++)panel(p+V{0.,-6.+j*4.,2.86+j*.87},3.14,1.3,.71,Nickel);
    }
    if(american){
        lattice({-31.,9.,14.},11.,3.91);
        spire({-31.,9.,25.},9.12,Nickel);
    }else fanUnit({-31.,9.,14.4},4.2);
}
inline void civilAirfield(){
    constexpr int f=3;foundation();
    workshop({-4.,-23.,3.},45.,13.,12.,f,false);
    {
        vault({-14.,4.,3.},25.,31.,10.8,0,true);
        panel({15.,6.,3.18},24.,47.,.32,ASPHALT);
        for(int j=-3;j<=3;j++)panel({15.,6.+j*6.,3.41},.87,3.6,.25,IVORY);
        for(int i=0;i<6;i++)panel({7.4+i*2.9,26.,3.46},1.17,5.4,.26,IVORY);
    }
    V q={21.,-22.,3.};
    column(q,5.2,22.3,Nickel,4.14,10);
    column(q+Z*21.84,5.28,3.09,TEAM,8.42,10);
    column(q+Z*24.73,8.,5.,Glaze,9.02,10);
    column(q+Z*29.53,9.1,1.61,IRON,-1,10);
    for(int j=0;j<10;j++)pipe(q+radial(j*TAU/10)*8.+Z*25.,q+radial(j*TAU/10)*9.+Z*30.,.23,PIPE);
    aerial(q+Z*35.,6.55,f);flag({-24.,-25.,15.},14.5);
}
inline void dock(int f){
    // Keep the slipway open. Marine structures use three concrete pontoons.
    {Part p(Floor);strip({0.,-22.,3.},66.,20.,6.,APRON);
        for(double k:sides){
            strip({k*25.,8.,3.},15.6,45.,6.,CONCRETE);
            panel({k*25.,8.,6.14},14.7,44.57,.43,DECK);
            for(int i=0;i<8;i++){
                V p={k*17.31,-8.+i*5.,6.52};
                post(p);panel(p-Z*2.2,.8,2.55,4.,RUBBER);
            }
        }
    }
    workshop({0.,-21.,6.},34.,16.,12.,f);
    size_t start=m.v.size();crane({23.,-18.,6.},f,27.);
    for(size_t j=start;j<m.v.size();j++){
        auto &v=m.v[j];v.x=46.-v.x;v.y=-36.-v.y;v.nx=-v.nx;v.ny=-v.ny;
        if(v.part==Boom){v.px=46.-v.px;v.py=-36.-v.py;}
    }
    if(f==0){lattice({-24.,-22.,6.},26.,5.5);aerial({-24.,-22.,36.},8.5,0);}
    if(f==1)stackTower({-24.,-22.,6.},6.,42.,1);
    if(f==2){
        chimneyPod({-24.,-21.,6.},7.,21.,2);
        for(int j=0;j<3;j++)for(int i=0;i<12;i++){
            auto a=[&](int k){double t=TAU*k/24;return V{21.*cos(t),j*7.-11.,6.+18.*sin(t)};};
            beam(a(i),a(i+1),2.73,2.11,j?int(Plum):int(TEAM),Y);
        }
    }
    for(double k:sides)for(int j=0;j<3;j++)crate({k*26.,8.+j*7.,6.51},5.77,j==1?int(TEAM):int(IRON));
}
inline void perimeter(int id,int f){
    if(id==321){
        for(int j=0;j<4;j++)for(int i=-3;i<=3;i++){
            V p={i*9.46+(j%2?1.76:-1.76),0.,1.91+j*3.68};
            box(p,9.68,13.74,4.37,Canvas,1.72,1.37);
            for(double k:sides)pipe(p+X*(3.12*k)-Y*5.4+Z*1.66,p+X*(3.12*k)+Y*5.4+Z*1.66,.25,STONE,5);
        }
        return;
    }
    if(id==322){
        for(double k:sides){
            V p={k*22.,0.,3.};
            strip(p-Z*1.5,21.3,35.,3.,APRON);workshop(p,19.,31.,20.,3,false);
            panel(p+Z*21.3,19.,28.,.91,TEAM);
        }
        panel({0.,0.,4.1},30.,3.,3.7,IVORY);
        for(int j=-3;j<=3;j++)beam({j*3.-.74,1.57,2.38},{j*3.+.74,1.57,5.93},1.3,.32,RED,Y);
        return;
    }
    for(double k:sides){
        V p={k*26.,0.,0.};
        strip(p+Z*14.,13.5,18.2,28.,CONCRETE,1.54);
        strip(p+Z*27.83,14.39,18.95,2.5,TEAM);
        panel(p+Z*3.11,14.67,19.17,5.76,IRON);
        for(double j:sides){
            V a=p+Y*(9.24*j);
            panel(a+Z*18.,8.54,.56,12.63,trimMat(f));
            for(int u=-3;u<=3;u++)panel(a+Y*(j*.41)+Z*(18.+1.41*u),7.63,.54,.64,RIB);
        }
        if(f==2)spire(p+Z*29.,9.17);
        else strip(p+Z*29.32,13.84,17.81,1.61,trimMat(f));
    }
    strip({0.,0.,11.1},44.,11.73,22.2,f==1?int(Brick):f==0?int(CONCRETE):int(Plum));
    strip({0.,0.,22.3},44.,13.6,2.16,TEAM);
    for(int i=-2;i<=2;i++){
        strip({i*7.6,0.,11.8},1.68,12.14,21.84,trimMat(f));
        if(f==2)spire({i*7.6,0.,23.45},3.16);
        if(f==1)for(double k:sides)beam({i*7.6-2.96,k*6.,4.},{i*7.6+2.96,k*6.,20.},.81,1.15,IRON,Y);
    }
}
inline void roundBase(int f,int n=24){
    {Part b(Floor);column({},32.2,3.74,CONCRETE,31.56,n);column({0,0,3.74},30.45,1.52,APRON,-1,n);}
    {Part b(Base);
        column({0,0,5.12},27.41,4.22,trimMat(f),25.39,n);column({0,0,9.18},25.91,1.62,TEAM,-1,n);
        column({0,0,10.76},24.62,.31,IRON,-1,n);column({0,0,11.03},22.73,.28,DECK,-1,n);
        for(int j=0;j<18;j++){
            V u=radial(j*TAU/18),v=Z.cross(u);
            panel(u*21.31+Z*11.26,6.27,2.78,.44,j%3?int(RIB):int(TEAM),v,u);
            column(u*22.23+Z*11.52,.47,.37,IRON,-1,6);
            panel(u*26.9+Z*5.64,5.91,1.16,.5,LINK,v,u);
        }
    }
    for(int j=0;j<12;j++){
        V u=radial(j*TAU/12);column(u*29.37+Z*5.26,.62,.87,RIB,-1,8);
        panel(u*25.8+Z*8.18,3.73,1.27,4.17,IRON,Z.cross(u),u);
    }
}
inline void defense(int id,int f){
    roundBase(f,id==315?12:20);
    if(id==316||id==340||id==375){
        column({0,0,10.},24.,12.,f==1?int(Brick):int(CONCRETE),21.,10);
        column({0,0,19.},22.2,4.41,SEAL,-1,10);
        for(int i=0;i<10;i++){
            V u=radial((i+.5)*TAU/10);
            panel(u*21.2+Z*21.,3.74,2.74,7.,trimMat(f),Z.cross(u),u);
            if(id==340)panel(u*22.15+Z*15.,6.61,1.37,3.76,TEAM,Z.cross(u),u);
        }
        Part a(Cap);column({0,0,23.17},23.6,3.44,TEAM,22.,10);
        column({0,0,26.45},20.66,3.21,trimMat(f),13.11,10);
        if(id==375)dome({0,0,29.58},9.84,6.39,Jade);
        else if(id==340)flag({-4.,-4.,29.},15.1,10.62);
        else fanUnit({0.,0.,29.74},7.55);
        return;
    }
    if(id==312||id==334||id==355){
        double h=id==355?67.:id==334?55.:61.;
        column({0,0,10.6},17.,h*.68,wallMat(f),8.);
        column({0,0,18.8},16.68,2.71,TEAM);
        for(int i=0;i<6;i++){
            V u=radial(i*TAU/6.);
            beam(u*21.+Z*10.7,u*8.37+Z*(h*.83),2.13,2.41,trimMat(f));
        }
        Part a(Cap);
        if(id==334){
            for(int i=0;i<7;i++)column({0.,0.,37.+i*3.08},13.17-i*.63,2.,i%2?int(Copper):int(SIGNAL));
            oval({0.,0.,62.},{8.46,8.46,8.46},RIB,18);rim({0.,0.,61.4},8.49,.52,SIGNAL);
        }else if(id==312){
            for(int i=0;i<3;i++){
                V u=radial(i*TAU/3.);
                pipe(u*9.+Z*43.,u*11.1+Z*61.,3.,Nickel,10,2.21);
                pipe(u*11.1+Z*61.,u*7.39+Z*72.,2.4,TEAM,9,1.18);
            }
            Part t(Bob,{0.,0.,59.});column({0,0,48.},.47,11.,SIGNAL,8.3,6);column({0,0,59.},8.3,12.,Glaze,.34,6);
        }else{
            for(int i=0;i<4;i++)spire(radial(i*TAU/4.)*9.04+Z*48.,23.);
            column({0.,0.,51.},13.61,3.4,Brass,12.);oval({0.,0.,62.},{11.1,11.1,13.3},Prism,22);
            Part t(Halo,{0,0,62});rim({0,0,62},15.,.79,Brass,28,X,(Y+Z*.53).unit());
        }
        return;
    }
    column({0.,0.,10.52},18.,8.,wallMat(f),14.28);
    column({0.,0.,17.81},15.4,2.77,IRON);column({0.,0.,20.4},13.82,2.11,TEAM);
    Part t(Turn);
    V p={0.,0.,24.};
    if(id==308){
        strip(p,24.,17.,7.,Nickel);
        for(double k:sides){
            V c=p+Y*(k*9.52)+Z*8.;
            V x=(X+Z*.53).unit();
            box(c,29.,12.,14.17,Slate,1.29,.42,x,Y);
            for(double s:sides)for(double j:sides){
                V q=c+Y*(s*2.76)+x.cross(Y)*(j*3.11)+x*14.25;
                pipe(q-x*.13,q+x*.34,2.27,RIB,10);
                pipe(q+x*.32,q+x*.61,1.76,SEAL,10);
            }
            for(double s:sides)panel(c+x*(s*9.),1.31,12.56,14.58,TEAM,x,Y);
        }
    }else{
        bool large=id==315;int n=id==349?7:id==338?2:1;
        strip(p+Z*4.1,large?32.:21.,large?26.:18.,12.57,f==2?int(Plum):int(IRON),2.31);
        for(double s:sides){
            V q=p+Y*((large?13.:9.)*s);
            panel(q+Z*4.51,large?24.:14.,1.16,6.44,trimMat(f));
            panel(q+Y*(s*.76)+Z*4.51,11.3,.42,4.9,SEAL);
            for(int j=-3;j<=3;j++)panel(q+Y*(s*1.11)+Z*4.51+X*(j*1.38),.57,.66,4.32,RIB);
            strip(p+X*(large?-9.72:-6.46)+Y*(s*5.13)+Z*10.98,5.13,3.08,1.06,RIB);
        }
        strip(p+Z*9.43,large?33.:21.57,large?27.:18.47,2.12,TEAM);
        column(p+Z*10.41,6.5,1.48,IRON);
        for(int j=0;j<n;j++){
            V q=p+Z*6.+(n==7?Y*(3.64*cos(j*TAU/n))+Z*(3.64*sin(j*TAU/n)):Y*((j-(n-1)*.5)*8.));
            V x=(X+Z*(id==338?.97:id==349?.49:.15)).unit();
            double len=large?41.:id==331?23.:31.,r=large?3.31:n==7?1.11:2.11;
            pipe(q+x*5.,q+x*len,r,IRON,12,r*.76);
            pipe(q+x*(len-3.),q+x*len,r*.91,RIB,10);
            pipe(q+x*len,q+x*(len+.13),r*.57,SEAL,10);
        }
        if(n==7)for(double s:{12.,24.})pipe(p+Z*6.+V{1,0,.49}.unit()*s,p+Z*6.+V{1,0,.49}.unit()*(s+1.62),5.58,Brass,12);
    }
}
inline void labs(int id){
    foundation();
    if(id==339||id==317||id==356||id==366){
        if(id==356){
            workshop({0.,-15.,3.},45.,23.,16.,2);
            strip({0.,10.,7.},41.,26.,8.,IRON);
            for(double k:sides){
                V p={k*8.7,10.,11.};Part t(Spool,p);
                pipe(p-Y*12.,p+Y*12.,7.26,SEAL,18);
                for(int j=-4;j<=4;j++)pipe(p+Y*(j*2.6-.79),p+Y*(j*2.6+.79),8.56,k>0?int(Brass):int(RIB),10);
            }
            for(double k:sides)energyStem({k*24.,8.,3.},19.,4.77,2);
            apron({0.,23.,3.},29.,9.38,true);
        }else if(id==317){
            bin({-15.,-12.,3.},0,true);bin({14.,-12.,3.},0,true);
            workshop({0.,12.,3.},45.,17.,12.,0);
            for(double k:sides)energyStem({k*14.,12.,15.},14.,4.72,0);
            flag({0.,-19.,3.},33.);
        }else{
            foundry({3.,-4.,3.},35.,37.,id==339?19.:13.,id==366);
            apron({3.,16.,3.},24.,16.,true);
            if(id==339)for(int i=0;i<3;i++)stackTower({-22.,i*12.-11.,3.},4.71,39.+i*2.8,1);
            else{crane({-22.,13.,3.},1,21.);flag({-22.,-22.,3.},31.);}
        }
        return;
    }
    if(id==306){
        workshop({0.,0.,3.},50.,39.,16.,0,false);
        for(int i=0;i<3;i++){
            V p={i*16.-16.,i==1?-10.:3.,19.};
            double h=i==1?40.:21.;
            strip(p+Z*(h*.5),14.,19.,h,Nickel,2.7);
            for(int j=0;j<3;j++){windowBand(p+Y*9.56+Z*(h-.6-j*4.68),12.,3.13,4);strip(p+Z*(h+.55-j*4.68),14.73,19.4,.65,TEAM);}
            strip(p+Z*(h+.74),15.,19.5,.83,IRON);
            if(i==1)spire(p+Z*h,12.52,Nickel);else fanUnit(p+Z*(h+1.13),4.67);
        }
    }else if(id==329){
        workshop({0.,-4.,3.},48.,40.,23.,1,false);chimneyPod({0.,-8.,25.},14.,15.,1);
        for(double k:sides){stackTower({21.*k,-15.,3.},5.41,43.,1);energyStem({k*18.,17.,3.},23.,6.37,1);}
        shutter({0.,16.51,3.},16.,17.,1);
    }else if(id==364||id==372){
        workshop({0.,-7.,3.},44.,33.,18.,3,false);workshop({-5.,15.,3.},29.,16.,10.,3);
        if(id==364){dome({0.,-5.,22.08},14.,10.53,Nickel,IRON,false);aerial({0.,-5.,35.},8.63,3);}
        else{chimneyPod({-10.,-6.,22.},6.74,13.,3);lattice({11.,-6.,22.},19.65,4.47);flag({16.,14.,3.},24.);}
    }else{
        workshop({0.,-8.,3.},49.,39.,19.,2,false);
        if(id==347||id==360){
            double h=id==360?31.:21.;
            chimneyPod({0.,-8.,21.},15.2,h,2);
            for(double k:sides){chimneyPod({k*21.,12.,3.},8.79,h,2);spire({k*22.,-23.,21.},h+10.);}
            if(id==360)for(int i=0;i<8;i++)panel({0.,15.+2.*i,9.8-.8*i},28.-i,2.65,1.49,Brass);
            else shutter({0.,12.,3.},19.,14.,2);
        }else{
            int count=id==351?2:3;
            for(int i=0;i<count;i++){
                V p={(i-(count-1)*.5)*(count==2?19.:13.7),-7.,22.};
                column(p,6.15,16.36,Jade);column(p,6.76,2.55,Brass);
                dome(p+Z*16.3,6.48,6.34,Jade,Brass,false);
                for(int k=0;k<4;k++)pipe(p+radial(k*TAU/4)*6.23,p+radial(k*TAU/4)*6.23+Z*16.,.37,Brass);
            }
            vault({0.,16.,3.},24.,20.,9.86,2);
        }
    }
}
inline void reactor(int f){
    foundation();workshop({-4.,18.,3.},45.,17.,12.,f,true);
    if(f==1){
        for(double k:sides){
            V p={k*14.,-8.,3.};
            column(p,13.5,6.,IRON,12.91);
            column(p+Z*5.94,12.9,18.,Sandstone,8.73);
            column(p+Z*23.91,8.73,11.,Sandstone,11.51);
            column(p+Z*28.,10.38,2.33,TEAM,11.);
            column(p+Z*34.78,11.93,1.61,RIB);
            column(p+Z*36.3,10.91,.29,SEAL);
            for(int i=0;i<12;i++)beam(p+radial(i*TAU/12)*13.1,p+radial((i+.54)*TAU/12)*12.21+Z*6.,.66,.88,PIPE);
        }
    }else{
        for(int j=-1;j<=1;j++)stackTower({j*17.,-12.,3.},6.15,39.+(j==0?5.:0.),1);
        for(int j=-2;j<=2;j++)pipe({j*6.,-9.,12.},{j*6.,17.,9.},1.84,PIPE,10);
        flag({19.,17.,16.},14.);
    }
}
inline void special(int id,int f){
    if(id==358||id==361||id==357||id==310||id==332||id==352||id==353||id==350||id==374){
        roundBase(f);
        int n=id==352?6:id==353?2:id==350?3:id==374?5:id==358?5:id==361?3:id==357?4:id==310?6:4;
        double h=id==352?47.:id==353?36.:id==350?31.:id==374?24.:id==358?31.:id==361?18.:id==357?25.:id==310?16.:22.;
        column({0.,0.,10.7},18.,h*.71,wallMat(f),11.);
        column({0.,0.,h*.71+10.6},12.4,2.56,trimMat(f));
        for(int i=0;i<16;i++){
            V d=radial(i*TAU/16);
            beam(d*18.21+Z*11.,d*11.47+Z*(10.+h*.71),1.16,1.17,trimMat(f));
            pipe(d*17.77+Z*12.31,d*15.81+Z*(11.+h*.23),.33,RIB);
        }
        for(int i=0;i<n;i++){
            V u=radial(i*TAU/n),p=u*20.+Z*10.76;
            if(id==361)lattice(p,12.+i*4.,3.1,Brass);
            else if(id==310||id==332||id==357)energyStem(p,h*.82,4.46,f);
            else{
                pipe(p,u*23.48+Z*(h+11.),4.3,Plum,10,2.6);
                pipe(u*23.48+Z*(h+11.),u*16.58+Z*(h+24.),2.62,Brass,10,1.02);
                pipe(u*23.67+Z*(h+9.),u*22.31+Z*(h+13.),3.02,TEAM,10);
            }
        }
        V center={0.,0.,h*.71+13.};
        if(id==361){grate(center,14.,11.,12);crane({-19.,8.,10.},2,21.);}
        else{
            int mat=id==357?int(Lime):id==332?int(RED):id==310?int(Glaze):int(Prism);
            if(id==310||id==332)dome(center,14.,13.41,mat,trimMat(f),false);
            else {Part a(Bob,center);oval(center+Z*11.,{10.,10.,12.},mat,24);}
            Part g(Halo,center);int layers=id==357?3:(id==358||id==350)?2:1;
            for(int j=0;j<layers;j++)rim(center+Z*(7.+5.1*j),15.41,.73,trimMat(f),28,X,(Y+Z*(j%2?.56:-.56)).unit());
        }
        return;
    }
    foundation();
    if(id==362){
        column({0.,2.,3.},23.,5.27,IRON);
        column({0.,2.,8.2},20.,1.61,SEAL);
        for(int i=0;i<12;i++){
            V u=radial(i*TAU/12);
            panel(u*22.5+Y*2.+Z*6.71,5.7,3.77,3.62,TEAM,Z.cross(u),u);
        }
        lattice({-14.,-15.,3.},47.,5.71);column({0.,2.,9.76},7.86,32.,Nickel);
        column({0.,2.,41.76},7.86,16.,TEAM,.51);
        for(int i=0;i<3;i++)beam({-14.,-15.,16.+i*11.},{0.,2.,16.+i*11.},1.33,1.24,Brass);
        workshop({-4.,-24.,3.},24.,9.,8.11,f,false);
    }else if(id==359){
        panel({0.,0.,3.28},37.,55.,.62,DECK);
        for(double s:sides){
            strip({23.*s,0.,10.1},12.71,51.,14.17,Plum);
            panel({23.*s,0.,17.62},13.57,51.91,1.37,TEAM);
            for(int i=-2;i<=2;i++)strip({23.*s,10.*i,18.76},11.,7.69,1.31,Brass);
        }
        strip({0.,-24.,8.31},39.,8.,10.71,Plum);
        apron({0.,19.,3.},28.,12.33);
    }else if(id==363){
        for(int i=0;i<8;i++)strip({0.,0.,5.+i*3.4},60.-i*5.,60.-i*5.,3.5,i%2?int(Tarnish):int(Sandstone));
        for(int j=0;j<18;j++)panel({0.,28.-j*1.32,4.+1.38*j},11.,2.46,1.58,Sandstone);
        workshop({0.,0.,30.},17.,15.,9.4,3,false);
        column({0.,0.,40.18},6.,10.41,Glaze,.64,6);
    }
}
inline void hospital(bool active){
    foundation();
    workshop({0.,-6.,3.},51.,30.,24.,3,false);
    for(double k:sides)workshop({k*20.,13.,3.},14.,23.,13.,3,true);
    shutter({0.,9.72,3.},15.41,9.,3);
    V p={0.,-6.,28.01};strip(p,22.,20.,1.48,IVORY);
    panel(p+Z*.91,15.,4.78,.48,RED);panel(p+Z*1.02,4.78,15.,.51,RED);
    panel({0.,9.77,18.31},10.,1.21,10.,IVORY);
    panel({0.,10.51,18.31},7.25,.63,2.41,RED);panel({0.,10.62,18.31},2.41,.56,7.25,RED);
    if(active){flag({21.,-17.,28.},15.);apron({0.,13.,3.},14.,17.);aerial({-15.,-13.,33.},6.39,3);}
    else for(int j=0;j<3;j++)crate({j*6.-6.,22.,3.},4.1,Canvas);
}
inline void derrick(){
    foundation();lattice({-13.,-8.,3.},48.,12.,IRON);
    for(int j=0;j<3;j++)energyStem({16.,-21.+j*9.,3.},12.,4.22,1);
    V p={3.,16.,3.};strip(p+Z*1.67,39.,12.,3.31,IRON);
    for(double k:sides)for(double t:sides)beam(p+X*(k*6.)+Y*(t*4.),p+Y*(t*2.)+Z*17.,1.54,1.71,TEAM);
    flag({-13.,-8.,51.},11.,9.);
    V pin=p+Z*17.;Part g(Pump,pin);
    strip(pin,30.,4.,2.68,Copper);
    pipe(pin+X*13.56-Y*2.61,pin+X*13.56+Y*2.61,4.66,IRON,13);
    strip(pin-X*13.-Z*2.71,4.44,6.26,7.38,TEAM);
    pipe(pin+X*16.5,pin+X*16.5-Z*10.13,.41,PIPE);
}
#include "faction_details.hpp"
#include "landmarks.hpp"
// The game projects local +X towards lower-right and +Y lower-left.
// The slot key resolves drawing only. It never replaces the native type.
inline void build(const char *id){
    m=Mesh();
    const Entry *e=nullptr;
    for(const auto& a:list)if(!strcmp(a.id,id)){e=&a;break;}
    if(!e)return;
    int f=e->family,i=e->slot;
    m.part=Wall;
    switch(i){
        case 311:weatherControl();break;
        case 335:commandSilo();break;
        case 300:alliedYard();break;
        case 323:sovietYard();break;
        case 341:yuriYard();break;
        case 301:alliedFactory();break;
        case 324:sovietFactory();break;
        case 342:yuriFactory();break;
        case 302:case 325:refinery(f);break;
        case 343:yuriRefinery();break;
        case 303:case 326:barracks(f);break;
        case 344:yuriBarracks();break;
        case 304:alliedPower();break;
        case 327:sovietPower();break;
        case 345:bioPlant();break;
        case 305:case 328:case 346:case 367:depot(f,i==367);break;
        case 306:case 317:case 329:case 339:case 347:case 351:case 356:
        case 360:case 364:case 366:case 372:case 376:labs(i);break;
        case 307:case 321:case 322:case 330:case 348:perimeter(i,f);break;
        case 308:case 312:case 315:case 316:case 331:case 334:case 338:
        case 340:case 349:case 355:case 375:defense(i,f);break;
        case 309:case 336:case 354:dock(f);break;
        case 313:case 314:case 320:case 333:case 371:comms(i,f);break;
        case 318:case 319:airCommand(i==319);break;
        case 369:civilAirfield();break;
        case 337:case 373:reactor(f);break;
        case 365:case 368:hospital(i==368);break;
        case 370:derrick();break;
        default:special(i,f);break;
    }
    factionDetails(i);
    bool forward=(i==301||i==302||i==323||i==324||i==325||i==342||i==343);
    bool boundary=(i==307||i==330||i==348||i==321);
    double scale=e->narrow?56./97.:1.;
    double sx=scale*(boundary?1.42:2.*e->x/(e->x+e->y));
    double sy=scale*(boundary?.95:2.*e->y/(e->x+e->y));
    // The four pad centers were authored at the native map pitch.
    if(i==318||i==319)sx=sy=1.;
    double sz=scale;
    if(i==358)sz*=.83;
    // Legacy 60..63 measures the platform diameter, unlike the square pads.
    if((i>=308&&i<=316&&i!=309&&i!=313&&i!=314)||i==331||i==332||i==334||i==338||
       i==340||i==349||i==350||i==352||i==353||i==355||i==357||i==358||i==361||i==374||i==375){
        sx*=1.22;sy*=1.22;
    }
    // A round collector must remain spherical across legacy narrow-pad scaling.
    if(i==311)sx=sy=sz=scale*1.13;
    if(i==316||i==340||i==375)sz*=.85;
    if(i==307||i==330||i==348||i==321)sz*=.88;
    for(auto& v:m.v){
        if(forward){
            std::swap(v.x,v.y);v.y=-v.y;
            std::swap(v.nx,v.ny);v.ny=-v.ny;
            std::swap(v.px,v.py);v.py=-v.py;
        }
        // A turning fan must fit its grille even after a rectangular
        // foundation stretches the housing. Keep its own radius circular.
        if(v.part==Fan&&sx!=sy){
            double radius=min(sx,sy);
            v.x=v.px+(v.x-v.px)*radius/sx;
            v.y=v.py+(v.y-v.py)*radius/sy;
            v.nx*=sx/radius;v.ny*=sy/radius;
        }
        v.x*=sx;v.y*=sy;v.z*=sz;v.px*=sx;v.py*=sy;v.pz*=sz;
        V n=V{v.nx/sx,v.ny/sy,v.nz/sz}.unit();v.nx=n.x;v.ny=n.y;v.nz=n.z;
    }
    m.part=0;m.joint={};
}
}
