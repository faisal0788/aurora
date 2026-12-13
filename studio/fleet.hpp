#pragma once
#include "geometry.hpp"
const char* names[]={"gtnk","htnk","ltnk","mtnk","mcv","smcv","pcv","bfrt"};
const double sides[]={-1,1};
void vent(V o,double l,double w,int n,V x=X,V y=Y){
    V z=x.cross(y);
    box(o,l,w,.32,SHADE,.23,.11,x,y);
    box(o+z*.14,l-.36,w-.42,.18,GRILLE,.13,.04,x,y);
    for(int j=0;j<n;j++)
        box(o+z*.25+x*((l-.66)*((j+.5)/n-.5)),(l-.6)/n*.43,w-.69,.15,HUB,.02,.03,x,y);
}
void hatch(V p,double r,int mat){
    auto [x,y,z]=p;
    disk(x,y,z,r+.16,.52,GRILLE);
    disk(x,y,z+.37,r,.61,mat);
    disk(x,y,z+.66,r*.78,.12,PANEL);
    for(int j=0;j<10;j++)disk(x+.87*r*cos(j*TAU/10),y+.87*r*sin(j*TAU/10),z+.7,.1,.15,BOLT,6);
    rail({p+V{-.32,-.48,.71},p+V{-.32,-.48,1.01},p+V{-.32,.48,1.01},p+V{-.32,.48,.71}},.078,EDGE);
    block(x-r,y,z+.42,.57,r*.73,.51,HUB);
}
void whip(V p,double h){
    rod(p,p+Z*.6,.34,LINK);
    rod(p+Z*.5,p+Z*1.25,.25,HUB);
    rod(p+Z*1.2,p+Z*h-X*(h*.079),.069,GRILLE,7,.037);
    rod(p+Z*h-X*(h*.079),p+Z*(h+.21)-X*(h*.079),.077,LINK,6);
}
void locker(V p,double l,double w,double h,int mat=HULL){
    box(p,l,w,h,mat,.22,.12);
    box(p+Z*(h*.34),l+.06,w+.06,.14,LINK);
    box(p+Z*(h*.45),l+.09,w+.09,h*.19,PANEL,.13);
    for(double k:sides){
        box(p+X*(l*.32*k)+Z*(h*.55),.24,w+.07,.17,HUB);
        for(double j:sides)box(p+X*(l*.32*k)+Y*(j*w*.5)+Z*(h*.24),.39,.22,.55,STEEL);
    }
}
void lamp(V p){
    box(p,1.2,2.34,1.21,LINK,.25);
    for(double k:sides){
        V a=p+Y*(k*.51);
        rod(a,a+X*.71,.46,STEEL);
        rod(a+X*.68,a+X*.76,.354,k>0?LIGHT:AMBER);
    }
    for(double k:sides)rail({p+V{-.16,k*1.09,.51},p+V{.94,k*1.09,.56},p+V{.94,k*1.09,-.55}},.068,HUB);
}
// A continuous belt. Links follow the sloping ends and the arcs of both return wheels.
void track(double l,double y,double w,int count){
    double s=y>0?1:-1;
    const double a=l*.5-3.5,r=2.92,h=4.61,b=a-4.0;
    vector<V> path={{-b,y,.46},{b,y,.46}};
    for(double k:sides){
        double sign=-k;
        for(int j=0;j<=24;j++){
            double t=sign>0?(-1.17+2.741*j/24):(1.571+2.741*j/24);
            path.push_back({a*sign+r*cos(t),y,h+r*sin(t)});
        }
    }
    path.push_back(path[0]);
    int before=m.part;
    double len=0;
    for(size_t j=1;j<path.size();j++)len+=(path[j]-path[j-1]).len();
    int n=int(len/1.34);
    size_t j=1;double offset=0;
    for(int i=0;i<n;i++){
        double at=len*(i+.5)/n;
        while(j+1<path.size()&&offset+(path[j]-path[j-1]).len()<at){offset+=(path[j]-path[j-1]).len();j++;}
        V t=(path[j]-path[j-1]).unit(),p=path[j-1]+t*(at-offset);
        V normal=t.cross(Y);
        m.part=12;m.joint={t.x,t.z,len/n};
        box(p,len/n-.042,w,.62,LINK,.09,.047,t);
        box(p-normal*.34,len/n*.65,w*.76,.15,RUBBER,.07,.017,t);
        box(p+normal*.29,.54,w*.18,.62,HUB,.04,.03,t);
        rod(p+Y*(s*(w*.5-.19)),p+Y*(s*(w*.5+.12)),.206,HUB,8);
    }
    m.part=before;m.joint={};
    block(0,y,4.88,l-6,w*.5,5.37,GRILLE,1);
    for(int i=-1;i<=count;i++){
        bool end=i<0||i==count;
        double x=end?(i<0?-a:a):(-b+2*b*i/(count-1)),z=end?h:3.38;
        double rad=end?2.55:min(2.66,b/(count-1)-.062);
        V center={x,y,z},v=Y*s;
        m.part=11;m.joint={x,z,rad};
        auto wheel=[&](double from,double to,double r,int mat,int seg=24){
            rod(center+v*from,center+v*to,r,mat,seg,-1,.095);
        };
        double u=w/2;
        wheel(-u+.28,u-.24,rad,end?LINK:RUBBER);
        wheel(u-.27,u-.09,rad*.81,SHADE);
        wheel(u-.16,u-.01,rad*.708,LINK);
        wheel(u-.08,u+.04,rad*.59,end?HUB:PANEL);
        wheel(u-.01,u+.2,rad*.36,LINK);
        wheel(u+.15,u+.34,rad*.255,HUB,10);
        for(int t=0;t<(end?12:7);t++){
            double ang=TAU*t/(end?12:7);
            V d={cos(ang),0,sin(ang)};
            V bolt=center+d*(rad*(end?.67:.47))+v*(u+.016);
            rod(bolt,bolt+v*.142,end?.192:.104,end?GRILLE:STEEL,6);
        }
    }
    m.part=before;m.joint={};
}
void skirts(double l,double side,double w,int type){
    int n=type==2?5:type==3?8:6;
    double seg=(l-3.)/n;
    for(double k:sides){
        double y=side*k,outer=y+k*(w/2+.12);
        track(l,y,w,type==3?8:type==2?6:7);
        block(0,y,8.13,l,w+.9,1.03,SHADE,1.07);
        for(int j=0;j<n;j++){
            double x=seg*(j+.5-n*.5);
            double h=(type==2?2.2:type==3?4.5:3.51)-(j==n-1||j==0?.87:0);
            int paint=(j==(type==2?1:n-2))?TEAM:j%3?HULL:PANEL;
            block(x,outer,8.97-h*.5,seg-.18,.96,h,paint,.28,.14);
            block(x,y,9.01,seg-.16,w+.36,.76,paint,.27);
            for(double q:sides){
                V p={x+q*(seg*.5-.69),outer,8.07};
                rod(p,p+Y*(k*.57),.153,BOLT,6);
                block(p.x,outer-k*.87,9.47,.49,1.24,.24,HUB);
            }
            if(j==1||j==n-1){
                block(x,outer+k*.51,7.43,.55,.061,h*.68,IVORY);
                block(x,y,9.41,.55,w,.08,IVORY);
            }
        }
        lamp({l*.5-.68,y,8.68});
        block(-l*.5,y,7.85,.23,2.41,.71,RED);
    }
}
// Cloth bundles with tied webbing. Irregular folds break up straight
// factory edges on moving bodies and help communicate the vehicle scale.
void packRoll(V o,double length,double radius){
    for(int j=0;j<8;j++){
        double t=length/8.;
        V p=o+X*(t*(j-4.));
        double a=radius*(1.+.085*cos(2.6*j)),b=radius*(1.+.085*cos(2.6*(j+1)));
        rod(p,p+X*(t+.038),a,CANVAS,11,b,.013);
    }
    for(double s:sides){
        V a=o+X*(s*.271*length);
        rod(a-X*.215,a+X*.215,radius*1.1,LINK,12);
        box(a+Z*radius,.57,.9,.34,HUB,.13,.042);
        rod(o+X*(s*.5*length),o+X*(s*(.5*length+.11)),radius*.53,TARP,10);
    }
}
void lower(int t){
    double l=vector<double>{53,56,49,63}[t],y=vector<double>{10.7,11.6,10,13.6}[t];
    double w=2*y-3;
    block(0,0,5.52,l-7,w,6.72,SHADE,3,.62);
    skirts(l,y,t==3?7.:5.45,t);
    shape({rect({0,0,5.8},l-5,w,3),rect({.4,0,8.25},l,w+1.3,2),
           rect({-3.27,0,11.42},l-9,w-.35,2.1),rect({-3.52,0,11.65},l-9.8,w-1,2)},HULL,false,.23);
    // Sloping hood, service panels, paired grilles and side lockers.
    double g=atan2(3.17,8.17);
    V ax={cos(g),0,-sin(g)};
    V hood={l*.5-3.75,0,9.92};
    box(hood,8.4,w-3,.34,PANEL,.88,.17,ax);
    box(hood+V{.04,0,.21},8,w*.22,.13,TEAM,.2,.04,ax);
    for(double k:sides){
        double v=k*(y-1.3),rear=-l*.5+8;
        vent({rear,k*w*.235,11.75},9,w*.386,10);
        locker({rear-1,k*y,10.5},10.83,4.8,2.35);
        locker({rear+8.9,k*y,10.13},6.14,4.66,1.67,SHADE);
        if(k>0)packRoll({rear+.25,k*y,13.32},9.52,1.52);
        else{
            for(int j=0;j<2;j++){
                V v={rear+3.1-j*3.51,y*k,13.74};
                box(v,3.23,3.64,3.88,CANVAS,.43,.33);
                box(v+Z*1.61,3.27,.44,1.1,LINK,.14);
                rod(v+V{.77,.92,1.81},v+V{.77,.92,2.25},.49,HUB,8);
            }
        }
        block(10,k*y,9.74,10.2,4.69,.71,HULL,.51);
        for(int i=0;i<4;i++)block(7+i*1.92,y*k,10.17,.57,4.34,.37,HUB);
        V p={l*.5-1,k*(y-4.75),7.7};
        arc(p,X,Z,1.01,-1.55,1.57,.205,LINK);
        rod(p+Y*.85,p-Y*.85,.265,HUB);
        for(int i=0;i<4;i++){
            V a=hood+ax*(i*1.8-2.72)+V{.08,k*(y-5),.195};
            rod(a,a+Z*.18,.176,BOLT,6);
        }
        V tail={-l*.5-.01,k*2.93,7.73};
        rod(tail,tail-X*.58,.47,LINK);
        arc(tail-X*.65,X,Z,.74,1.32,4.94,.13,STEEL);
        rod(tail-X*.63-Z*.84,tail-X*.63+Z*.84,.16,HUB);
        block(-l*.5+.05,v*.64,8.73,.93,3.25,1.92,LINK);
        for(int i=0;i<3;i++)block(-l*.5-.41,v*.64,8.17+i*.55,.23,3,.22,HUB);
    }
    hatch({l*.5-11.13,-3.58,11.76},2.02,PANEL);
    block(l*.5-8.9,-3.58,12.27,1,2.87,1.03,SHADE);
    block(l*.5-8.35,-3.58,12.43,.12,2.16,.52,WINDOW);
    // Curved grab rails frame the two sloped access covers.
    for(double k:sides){
        V p=hood+Y*(k*(y-4.99))+Z*.24;
        rail({p-ax*2.68,p-ax*2.68+Z*.37,p+ax*2.68+Z*.37,p+ax*2.68},.123,HUB);
    }
    disk(0,0,11.74,9.08,.8,LINK,36);
}
Ring ellipse(double x,double y,double z,double l,double w){
    Ring a;
    for(int i=0;i<32;i++)a.push_back({x+l*.5*cos(i*TAU/32),y+w*.5*sin(i*TAU/32),z});
    return a;
}
void upper(int t){
    m.part=1;
    bool heavy=t==3;
    double z=heavy?16.45:15.18;
    double top=vector<double>{18.56,18.2,17.44,20.83}[t];
    disk(0,0,12.4,9.2,1.12,SHADE,36);
    if(t==1){
        shape({ellipse(-.55,0,12.42,21,18),ellipse(-.61,0,13.78,25.5,21),ellipse(-1.05,0,15.11,25.22,20.7),
          ellipse(-1.27,0,17.01,22,18.3),ellipse(-1.62,0,18.2,16.65,13.36)},HULL,true);
        for(double s:sides){
            for(int j=-3;j<=3;j++){
                double a=j*.301+.153;
                V n={sin(a),s*cos(a),0};
                V p={-1.04+12.21*n.x,10.04*n.y,15.79};
                V v={cos(a),-s*sin(a),0};
                box(p,3.19,1.51,3.46,j==0||j==1?TEAM:PANEL,.18,.12,v,n*.91+Z*.414);
                rod(p+n*.72,p+n*.88,.16,BOLT,6);
            }
            V p={-12.25,s*6.82,15.43};
            rod(p-X*3,p+X*2,1.86,CANVAS,16);
            for(double a:sides)rod(p+X*(a*1.61),p+X*(a*1.61+.35),1.92,LINK,20);
        }
    }else{
        double a=heavy?33:t==2?26:29,b=heavy?23:t==2?17.4:19.5;
        shape({rect({-2,0,12.46},a-5,b-2,4),rect({-2,0,z-.4},a,b,5.32),
          rect({-2.5,0,z+.44},a-.71,b-.46,5.2),rect({-3.72,0,top-.39},a-7.11,b-4,3.24),
          rect({-3.78,0,top},a-8.6,b-5,2.85)},HULL,false,.27);
        for(double k:sides){
            double y=k*b*.5;
            V d={.718,-k*.696,0};
            V e={.696,.718*k,0};
            V p={-2+a*.5-3.24,y-k*3.27,z};
            if(t==2){
                shape({rect({-7,y*.82,z-1.84},21,3.5,1.66),rect({-7,y,z+.32},23,3.48,1.48),
                  rect({-11,y*1.04,z+3.56},13.6,2.5,1.14)},PANEL);
                block(-10,y*1.04,z+3.68,8.32,1.8,.32,TEAM,.78);
                block(-13,y+k*1.71,z+1.6,5.92,.32,.45,SIGNAL);
            }else{
                box(p,8.77,2.57,heavy?5.21:4.03,PANEL,.29,.24,d,e*.888+Z*.46);
                box(p+e*1.07+Z*.44,1.51,.58,heavy?5.01:3.83,TEAM,.07,.11,d,e*.888+Z*.46);
                for(double j:sides)for(double q:sides){
                    V stud=p+d*(j*3.62)+Z*(q*1.26)+e*(1.27-q*.59);
                    rod(stud,stud+e*.31,.158,BOLT,6);
                }
                double end=heavy?5.4:3.9;
                for(int j=0;j<3;j++){
                    double x=end-6.2*j;
                    block(x,y,z,5.99,2.29,heavy?5.31:3.82,j==1?TEAM:j==2?SHADE:HULL,.49,.18);
                    for(double q:sides){
                        block(x+q*1.89,y,z+(heavy?2.72:2),.48,2.06,.24,HUB);
                        V v={x+q*2.15,y,z+1.28};
                        rod(v,v+Y*(k*1.28),.113,BOLT,6);
                    }
                }
                label({end,y+k*1.155,z},X*(-k),Z,1.75,heavy?84:27);
                locker({-13,y*.71,z+1.27},7.11,4.25,3.66,SHADE);
                rail({{-15.11,y*.81,z+1.36},{-15.11,y*1.21,z+2.4},{-7.55,y*1.21,z+2.4},{-7.55,y*1.04,z+1}},.116,STEEL);
                rail({{-15.11,y*.81,z+.31},{-15.11,y*1.21,z-.12},{-7.55,y*1.21,z-.12},{-7.55,y*1.04,z+.21}},.112,HUB);
                for(int j=0;j<4;j++)rod({-15.1+2.51*j,y*1.21,z-.12},{-15.1+2.51*j,y*1.21,z+2.4},.118,HUB);
            }
        }
    }
    // Cloth roll across the rear, hold-down straps and asymmetric roof details.
    double back=heavy?-19:t==1?-14.5:-16.64;
    rod({back,-6.2,z},{back,6.2,z},1.44,TARP,16);
    for(int j:{-5,-3,3,5})rod({back,j-.22,z},{back,j+.22,z},1.48,LINK,18);
    for(double s:sides){
        V a={back+2.03,s*5.53,z};
        rail({a,a-X*3.46,a-X*3.46+Z*2.32,a+Z*2.32},.14,HUB);
        whip({t==1?-6.2:-10.01,s*(heavy?6.1:4.58),top-.26},s<0?7.9:4.78);
    }
    hatch({-3.75,3.33,top+.1},2.37,PANEL);
    hatch({-1.48,-3.08,top+.056},1.91,HULL);
    block(2.18,2.26,top+.51,2.83,3.11,1.96,SHADE,.39);
    block(3.63,2.26,top+.67,.24,2.54,1.06,WINDOW);
    block(2.55,2.26,top+1.53,3.13,3.26,.24,PANEL,.29);
    if(t!=1){
        double x=heavy?-10:-8;
        block(x,0,top+.08,heavy?5.26:3.28,10.88,.2,TEAM,.54);
        block(x-.61,0,top+.2,.46,10.32,.07,IVORY);
        if(heavy)for(double s:sides)vent({-13.3,s*3.34,top-.18},4.15,5.54,6);
    }else block(-5.48,0,top+.13,2.96,9.99,.31,TEAM,.35);
    for(double k:heavy?vector<double>{-3.64,3.64}:vector<double>{0}){
        double end=vector<double>{39,41,37,43}[t],r=t==2?.77:heavy?1.15:.969;
        V a={0,k,z};
        auto detail=[&](double l,double h,double rad,int mat,double r2=-1){
            rod(a+X*l,a+X*h,rad*r,mat,24,r2<0?-1:r2*r,.087);
        };
        box(a+X*10.67,5.51,5.6,4.78,SHADE,1.12,.44);
        detail(11,15.32,2.53,CANVAS,1.6);
        for(int i=0;i<4;i++)detail(11+i,11.45+i,2.62-i*.22,LINK);
        detail(15,end,1.04,HUB,.786);
        detail(15.45,21.01,1.346,PANEL,1.23);
        detail(21,21.46,1.32,LINK);
        detail(25,28,1.27,PANEL,1.09);
        detail(end-4,end-3.31,.971,IVORY);
        detail(end-2.4,end+.29,1.145,SHADE,1.075);
        detail(end+.28,end+.36,.776,STEEL);
        detail(end+.36,end+.42,.657,GRILLE);
    }
}
void tire(double x,double y,double r){
    double s=y<0?-1:1;
    V o={x,y,r+.16},d=Y*s;
    int before=m.part;m.part=11;m.joint={x,o.z,r};
    auto wheel=[&](double a,double b,double radius,int mat){
        rod(o+d*a,o+d*b,radius,mat,32,-1,.25);
    };
    wheel(-2.34,2.21,r,RUBBER);
    for(int i=0;i<28;i++){
        double a=i*TAU/28;
        V radial={cos(a),0,sin(a)},u={sin(a),0,-cos(a)};
        for(double j:sides)box(o+radial*(r-.03)+Y*(j*1.1)+u*(.16*j),.79,2.18,.39,LINK,.09,.04,u);
    }
    wheel(2.1,2.32,r*.73,LINK);
    wheel(2.2,2.42,r*.59,HUB);
    wheel(2.37,2.62,r*.46,SHADE);
    wheel(2.4,2.82,r*.255,STEEL);
    for(int i=0;i<9;i++){
        V a=o+V{cos(i*TAU/9),0,sin(i*TAU/9)}*(r*.34)+d*2.61;
        rod(a,a+d*.23,.134,EDGE,6);
    }
    m.part=before;m.joint={};
}
void cab(int t,double x,double y,double width,double h){
    // Cab-over carrier with a raked split windshield, external mirrors, wipers and steps.
    double z=h-7.5,roof=x-1.61;
    block(x,y,z-3.44,17.94,width,7.81,HULL,1.13,.45);
    shape({rect({x,y,z},17.81,width,1.11),rect({roof,y,h},14.57,width-.97,1.3)},SHADE);
    double angle=atan2(3.21,7.5);
    V slope={-sin(angle),0,cos(angle)};
    V p={x+7.61,y,z+3.54};
    int windows=width>20?3:2;
    double span=(width-3.61)/windows;
    for(int i=0;i<windows;i++){
        V a=p+Y*(span*(i-(windows-1)*.5));
        box(a,span-.15,6.33,.59,HUB,.51,.14,Y,slope);
        box(a+X*.375,span-.66,5.7,.36,WINDOW,.35,.1,Y,slope);
        rail({a+X*.69-slope*2.73,a+X*.66-slope*1.11+Y*1.1,a+X*.7-slope*1.19+Y*(span*.37)},.084,LINK);
    }
    block(roof,y,h,15.43,width+.09,1.07,t==2?PANEL:HULL,1.43,.31);
    block(x+8.61,y,z-2.57,1.27,width-.92,1.9,TEAM,.22);
    block(x+9.41,y,z-5.95,2.7,width+1.36,2.81,SHADE,.66,.21);
    for(double k:sides){
        double a=y+k*(width*.5-2.26);
        for(double t:sides)block(x+9.58,a+1.57*t,z-2.74,.34,.29,3.78,STEEL);
        block(x+9.61,a,z-3.42,.38,3.21,.57,LINK);
    }
    vent({x+9.34,y,z-2.13},width*.41,4.38,11,Y,Z);
    for(double k:sides){
        double q=y+k*(width*.5-.33);
        block(x+.33,q,z+3.66,9.49,.59,6.25,HUB,.14);
        block(x+.24,q+.32*k,z+3.66,8.51,.27,5.39,WINDOW,.11);
        block(x-1,q+.51*k,z+3.77,.34,.23,5.7,SHADE);
        block(x-.51,q+.54*k,z-2.63,9.44,.53,6.34,PANEL,.28);
        block(x-.51,q+.83*k,z-1.44,9.23,.163,1.9,TEAM);
        block(x-3.47,q+.88*k,z-1.23,1.54,.21,.41,LINK);
        label({x+1.7,q+.84*k,z-3.68},X*(-k),Z,1.77,t==0?36:t==1?52:93);
        V a={x+4.78,q,z+5.66};
        rail({a,a+Y*(k*2.32),a+V{0,k*2.32,-4.48}},.127,LINK);
        box(a+V{0,k*2.28,-2.34},.79,1.54,3.08,SHADE,.18);
        lamp({x+9.81,y+(width*.5-3.08)*k,z-5.24});
        block(roof-1,y+k*(width*.5-1.76),h+.73,10.45,.27,.58,HUB);
        V l={roof+3.88,y+k*(width*.5-2.61),h+.74};
        rod(l,l+Z*.41,.6,LINK);rod(l+Z*.39,l+Z*1.31,.48,AMBER,14,.4);
        for(int j=0;j<3;j++)block(roof+7.65,y+k*(1.01+j*1.03),h-.22,.54,.58,.41,LIGHT);
    }
    hatch({roof-1,y,h+.55},2.51,PANEL);
}
void carrier(int t){
    block(-1,0,8.8,63.6,20.86,5.16,SHADE,3.4,.43);
    for(double x:{-29.,-18.1,-7.2,13.6,24.5}){
        rod({x,-13.44,5.2},{x,13.44,5.2},1.03,LINK);
        block(x,0,6.4,3.81,12.44,3.68,HUB,.51);
    }
    // Folded rear access steps, striped step edges and corner lamps.
    for(double k:sides){
        double y=k*11.94;
        block(-35.01,y,10.52,1.1,4.54,2.04,LINK,.22);
        for(double a:sides){
            V p={-35.47,y+a*1.14,10.54};
            rod(p,p-X*.22,.73,HUB);rod(p-X*.18,p-X*.34,.59,a*k>0?RED:AMBER);
        }
    }
    if(t!=3){
        block(-35.22,0,13.23,.66,18.9,3.44,SHADE,.11);
        for(int i=-5;i<=5;i++)box({-35.62,1.48*i,13.24},.18,.75,2.74,i%2?IVORY:BRONZE,.026,.02,X,{0,.928,.37});
        rail({{-35.44,-6,11.61},{-35.44,-6,8.82},{-35.44,6,8.82},{-35.44,6,11.61}},.21,STEEL);
    }
    if(t!=3){
        block(33.4,0,10.98,3.02,30.54,3.51,SHADE,.82,.27);
        block(34.86,0,10.17,.99,25.23,.81,HUB,.12);
        for(double k:sides){
            lamp({34.81,12.27*k,11.22});
            block(35,8.88*k,11.11,.35,1.17,1.31,AMBER);
            V a={35.,k*5.12,10.62};
            rail({a,a+X*.68,a+X*.68-Z*1.82,a-Z*1.82},.165,STEEL);
        }
        vent({34.95,0,11.35},7.46,1.83,11,Y,Z);
        for(double x:{-29.,-18.1,-7.2,13.6,24.5})
          for(double k:sides)block(x,k*13.66,11.26,9.32,6.63,.79,HULL,.59);
    }
    if(t==0||t==2){
        for(double k:sides){
            for(double x:{-29.,-18.1,-7.2,13.6,24.5})tire(x,13.99*k,5.04);
            locker({3,13.76*k,7.52},8.24,5.82,6.02);
            for(int j=0;j<3;j++)block(3,16.84*k,6.94+j*1.55,6.88,.53,.34,HUB);
            block(0,13.78*k,11.36,68.22,6.53,1.01,HUB,.94);
        }
    }else skirts(69,13.23,6.99,3);
    block(-1,0,11.51,68.4,30.2,2.73,HULL,1.9,.35);
    for(double k:sides){
        double y=15.33*k;
        for(int i=0;i<6;i++){
            double x=-30.9+7.79*i;
            block(x,y,12.44,7.53,2.93,2.16,i==1||i==4?TEAM:PANEL,.21);
            block(x,y+k*1.52,12.37,2.74,.19,.73,i%2?AMBER:IVORY);
        }
        block(-35,y*.87,10.43,.48,3.9,1.16,RED);
    }
    if(t==3){
        shape({rect({-1,0,10},68,32,3),rect({-2,0,15.6},67.8,33,3.3),
            rect({-4,0,22.82},61,27.63,4.86),rect({-4.2,0,23.2},60.25,26.91,5)},HULL);
        for(double k:sides){
            for(int j=0;j<6;j++){
                V a={-27.+9.36*j,k*15.13,18.73};
                V v={0,.94*k,.342};
                box(a,9.12,2.05,7.81,j==4?TEAM:PANEL,.55,.25,X,v);
                box(a+v*1.06+Z*1.51,5.71,.63,1.94,SHADE,.38,.15,X,v);
                box(a+v*1.41+Z*1.51,4.63,.25,.98,WINDOW,.09,.05,X,v);
                for(double q:sides)rod(a+X*(q*3.39),a+X*(q*3.39)+v*1.3,.21,BOLT,6);
            }
            vent({-23.07,7.24*k,23.29},12.07,8.26,12);
            hatch({12.68,6.61*k,23.37},3.68,PANEL);
            lamp({32.47,10*k,14.14});
            V a={29.53,5.22*k,19.66},d={.84,0,.542};
            box(a,9.81,3.03,1.5,SHADE,.37,.13,Y,{-d.z,0,d.x});
            box(a+d*.87,8.56,1.92,.42,WINDOW,.28,.1,Y,{-d.z,0,d.x});
            whip({-28,10*k,23.36},8.7);
            locker({-6.3,10*k,24.74},12.44,4.52,3.24);
        }
        block(20.48,0,23.31,3.71,22.1,.24,TEAM);
        block(-5,0,23.34,21,13,.31,SHADE,.59);
        for(double q:sides)block(-5,q*3.25,23.72,20.82,6.34,.57,PANEL,.21);
        for(double s:sides)block(-5,1.53*s,24.08,10.25,1.31,.12,IVORY);
        block(-35.44,0,14.59,1.14,18.22,13.54,SHADE,.39);
        for(double k:sides){
            block(-36.09,k*4.24,14.49,.58,8.22,12.69,PANEL,.21);
            block(-36.41,k*4.22,17.72,.32,5.9,2.7,LINK);
            block(-36.6,k*4.22,17.72,.13,5.11,1.97,WINDOW);
            for(double t:sides)block(-36.36,k*8.04,14.8+4.5*t,.76,2.21,.96,HUB);
            block(-36.42,k*4.22,11.16,.22,8.1,1.36,TEAM);
            V p={-36.41,1.12*k,14.32};
            rail({p,p-X*.44,p-X*.44-Z*1.78,p-Z*1.78},.14,STEEL);
        }
        block(-36.41,0,7.92,2.18,20.81,.74,HUB);
        block(32.83,0,11.77,2.51,23.4,3.76,SHADE,.46);
        vent({34.18,0,12.08},11.9,2.66,11,Y,Z);
        return;
    }
    if(t==0){
        cab(0,24,-5.9,17.22,25.2);
        block(23.32,8.52,17.71,17.3,11.27,10.33,PANEL,.86);
        vent({32.01,8.39,18.36},9.28,6.87,12,Y,Z);
        vent({24,8.38,22.93},11.15,8.4,11);
        lamp({32,11.13,13.33});
        block(22,14.28,17.55,16.49,.59,2.82,TEAM);
        disk(-12,0,15,12.88,4.72,SHADE,36);
        block(-12,0,18.41,35.94,19.25,4.36,HULL,2.74,.33);
        for(double k:sides){
            locker({-24,k*11.77,16.61},14.95,5.52,7.13);
            locker({-8,k*11.77,16.61},14.95,5.52,7.13);
            V a={3,10.33*k,18.79},b={-26,k*10.33,24.5};
            rod(a,a+(b-a)*.53,1.76,HUB);rod(a+(b-a)*.51,b,1.28,STEEL);
            rod(a+(b-a)*.49,a+(b-a)*.54,1.96,LINK);
            block(3,10.33*k,16.38,4.64,4.43,8.15,PANEL,.51);
            rod(a,a+Y*(k*2.7),1.44,LINK);rod(a,a+Y*(k*2.93),.78,STEEL);
            block(-25,8.2*k,22.34,8.43,4.51,11.01,PANEL,.52);
            rod(b-Y*3,b+Y*3,1.96,LINK);
            rod(b,b+Y*(k*3.3),1.22,BRONZE);
            for(double x:{-30.,8.5}){
                V leg={x,14.65*k,13.76};
                rod(leg-Z*5.89,leg+Z*6.1,1.43,HUB);
                rod(leg+Z*5.1,leg+Z*6.11,1.58,SHADE);
                rod(leg+Z*6.1,leg+Z*6.37,.81,BOLT,6);
                for(int j=0;j<3;j++)rod(leg+Z*(1.7+.95*j),leg+Z*(2.18+.95*j),1.5,BRONZE);
                rod(leg-Z*6.18,leg-Z*2.09,.98,STEEL);
                rod(leg-Z*6.41,leg-Z*5.54,2.08,LINK);
            }
        }
        block(-9,0,25.91,43.08,10.91,7.37,TEAM,1.37,.53);
        block(10,0,26,27,7.61,5.67,PANEL,.87,.24);
        block(18.9,0,26,15.11,5.61,4.31,STEEL,.41);
        for(double x:{-23.,-19.,8.,11.7})block(x,0,25.91,1.4,11.22,7.77,HUB,.51);
        for(int j=0;j<2;j++)rod({-27,j*3.-1.5,29.71},{20,j*3.-1.5,29.71},.229,LINK);
        block(26.58,0,26.31,3.91,7.66,6.71,BRONZE,.61);
        for(int j=-2;j<=2;j++)block(28.58,j*1.47,26.33,.16,.79,6.3,LINK);
        label({-5,-5.49,26.14},X,Z,3.21,36);
        label({-5,5.49,26.14},X,Z,3.21,36);
        label({-30.56,0,25.93},Y,Z,3.6,36);
        for(double k:sides){
            for(int j=0;j<2;j++){
                double x=-23.9+15.9*j;
                block(x,14.53*k,16.81,13.66,.38,5.44,SHADE,.38,.21);
                block(x,14.77*k,16.77,12.94,.17,4.91,HULL,.32,.11);
                for(double n:sides){
                    block(x+n*4.9,14.94*k,18.12,.66,.34,1.36,HUB,.08,.07);
                    block(x+n*4.9,14.94*k,14.61,1.45,.32,.37,STEEL);
                }
                for(int l=0;l<6;l++)block(x-4.5+l*1.78,15*k,16.52,.36,.24,1.94,LINK,.09);
            }
            for(double q:sides)block(-27.4,4.76*k,25.96+q*2.96,6.25,1.62,.34,HUB);
            rail({{-31.6,11*k,18.9},{-31.6,11*k,22.23},{-21.72,11*k,22.23},{-21.72,11*k,20.21}},.177,STEEL);
            for(int l=0;l<3;l++)block(-26.81+l*3.32,k*5.54,25.91,.46,.47,6.61,HUB);
            for(int l=0;l<4;l++)block(-15.83+l*4.81,k*5.54,24.21,.72,.48,2.21,BRONZE);
            rod({-24.,k*5.55,27.89},{6.,k*5.55,27.89},.19,STEEL,8);
        }
        packRoll({-9,11.86,21.65},12.61,1.63);
        packRoll({-11,-11.86,21.63},9.12,1.64);
        for(int n=0;n<9;n++)block(-16.91+n*2.88,0,29.76,.34,9.15,.22,HUB);
        for(double k:sides)block(-6.7,k*3.46,29.72,26.6,1.6,.23,SHADE);
        for(int j=0;j<4;j++)block(-29.8,-4.3+j*2.93,26.1,1.36,.29,5.9,HUB);
    }else if(t==1){
        cab(1,23.3,0,27.21,24.87);
        block(-11.16,0,18.66,43.48,26.57,12.52,HULL,1.53);
        for(double k:sides){
            double y=8.74*k;
            for(int j=0;j<3;j++){
                double x=-25.5+14.18*j;
                vent({x,13.46*k,19.54},11.86,7.36,10,X,Z*(-k));
                block(x,13.52*k,15,13.77,.68,1.96,TEAM);
            }
            rod({-32.22,y,25.77},{8.68,y,25.77},4.64,PANEL,32);
            for(double x:{-31.5,-20.,-5.,7.}){
                rod({x-.51,y,25.77},{x+.51,y,25.77},4.85,LINK,24);
                block(x,y,25.44,1.36,10.38,1.11,STEEL);
            }
            disk(-11.6,y,30.37,1.82,.77,SHADE);
            disk(-11.6,y,30.81,1.47,.37,BRONZE);
            rod({11.49,y,15.2},{11.49,y,32.17},1.04,LINK);
            rod({11.49,y,18.82},{11.49,y,28.17},1.39,STEEL);
            for(int j=0;j<7;j++)disk(11.49,y,19.1+j*1.32,1.43,.24,LINK);
        }
        block(-11.16,0,26.31,41.56,8.26,4.19,TEAM,.62);
        for(int j=0;j<3;j++)vent({-25.+j*13.43,0,28.46},11.46,6.46,10);
    }else{
        cab(2,23.4,0,24.04,23.72);
        block(-10,0,16.32,41.22,25.96,7.37,HULL,2.98,.48);
        for(double k:sides){
            for(int j=0;j<5;j++){
                double x=-26.51+j*8.16;
                locker({x,12.17*k,17.37},7.93,6.4,8.17,j==1||j==3?TEAM:HULL);
                for(double q:sides)block(x+q*1.46,15.48*k,17.3,.72,.24,4.96,SHADE);
            }
            whip({-27,8*k,21.42},9.44);
            vent({-25,4*k,20.07},6.68,6.04,9);
            V a={-11,10.04*k,26.1};
            rod(a,a+Y*(3.3*k),3.88,HUB,28);
            rod(a,a+Y*(3.51*k),2.69,TEAM,24);
            rod(a,a+Y*(3.75*k),1.74,LINK,24);
        }
        disk(-11,0,20,10.63,1.27,LINK,36);
        disk(-11,0,21.28,9.92,1.55,TEAM,36);
        disk(-11,0,22.28,9.21,1.17,HUB,36);
        V a={-11,0,24.52},d={.39,0,.921},u={.921,0,-.39};
        rod(a,a+d*4.36,4.19,SHADE,32,6.68);
        rod(a+d*3.88,a+d*6.02,6.68,PANEL,40,10.92);
        rod(a+d*5.88,a+d*6.43,11.11,EDGE,40);
        rod(a+d*6.43,a+d*6.61,10.38,HULL,40);
        rod(a+d*6.61,a+d*6.72,5.41,SHADE,40);
        for(int j=0;j<12;j++){
            V r=u*cos(TAU*j/12)+Y*sin(TAU*j/12);
            rod(a+d*6.72+r*2.,a+d*6.72+r*10.81,.086,HUB);
            if(j%4==0)rod(a+d*6.72+r*8.66,a+d*13,.18,STEEL);
        }
        rod(a+d*12.09,a+d*13.68,1.79,SHADE);
        rod(a+d*13.48,a+d*14,1.46,SIGNAL);
    }
}
void build(int i){
    m=Mesh();
    if(i<4){lower(i);upper(i);}
    else carrier(i-4);
}
