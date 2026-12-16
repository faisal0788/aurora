// Offline art pass for the 17 hand-edited Preview 1 hulls. Read their actual
// surfaces and append editable solids. Neither the renderer nor the ordinary
// Blender export path runs this tool. The input stays untouched.
#include "../library.hpp"
#include <filesystem>
#include <iostream>
namespace refit {
using namespace fleet;
using accent::Velvet;
using accent::Gilt;
using accent::Lens;
using accent::ArcGlass;
size_t original;
static V point(size_t i){auto v=m.v[i];return {v.x,v.y,v.z};}
// Sample the upper fixed shell, excluding spinning and turning parts.
// Embed each support slightly so it stays seated after GPU quantisation.
static V seat(double x,double y,double sink=.26){
    double z=-1.e6;
    for(size_t k=0;k<original;k+=3){
        if(m.v[k].part!=0)continue;
        V a=point(k),b=point(k+1)-a,c=point(k+2)-a;
        double det=b.x*c.y-c.x*b.y;
        if(abs(det)<1.e-7)continue;
        double u=((x-a.x)*c.y-(y-a.y)*c.x)/det;
        double v=((y-a.y)*b.x-(x-a.x)*b.y)/det;
        if(u>=-1e-6&&v>=-1e-6&&u+v<=1.000001)z=max(z,a.z+u*b.z+v*c.z);
    }
    if(z< -100.)throw std::runtime_error("Missing surface at "+to_string(x)+","+to_string(y));
    return {x,y,z-sink};
}
static void rail(double x,double y,double end,int count,double height,int mat){
    V last{};
    for(int j=0;j<=count;j++){
        V foot=seat(x+(end-x)*j/count,y),top=foot+Z*height;
        bar(foot,top,.156,mat);
        if(j){
            bar(last,top,.18,mat);
            bar(last-Z*(height*.42),top-Z*(height*.42),.093,HUB);
        }
        last=top;
    }
}
static void sweep(double x,double y,double h,int dye){
    V a=seat(x,y),axis=a+Z*h;
    tube(a,axis,.46,HUB,10,.29);
    button(axis-Z*.49,.85,.47,STEEL);
    Joint joint(25,axis);
    p(axis+Z*.49,1.24,6.64,1.42,dye,.34);
    for(double s:sides)slab(axis+V{.63*s,0,.46},.17,4.91,.77,WINDOW);
}
static void hover(){
    // Give each lift fan its own spindle and leave the turning group free.
    for(double x:{-8.91,7.08})for(double s:sides){
        V centre={x,12.16*s,10.32};
        button(centre-Z*.73,3.57,.47,GRILLE,16);
        ring(centre,X,Y,3.91,.51,TEAM,20);
        ring(centre+Z*.23,X,Y,3.53,.216,STEEL,20);
        Joint joint(28,centre);
        for(int j=0;j<5;j++){
            V a=course(TAU*j/5);
            slab(centre+a*1.87,2.67,.869,.27,STEEL,a,Z.cross(a));
        }
        button(centre+Z*.23,.86,.72,IVORY);
    }
    for(double s:sides){
        V a=seat(7.84,4.31*s);
        tube(a,a+X*2.21,.69,LINK,12);
        tube(a+X*2.19,a+X*2.49,.56,ArcGlass,10);
        grate(seat(-7.96,s*3.67,-.14),5.12,2.06,5);
    }
    Joint head(1);
    for(double s:sides){
        box({-1.29,3.47*s,13.78},6.1,1.66,2.51,TEAM,.63,.31);
        slab({-.14,4.36*s,13.9},2.72,.28,.54,LIGHT);
    }
}
static void psychic(){
    for(double s:sides){
        for(int j=0;j<3;j++){
            V a=seat(-23.92+4.51*j,6.91*s,.69);
            V q=a+V{-2.72,1.27*s,6.24-1.29*j};
            tube(a,q,1.74,Velvet,12,.46);
            tube(q-Z*.39,q+Z*.82,.517,Gilt,9,.16);
        }
        V a=seat(18.43,6.29*s),b=seat(8.84,9.21*s);
        line({a,a+Z*.62,b+Z*1.52,b},.59,Velvet);
        bar(a+Z*1.17,b+Z*2.07,.17,Gilt);
        bead(b+Z*1.75,{1.84,.99,1.11},Lens);
    }
    {
        V c=seat(-16.19,0);
        ring(c+Z*.41,X,Y,2.82,.43,Gilt,18);
        bead(c+Z*.39,{2.65,2.65,1.27},Velvet);
        for(double s:sides)bar(c+Z*1.48,c+Y*(s*3.21),.24,STEEL);
    }
    Joint head(1);
    for(double s:sides){
        V hub={1.61,6.68*s,13.48};
        ring(hub,Y,Z,3.03,.41,Gilt,16);
        tube(hub-Y*(2.39*s),hub,.96,Velvet,12);
        bead(hub+X*.91,{1.45,1.69,1.67},Lens);
    }
}
static void tracked(){
    for(double s:sides){
        boxSide(seat(-18.46,8.13*s)+Z*1.33,8.24,5.31,3.28,CANVAS,2);
        for(int j=0;j<4;j++){
            V a=seat(-10.74+4.52*j,12.71*s,.65);
            box(a,4.01,3.42,2.36,j==1?TEAM:PANEL,.34,.26);
            for(double t:sides)button(a+V{1.23*t,.54*s,1.18},.27,.38,STEEL,7);
        }
        V eye=seat(10.23,8.03*s);
        p(eye,2.29,2.88,2.49,HUB);
        tube(eye+X*1.07,eye+X*1.4,.76,LIGHT,10);
    }
    cover(seat(-6.46,4.71,-.09),2.38,PANEL);
    grate(seat(-6.72,-4.33,-.09),5.19,3.91,6);
    roll(seat(-12.37,0.)+Z*1.14,13.19);
}
static void road(){
    for(double s:sides){
        V a=seat(11.14,6.71*s);
        line({a,a+V{1.22,s*3.21,.81},a+V{1.22,3.21*s,-2.09}},.22,STEEL);
        box(a+V{1.22,3.21*s,-2.41},1.16,.91,3.41,LINK,.26,.14);
        rail(-20.,8.31*s,-1.,4,2.82,EDGE);
        p({11.,s*9.02,6.39},9.81,2.43,.86,HUB);
    }
    lantern(seat(11.86,-4.13,-.07));
    grate(seat(11.74,0.,-.06),4.4,4.71,4);
}
static void transport(int slot){
    // Keep the floor of the open carrier clear of the rails.
    bool open=slot==160,heavy=slot==110;
    for(double s:sides){
        rail(-9.61,s*(open?14.48:heavy?13.22:15.77),13.26,5,heavy?2.74:1.91,heavy?HUB:EDGE);
        V a=seat(18.89,8.28*s);
        box(a,2.78,2.31,2.06,LINK,.37,.34);
        tube(a+X*.98,a+X*1.59,.78,open?int(ArcGlass):int(LIGHT),10);
        for(double x:{-10.,2.,13.}){
            V q=seat(x,(open?16.:heavy?14.91:17.31)*s);
            p(q,3.32,1.57,1.2,HUB);
            for(double t:sides)button(q+V{t*.97,0.,.73},.43,.92,STEEL,9);
        }
        if(open){
            for(double x:{-6.,8.})grate(seat(x,11.36*s,-.09),5.3,3.84,6);
            for(int j=0;j<6;j++)slab(seat(-7.1+4.19*j,5.62*s,-.08),2.36,.86,.137,AMBER);
            V a=seat(-12.74,10.33*s);
            bar(a,a+Z*3.1,.23,STEEL);
            lantern(a+Z*3.07,s>0?RED:SIGNAL);
        }else if(heavy){
            V q=seat(-4.87,6.26*s);
            boxSide(q+Z*1.59,7.07,4.92,3.64,CANVAS,2);
            ring({3.71,10.1*s,10.04},X,Z,1.49,.46,AMBER,14);
            V f=seat(-11.27,3.41*s);
            tube(f,f+Z*5.93,1.47,LINK,12,1.16);
            tube(f+Z*3.64,f+Z*5.31,1.36,TEAM,12,1.24);
            ring(f+Z*5.91,X,Y,1.16,.21,STEEL,12);
        }else{
            for(int j=0;j<3;j++){
                V foot=seat(-9.+j*5.27,s*7.34);
                V top=foot+V{-1.82,2.13*s,3.08-.58*j};
                tube(foot,top,1.54,Velvet,10,.42);
                bead(top,{.48,.52,.71},Gilt,9);
                line({foot+Y*(1.7*s),top,foot-Y*(2.47*s)},.28,Gilt);
            }
        }
    }
    if(heavy)sweep(7.34,0.,3.53,HUB);
    else if(open){
        grate(seat(-13.36,0.,-.08),3.99,7.24,6);
        for(double s:sides)bar(seat(-11.42,4.8*s),seat(-11.42,4.8*s)+Z*6.17,.22,STEEL);
    }else{
        V a=seat(-2.1,0.);
        button(a,3.73,1.07,Velvet);
        ring(a+Z*.54,X,Y,3.51,.38,Gilt,22);
        bead(a+Z*.71,{2.94,2.94,2.17},Lens);
    }
}
static void airframe(bool transport){
    double width=transport?4.61:3.03;
    for(double s:sides){
        double x=transport?-2.41:-6.73;
        V a={x,s*width,8.23};
        box(a,transport?8.88:7.13,1.04,6.67,PANEL,.67,.23);
        for(double t:sides){
            V pane=a+V{(transport?1.96:1.49)*t,.57*s,1.14};
            p(pane,transport?3.54:2.64,.29,2.67,LINK);
            slab(pane+Y*(s*.172),transport?3.11:2.24,.21,2.24,WINDOW);
        }
        slab(a+V{0,.57*s,-1.38},6.44,.24,1.29,TEAM);
        line({a+V{-3.,0,-2.79},a+V{-3.,1.41*s,-3.86},
              a+V{3.,1.41*s,-3.86},a+V{3.,0.,-2.79}},.24,STEEL);
        V pod={transport?-7.41:-6.65,(transport?3.04:2.89)*s,12.25};
        tube(pod-X*4.31,pod+X*3.88,1.37,SHADE,14,1.67);
        tube(pod+X*3.83,pod+X*4.31,1.69,STEEL,14,1.51);
        tube(pod+X*4.28,pod+X*4.47,1.27,GRILLE,12);
        for(int j=0;j<3;j++)bar(pod+V{-j*1.21,1.51*s,0.},pod+V{-j*1.21,0.,1.51},.173,EDGE);
        V rear=seat(-23.88,.41*s);
        wing(rear-Z*.97,rear+V{-2.33,6.43*s,.38},5.12,2.53,.52,HUB,TEAM);
    }
    double px=transport?-6.68:-1.44;
    button({px,0,14.61},1.36,2.73,STEEL);
    button({px,0,15.2},1.9,.67,HUB);
    V canopy=seat(transport?10.1:14.2,0.,1.58);
    bead(canopy,{5.12,transport?3.31:2.29,2.43},WINDOW,18);
    for(double side:sides){
        V last{};
        for(int i=0;i<=8;i++){
            double a=TAU*.5*i/8.;
            V q=canopy+V{4.41*cos(a),side*(transport?1.69:1.14),2.14*sin(a)};
            if(i)bar(last,q,.16,EDGE);
            last=q;
        }
    }
    if(transport){
        V tail=seat(-30.28,.28,-.12)-Z*2.1;
        tube(tail,tail+Y*2.4,.47,HUB,10);
        fanBlades(tail+Y*2.43,4.47,4,1);
    }
}
static void airship(){
    // Contour the segmented gas bag with fitted bands, not perfect circles.
    for(double x:{-22.,-10.,12.,22.}){
        double z=26.84,r=seat(x,0.,.02).z-z;
        ring({x,0,z},Y,Z,r,.29,HUB,32);
        ring({x+.63,0,z},Y,Z,r,.165,BRONZE,32);
    }
    for(double s:sides){
        for(double t:{-1.,1.}){
            V last{};
            for(int i=0;i<=12;i++){
                double x=-27.+i*4.38;
                V p=seat(x,8.11*s,.08);
                if(t<0)p.z=53.7-p.z;
                if(i)bar(last,p,.227,STEEL);
                last=p;
            }
        }
        for(double x:{-15.,15.}){
            V pin={x,6.17*s,15.45};
            line({pin+V{-5.37,3.16*s,2.69},pin-Z*3.4,pin+V{4.23,3.16*s,2.89}},.22,BRONZE);
        }
        V cabin={4.,4.03*s,10.58};
        p(cabin,13.41,1.44,2.18,HUB);
        for(int j=-2;j<=2;j++)slab(cabin+V{j*2.49,.78*s,.22},1.79,.31,1.11,AMBER);
    }
}
static void flagship(){
    // Markings follow the top sheet of the flight deck. Interrupt the
    // centreline before the island and leave the leading edge clear.
    double h=seat(-28.,2.,-.106).z;
    for(int j=0;j<14;j++)slab({-48.+7.23*j,1.61,h},3.73,.48,.122,IVORY);
    for(double s:sides){
        double y=1.62+s*8.24;
        slab({-8.,y,h+.05},84.,.42,.12,AMBER);
        for(int j=0;j<7;j++)slab({-45.+j*2.35,1.61+s*4.24,h+.07},1.16,5.71,.13,IVORY);
        for(int j=0;j<9;j++){
            V p=seat(-43.+j*9.17,s*8.31,-.09);
            button(p,.46,.28,s>0?RED:SIGNAL,8);
        }
    }
    for(double x:{-28.,-15.,9.})rail(x,10.72,x+8.6,3,1.71,STEEL);
    sweep(8.7,-11.,3.71,IVORY);
    aerial(seat(1.87,-11.11),5.1);
}
static void submerged(bool psi){
    for(double s:sides){
        for(int j=0;j<4;j++){
            V p=seat(-23.+j*5.09,s*6.12);
            tube(p-X*1.26,p+X*1.41,.81,psi?int(Velvet):int(LINK),10);
            tube(p+X*.89,p+X*1.33,.874,psi?int(Gilt):int(TEAM),10);
        }
        if(psi){
            V a=seat(12.08,s*6.61),b=seat(19.37,s*6.37),c=seat(28.61,s*5.67);
            line({a,b+Z*2.21,c+Z*.61},.69,Velvet);
            bar(a+Z*.57,b+Z*2.78,.23,Gilt);
            bead(b+Z*2.39,{1.61,1.04,1.21},Lens);
        }else{
            for(double x:{-27.,23.}){
                V q=seat(x,s*4.31);
                bead(q,{4.17,1.61,1.02},HUB,10);
                bar(q+V{-2.42,0,.87},q+V{2.51,0,.87},.18,EDGE);
            }
            rail(-19.22,s*2.41,-11.36,3,1.67,STEEL);
        }
    }
    if(psi){
        for(double x:{-26.65,-19.74,-12.82,-5.91})for(double s:sides){
            V p=seat(x,3.15*s,.03);
            ring(p,X,Y,2.24,.31,Gilt,16);
            bead(p,{1.87,1.87,.74},Velvet);
        }
    }else{
        // The centreline carries an aerial wire above the actual deck.
        V front=seat(23.,.61,-.07),rear=seat(-24.77,.61);
        front.y=rear.y=0.;
        grate(front,6.13,3.72,5);
        cover(rear,1.41,HUB);
    }
}
static void surface(int slot){
    bool heavy=slot==156,escort=slot==152,fast=slot==159;
    double y=heavy?11.05:escort?8.36:fast?6.65:8.14;
    for(double s:sides){
        rail(heavy?-40.:-26.,s*y,heavy?-25.:-14.,5,2.12,STEEL);
        rail(fast?9.:13.,s*(slot==155?6.58:y),fast?19.:23.,4,1.89,STEEL);
        V a=seat(heavy?-32.:fast?12.:-18.,s*(y-1.11));
        if(heavy){
            boxSide(a+Z*1.76,9.61,3.79,3.92,CANVAS);
            V p=seat(-9.7,7.43*s);
            tube(p,p+Z*7.81,1.48,HUB,12,1.32);
            tube(p+Z*4.81,p+Z*6.79,1.49,TEAM,12);
            button(p+Z*7.84,1.,.31,GRILLE);
        }else if(fast){
            bead(a+Z*.44,{4.21,1.39,1.14},SHADE);
            bar(a-X*3.+Z*.96,a+X*2.2+Z*1.51,.37,TEAM);
            V bow=seat(22.12,s*4.11,-.13);
            line({seat(14.84,s*5.87,-.1),bow,seat(28.56,s*.54,-.08)},.42,TEAM);
            boxSide(seat(-21.41,4.56*s)+Z*1.33,7.51,3.79,3.12,CANVAS,2);
        }else{
            p(a+Z*.67,8.73,2.42,1.67,HUB);
            launch(a+Z*2.14,s);
        }
        V pin=seat(fast?21.3:29.41,s*3.21);
        tube(pin,pin+Z*1.19,.69,HUB,8);
        button(pin+Z*1.31,.61,.41,s>0?RED:SIGNAL,8);
    }
    if(escort||fast)sweep(escort?8.74:-10.,0,4.37,escort?IVORY:HUB);
    if(heavy)grate(seat(-31.94,0,-.26),7.39,6.17,6);
    if(slot==155){
        ring(seat(-30.4,0.,-.12),X,Y,4.01,.22,IVORY,18);
        V a=seat(-30.4,0.,-.14);
        for(double s:sides)slab(a+Y*(s*1.48),4.38,.71,.19,IVORY);
        slab(a,.69,2.88,.22,IVORY);
    }
}
static void apply(unsigned slot){
    original=m.v.size();
    size_t solids=m.solids.size();
    switch(slot){
        case 98:road();break;
        case 110:case 160:case 162:transport(slot);break;
        case 115:psychic();break;
        case 116:hover();break;
        case 117:tracked();break;
        case 146:case 149:airframe(slot==146);break;
        case 150:airship();break;
        case 152:case 155:case 156:case 159:surface(slot);break;
        case 158:flagship();break;
        case 163:case 164:submerged(slot==163);break;
        default:throw std::runtime_error("Unsupported hull");
    }
    m.finish();
    personnel::prune(original,solids);
}
} // namespace refit

int main(int argc,char **argv){
    try{
        if(argc!=3)throw std::runtime_error("Usage: refit original-directory new-directory");
        const pair<int,unsigned> baseline[]={
            {98,23477}, // DTRUCK
            {110,37889}, // SAPC
            {115,75748}, // TELE
            {116,16437}, // ROBO
            {117,57407}, // TNKD
            {146,8368}, // SHAD
            {149,17143}, // SCHP
            {150,24089}, // ZEP
            {152,27297}, // AEGIS
            {155,21842}, // DEST
            {156,37407}, // DRED
            {158,15169}, // CARRIER
            {159,16641}, // HYD
            {160,26386}, // LCRF
            {162,24326}, // YHVR
            {163,21112}, // BSUB
            {164,20891}, // SUB
        };
        namespace fs=std::filesystem;
        fs::create_directories(argv[2]);
        for(auto [slot,triangles]:baseline){
            for(const auto &s:roster)if(s.slot==unsigned(slot)){
                auto name=string(s.id)+".aumesh";
                auto path=fs::path(argv[2])/name;
                auasset::require(!fs::exists(path),"Output already exists");
                auto h=auasset::load((fs::path(argv[1])/name).string(),s.id,s.slot);
                auasset::require(h.vertices==triangles*3,"Expected the original Blender hull");
                cerr<<s.id<<' ';
                refit::apply(s.slot);
                h.vertices=m.v.size();h.solids=m.solids.size();
                auasset::write(path.string(),h,m);
                cerr<<h.vertices/3<<" triangles\n";
            }
        }
    }catch(const exception &e){cerr<<e.what()<<'\n';return 1;}
}
