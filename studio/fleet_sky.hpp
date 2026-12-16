// Tapered surfaces with a rounded leading edge and a thin trailing seam.
inline Ring foilSection(V c,V up,double chord,double thickness){
    return {c+X*(chord*.5),c+X*(chord*.39)+up*(thickness*.77),
            c+X*(chord*.16)+up*thickness,c-X*(chord*.5)+up*.09,
            c-X*(chord*.5)-up*.09,c+X*(chord*.16)-up*(thickness*.56),
            c+X*(chord*.39)-up*(thickness*.52)};
}
inline void wing(V root,V tip,double in,double out,double thick,int mat,int accent=TEAM){
    V u=(tip-root).unit(),up=X.cross(u).unit();
    if(up.z<0)up=up*(-1);
    auto section=[&](double t){
        Ring r=foilSection(root+(tip-root)*t,up,in+(out-in)*t,thick*(1-.72*t));
        if(u.y>0)reverse(r.begin(),r.end());
        return r;
    };
    shape({section(0),section(.27),section(.76)},mat);
    shape({section(.76),section(.84)},accent);
    shape({section(.84),section(1)},mat);
    // Panel seams follow the taper and the local foil section.
    auto top=[&](double t,double f){
        double c=in+(out-in)*t,k=thick*(1-.72*t),h=.09+(k-.09)*(f+.50)/.66;
        return root+(tip-root)*t+X*(c*f)+up*h;
    };
    bar(top(.16,-.32),top(.94,-.32),.052,LINK,5);
    if(in>9.0){
        for(double t:{.33,.63,.92})bar(top(t,-.49),top(t,.15),.039,HUB,5);
        // Raised edge, painted tip and service panels conform to the foil,
        // including the dihedral. Both sides use the same winding.
        bar(top(.25,.14),top(.97,.14),.115,EDGE,7);
        auto band=[&](double a,double b,double left,double right,int dye){
            V h=up*.056;
            V p=top(a,left)+h,q=top(a,right)+h,r=top(b,right)+h,t=top(b,left)+h;
            if(u.y>0)quad(p,q,r,t,dye);else quad(p,t,r,q,dye);
        };
        band(.703,.748,-.485,.14,accent);
        band(.866,.91,-.455,.09,accent==RED?HULL:IVORY);
        band(.28,.56,-.279,-.102,mat==IVORY?STEEL:SHADE);
        for(int j=0;j<4;j++)band(.304+j*.058,.33+j*.058,-.298,-.12,EDGE);
        for(double t:{.354,.58,.956})
            bar(top(t,-.163),top(t,.109),.099,STEEL,6);
        bar(top(.39,-.41),top(.51,-.41),.095,STEEL);
        bar(top(.83,-.41),top(.93,-.41),.086,STEEL);
    }
}
inline void fin(V foot,V tip,double in,double out,int accent=TEAM){
    auto s=[&](double t){
        Ring r=foilSection(foot+(tip-foot)*t,Y,in+(out-in)*t,.71-.45*t);
        if(tip.z<foot.z)reverse(r.begin(),r.end());
        return r;
    };
    shape({s(0),s(.42),s(.79)},HULL);
    shape({s(.79),s(1)},accent);
    for(double side:sides){
        bar(foot-X*(in*.27)+Y*(.31*side),tip-X*(out*.27)+Y*(.15*side),.05,HUB);
        if(in>7.)bar(foot+Y*(.31*side)+(tip-foot)*.68,foot+Y*(.31*side)+(tip-foot)*.68+X*1.97,.22,IVORY);
    }
}
inline void fanBlades(V c,double r,int number,int axis,bool moving=true){
    V a=axis==0?X:axis==1?Y:Z;
    V u=axis==0?Y:X,v=a.cross(u);
    int part=axis==0?26:axis==1?27:28;
    Joint spinner(moving?part:0,c);
    double width=clamp(r*.103,.62,1.77);
    for(int i=0;i<number;i++) {
        V d=u*cos(TAU*i/number)+v*sin(TAU*i/number),cross=a.cross(d);
        slab(c+d*(r*.481),r*.891,width,.29,LINK,d,cross);
        slab(c+d*(r*.94),r*.083,width,.3,IVORY,d,cross);
        slab(c+d*(r*.992),r*.027,width,.31,AMBER,d,cross);
        bar(c,c+d*(r*.18)+a*.11,.22,STEEL);
    }
    tube(c-a*.47,c+a*.68,clamp(r*.064,.57,1.54),HUB,16);
    tube(c+a*.63,c+a*1.16,clamp(r*.044,.46,1.02),EDGE,14);
}
inline void podMotor(V c,double length,double r,int paint=HUB){
    V a=c-X*(length*.5),b=c+X*(length*.5);
    rod(a,b,r,paint,18,r*1.14,.29);
    tube(a-X*.26,a+X*.47,r*1.02,STEEL,18);
    tube(a-X*.31,a-X*.21,r*.87,LINK,18);
    for(double t:{.13,.73}) {
        V o=a+X*(length*t);
        tube(o,o+X*.31,r*(1.023+t*.14),STEEL,16);
    }
    tube(b-X*.69,b+X*.19,r*1.2,EDGE,18);
    tube(b+X*.14,b+X*.23,r*1.01,GRILLE,18);
    tube(b+X*.22,b+X*.48,r*.34,STEEL,12,r*.16);
}
inline void glassDome(V p,double l,double w,double h){
    bead(p,{l,w,h},WINDOW,24);
    // Longitudinal canopy seals and a sun strip following the glass dome.
    for(double sign:sides){
        V last={};
        for(int j=0;j<12;j++){
            double a=TAU*(.075+.031*j);
            V q=p+V{l*cos(a),sign*w*.82*sin(a),h*.59*sin(a)};
            if(j)bar(last,q,.135,LINK);
            last=q;
        }
    }
    for(double t:{-.53,.26}) {
        double f=sqrt(1.-t*t);
        V last={};
        for(int j=0;j<=9;j++){
            double a=TAU*j/18;
            V v=p+V{t*l,w*f*cos(a),h*f*sin(a)};
            if(j)bar(last,v,.143,EDGE);
            last=v;
        }
    }
}
inline void jet(int style){
    // ORCA, BEAG, HORNET, BPLN. Width, sweep, canopy and tail plan differ.
    struct Plan {double nx,ax,rt,tip,span,cr,ct,eng,canopy;bool twins;};
    constexpr Plan plan[]={{28,-23,1.6,-10,22,17,6,3.96,9.18,false},
        {32,-23,2.01,-15,24,23,4.31,4.14,11.79,true},
        {21,-17,.77,-6.44,16,12.5,4.4,2.68,7.58,true},
        {35,-24,-4,-19.37,21.75,29,5.61,4.64,13.54,false}};
    auto p=plan[style];
    double z=8,sz=style==2?.79:1.,barrel=style==3?4.94:4.22;
    lathe({{p.ax,1.26,z,1.3},{p.ax+4,3.31*sz,z,2.57*sz},{-7,barrel*sz,z,3.72*sz},
           {4,barrel*sz,z,3.87*sz},{p.canopy+3,3.31*sz,z+.27,3.34*sz},{p.nx-4,1.22,z-.31,1.29},
           {p.nx,.24,z-.53,.21}},HULL,22);
    glassDome({p.canopy,0,z+2.82*sz},6.83*sz,2.54*sz,2.54*sz);
    for(double s:sides) {
        wing({p.rt,s*2.01,z},{p.tip,p.span*s,z+.81},p.cr,p.ct,1.32*sz,HULL);
        // Recessed panels, strips near the wing root and access seams.
        V at={-6.5*sz,3.97*sz*s,z+1.28*sz};
        slab(at,8.2*sz,1.21,.86,PANEL);
        for(int j=0;j<5;j++)slab(at+X*((j-2)*.88)+Z*.45,.5,.91,.11,GRILLE);
        bar({p.canopy+4,1.96*sz*s,z+2.45*sz},{3,2.6*sz*s,z+2.97*sz},.087,HUB);
        double eng=style==3?4.19:p.eng;
        podMotor({p.ax*.46,s*eng,z-1.01},-p.ax*1.02,2.13*sz,HUB);
        if(style!=3)wing({p.ax+5.11,s*1.71,z+.63},{p.ax+1,s*12.18*sz,z+1.51},8.47*sz,3.23*sz,.73*sz,HUB,PANEL);
        if(p.twins)fin({p.ax+5,s*4.31*sz,z+1.3},{p.ax+1,s*6.18*sz,z+10.24*sz},10.09,4.03);
        bar({p.nx*.41,s*2.24,z+2.27},{p.nx*.63,s*1.69,z+1.86},.27,TEAM);
        tube({p.tip-1.71,p.span*s,z+.73},{p.tip+1.48,p.span*s,z+.73},.46,s>0?RED:SIGNAL,10);
        for(int j=0;j<4;j++){
            V a={p.rt-4.81-j*1.26,s*(p.eng+2.44),z+.68};
            slab(a, .57,3.11,.19,LINK);
        }
        if(style==3){
            tube({-16.,s*8.,z-1},{3,s*8.,z-1},1.33,PANEL,14,.76);
            bar({-9,s*6.5,z+1.21},{-14,s*16.5,z+1.21},.46,TEAM);
        }
    }
    // Distinct dorsal silhouettes keep small aircraft legible at field scale.
    double spineZ=z+3.53*sz;
    if(style==1){
        for(double side:sides){
            V a={-14.,side*2.78,z+1.21},b={-5.,side*2.71,z+3.43},c={7.4,side*2.28,z+2.91};
            tube(a,b,1.03,SHADE,10,1.26);
            tube(b,c,1.26,PANEL,10,.29);
            bar(b+Z*1.22,c+Z*.29,.27,TEAM);
        }
    }else if(style==2){
        for(double side:sides){
            V q={p.tip,side*p.span,z+.69};
            fin(q,q+V{-1.1,.48*side,2.76},3.43,1.46);
        }
    }else if(style==3){
        lathe({{-17.,.56,spineZ-1.6,.57},{-7.,2.71,spineZ,1.16},
               {4.,2.41,spineZ,.93},{7.,1.,spineZ,.59}},PANEL,14);
        grate({-1.7,0,spineZ+1.06},7.43,3.16,6);
    }else{
        for(double side:sides){
            V a={-3.,5.33*side,z+1.11};
            tube(a-X*5.1,a+X*4.2,1.41,PANEL,14,1.08);
            tube(a+X*4.2,a+X*4.42,1.11,LINK,12,.98);
            tube(a+X*4.4,a+X*4.53,.77,GRILLE,12);
            bar(a+X*3.9+Z*1.09,a-X*4.2+Z*1.42,.29,TEAM);
        }
    }
    if(style!=3){
        fleet::p({-.54,0.,spineZ},7.42,2.42,1.49,PANEL,.77);
        grate({-.54,0.,spineZ+.81},5.19,1.79,5);
    }
    if(!p.twins)fin({p.ax+6,0,z+2.02},{p.ax+1,0,z+12.67},11.56,5.49);
    if(style==1)for(double s:sides)wing({11,s*2.41,z+1.12},{7,s*8.33,z+2.03},6.1,1.02,.52,HUB);
}
inline void transportPlane(int style){
    bool civil=style==0,tilt=style==1,spy=style==2,liner=style==3;
    double l=civil?57:tilt?49:spy?53:liner?83:77,span=civil?36:tilt?23:spy?34:liner?35:40;
    double x=l*.5,z=civil?10:tilt?9:spy?9:11,r=civil?3.71:tilt?4.67:spy?4.06:6.63;
    lathe({{-x,.8,z+r*.72,.68},{-x*.82,r*.43,z+r*.6,r*.51},{-x*.48,r*.87,z+.46,r*.87},
           {-x*.14,r,z,r},{x*.51,r,z,r},{x*.76,r*.91,z-.15,r*.92},
           {x*.9,r*.72,z-.68,r*.67},{x,.71,z-1.1,.81}},HULL,20);
    glassDome({x*.724,0,z+r*.513},r*.89,r*.86,r*.43);
    for(double s:sides){
        double level=z+r*(liner?-.5:.61);
        wing({1,s*2,level},{liner?-14.:civil?-3.1:-8.,span*s,level+1.27},civil?9.46:15.5,tilt?8.:4.17,1.2,civil||liner?IVORY:PANEL,civil?RED:TEAM);
        wing({-x*.81,s*1.16,z+3},{-x*.93,s*(civil?9.31:13.91),z+4.12},8.3,3.71,.84,PANEL,civil?RED:TEAM);
        if(tilt){
            V a={-8,s*span,level+2.31};
            rod(a-Z*4.41,a+Z*4.21,2.13,HUB,14,2.67);
            fanBlades(a+Z*5.52,15.17,3,2);
            fin({-x*.84,s*8.2,z+3},{-x*.96,s*8.2,z+12.47},7.45,3.31);
        }else if(!civil) {
            for(int j=0;j<(liner||spy?1:2);j++) {
                double yy=span*(.334+.27*j),xx=(liner?-4.:1.)-j*3.62;
                V o={xx,s*yy,level-2.48};
                podMotor(o,12.75,liner?3.13:2.18,liner?IVORY:HUB);
                if(!liner)fanBlades(o+X*7.54,5.78,4,0);
            }
        }
        if(tilt||spy) {
            for(int j=0;j<4;j++){
                V o={-5.+j*3.58,s*r*.99,z+.41};
                tube(o-Y*(s*.21),o+Y*(s*.18),.78,HUB,12);
                tube(o+Y*(s*.16),o+Y*(s*.21),.58,WINDOW,12);
            }
            slab({0,s*r*.963,z-1.07},15.44,.33,.48,TEAM);
        }
        if(!tilt&&!spy){
            int windows=liner?14:civil?4:7;
            for(int j=0;j<windows;++j){
                double xx=x*(-.36+j*.91/windows);
                p({xx,s*r*.974,z+.96},liner?1.3:civil?2.71:1.73,.38,1.47,WINDOW,.15,.08);
            }
            slab({x*.09,s*r*.982,z-.39},x*1.02,.33,.83,civil?RED:TEAM);
        }
    }
    // A continuous upper livery stripe bends around the cabin shoulder.
    for(double side:sides){
        int livery=civil?RED:TEAM;
        V ledge={0.,r*.79*side,z+.62*r};
        line({{-x*.64,side*r*.58,z+r*.57},ledge-X*(x*.14),ledge+X*(x*.51),
              {x*.77,side*r*.69,z+.53*r}},civil?.224:.39,livery);
        if(civil){
            bar({6,side*2.2,z-.41},{-.51,side*23.1,z+.61*r+.9},.187,STEEL);
        }else if(liner||(!tilt&&!spy)){
            V door={x*.56,side*r*.951,z+.33};
            p(door,4.74,.73,5.64,EDGE,.63);
            slab(door+Y*(side*.41),3.99,.21,4.86,PANEL);
            tube(door+Z*.81,door+Z*.81+Y*(side*.68),.968,WINDOW,12);
            bar(door+V{-.91,.57*side,-.83},door+V{.31,.57*side,-.83},.16,HUB);
        }else if(tilt){
            for(int j=0;j<3;j++)bar({-10.+j*2.76,sqrt(1.-.49)*side*r,z+r*.72},
                {-11.4+j*2.76,.27*side*r,z+r*.99},.34,SHADE);
        }
    }
    if(!spy){
        V ridge={-x*.07,0.,z+r-.16};
        p(ridge,5.21,2.71,1.43,IVORY,.62);
        button(ridge+Z*.94,.57,.71,RED,9);
        fin({-x*.39,0,z+r*.81},{-x*.44,0,z+r+1.86},2.72,.92,LINK);
    }
    if(!tilt)fin({-x*.77,0,z+r*.76},{-x*.91,0,z+r+9.71},11.57,4.05,civil?RED:TEAM);
    if(civil){
        tube({x-3.81,0,z-1},{x+2.21,0,z-1},2.11,LINK,14,1.71);
        fanBlades({x+2.42,0,z-1},7.48,3,0);
        for(double s:sides){
            bar({4,s*1.7,z-2},{7,s*5.27,2.11},.31,HUB);
            tube({7,s*4.76,2.11},{7,s*5.86,2.11},1.53,RUBBER,16);
        }
    }
    if(spy){
        V a={-3,0,z+8.77};
        tube(a-Z*6,a,.92,LINK,12);
        Joint rotor(25,a);
        bead(a,{9.61,9.61,1.3},HUB,18);
        slab(a+Z*1.18,12.8,2.04,.38,TEAM);
        ring(a,X,Y,9.52,.29,IVORY,32);
        ring(a+Z*.82,X,Y,6.61,.21,TEAM,24);
        button(a+Z*1.29,1.73,.36,STEEL);
    }
}
inline void rotorcraft(int style){
    bool utility=style==0,assault=style==1,siege=style==2||style==3,parked=style==3;
    double nose=utility?18:assault?21:siege?19:20;
    double stern=utility?-30:assault?-34:siege?-33:-31;
    double r=utility?5.9:assault?5.65:siege?6.19:4.1,z=9.28;
    lathe({{stern,.89,14.61,1.36},{stern+6,1.34,13.61,1.92},{-13,2.5,11,3.12},{-9,r*.91,z+1,r*.98},
           {1,r,z,r},{10,r*.88,z-.44,r*.91},{nose-3,r*.71,z-.98,r*.7},{nose,.73,z-2,.69}},HULL,20);
    glassDome({nose-6.84,0,z+1.19},6.34,r*.86,3.93);
    if(assault||style==4)glassDome({nose-12.66,0,z+3.31},4.31,3.22,3.22);
    double high=z+r+4.18;
    for(double s:sides) {
        podMotor({-4,s*3.67,z+r*.68},10.24,1.66,LINK);
        // Door rail, foothold, grab handle and small tail band.
        bar({-8,s*(r-.81),z+3.87},{4,s*(r-.81),z+3.87},.13,STEEL);
        line({{1,s*(r-.8),z-2.74},{1,s*(r+.68),z-3.67},{-5,s*(r+.68),z-3.67},{-5,s*(r-.91),z-2.74}},.13,HUB);
        bar({stern+5.4,s*1.33,13.7},{stern+5.4,s*1.33,14.81},.19,TEAM);
        bar({stern+7.4,s*1.47,13.5},{stern+7.4,s*1.47,14.61},.19,TEAM);
        if(utility||siege){
            p({-1,s*r*.939,z+.41},9.11,.86,7.62,PANEL,.27);
            for(double t:sides)slab({-1+t*2.19,s*(r+.12),z+1.47},3.86,.24,3.16,WINDOW);
            slab({-1,s*(r+.12),z-1.66},8.09,.21,1.46,TEAM);
            slab({2.41,s*(r+.25),z-.72},1.03,.44,.35,STEEL);
        }else{
            for(int k=0;k<3;k++) {
                V a={-5.7+3.31*k,s*(r-.17),z+.32};
                p(a,3.09,.51,2.33,HUB,.29);
                slab(a+Y*(s*.27),2.61,.28,1.84,WINDOW);
            }
            slab({-2.45,s*(r-.11),z-1.33},9.6,.29,.56,TEAM);
        }
        if(assault||siege||style==4){
            wing({0,s*3.64,z-1.86},{-2,s*15.83,z-2.36},7.13,3.04,.67,HUB);
            for(double y:{9.83,13.67})tube({-6,s*y,z-4.04},{2.11,s*y,z-4.04},1.11,LINK,12);
        }
        for(double xx:{-7.41,9.57}){
            V hub={xx,s*(parked?8.31:4.29),1.79};
            bar({xx,s*2.21,z-1.81},hub,.43,STEEL);
            bar({xx-3.41,s*1.51,z-1.46},hub,.28,HUB);
            if(!parked&&!utility)tube(hub,hub+Y*(s*.79),.73,STEEL,10);
        }
        if(utility||parked)line({{-10,s*(parked?8.31:4.29),1.71},{10,s*(parked?8.31:4.29),1.71},{12,s*(parked?8.31:4.29),2.72}},.43,LINK);
        else for(double xx:{-7.41,9.57})tube({xx,s*3.66,1.86},{xx,s*4.92,1.86},1.42,RUBBER,14);
        wing({stern+5,s*.52,13.41},{stern+2,s*7.84,13.7},4.83,2.26,.49,HULL);
    }
    tube({stern,0,17.01},{stern,1.91,17.01},.41,STEEL,10);
    bead({nose-.61,0,z-2.21},{1.06,1.23,.89},LINK);
    tube({nose,0,z-2.33},{nose+.57,0,z-2.33},.43,WINDOW,10);
    lantern({stern-1.81,0,20.22},RED);
    fin({stern+2,0,14},{stern-2,0,20.33},6.18,2.73);
    fanBlades({stern,1.88,17.01},4.94,4,1,!parked);
    tube({0,0,z+3.92},{0,0,high},.89,STEEL,14);
    for(double side:sides){
        // Wrap the crew compartment, keeping the moving disc clear.
        V shoulder={-3.27,side*(r-.14),z+3.09};
        tube(shoulder-X*4.41,shoulder+X*3.44,.78,HUB,12);
        for(int j=0;j<4;j++){
            V q=shoulder-X*(3.1-1.64*j);
            tube(q-X*.31,q+X*.31,.89,j==0?TEAM:STEEL,10);
        }
        V a={-6.,side*(r+.44),z-2.28};
        line({a-Y*side,a,a+V{1.,side*.55,-.76},a+V{6.24,side*.55,-.76},a+X*7.14-Y*side},.29,STEEL);
        fin({stern+5.,side*.57,13.64},{stern+.86,side*1.32,18.64},6.89,2.67,TEAM);
        if(assault){
            V c={-3.,7.07*side,7.99};
            tube(c-X*5.9,c+X*3.16,1.26,SHADE,12,1.64);
            tube(c+X*3.16,c+X*4.31,1.64,TEAM,12,1.23);
        }
        if(parked)boxSide({-6.,side*6.,z-1.93},5.31,2.86,3.37,CANVAS,2);
    }
    button({0,0,high-1.56},1.78,1.14,HUB);
    button({0,0,high-.83},1.33,.61,STEEL);
    if(parked) {
        slab({-9,0,high-1.24},32,2.19,.37,LINK);
        Joint head(1);
        p({0,0,high},8.14,6.33,3.72,HUB);
        spine({3,0,high+.63},{26,0,high+15.26},1.27,PANEL);
    }else fanBlades({0,0,high},siege?31.44:utility?23.8:25.77,siege?6:assault?5:4,2);
}
inline void dirigible(){
    lathe({{-40,.7,23,.73},{-36,5.6,23,5.52},{-28,10.43,23,10.27},{-17,14.24,23,13.81},
           {1,15.38,23,15.09},{14,14.46,23,14.12},{25,11.86,23,11.49},{33,8,23,8.1},{38,3.51,23,3.52},{39,.66,23,.74}},HULL,32);
    for(int j=0;j<16;j++){
        V d=Y*cos(TAU*j/16)+Z*sin(TAU*j/16);
        line({V{-36,0,23}+d*5.54,V{-28,0,23}+d*10.42,V{-17,0,23}+d*14.16,V{1,0,23}+d*15.34,
           V{14,0,23}+d*14.37,V{25,0,23}+d*11.69,V{33,0,23}+d*8.09,V{38,0,23}+d*3.55},.123,HUB);
    }
    for(double u:{-21.,17.})ring({u,0,23},Y,Z,u<0?12.94:13.74,.54,TEAM,32);
    for(double s:sides) {
        wing({-26,s*7.12,23},{-37,s*21.27,23},21.66,9.49,.83,HUB);
        fin({-26,0,23+s*8.37},{-38,0,23+s*20.94},20.26,9.75);
        V c={-5,s*15.7,12.24};
        podMotor(c,15.44,3.19,TEAM);
        bar({-8,s*6.71,9.6},c,.69,STEEL);
        fanBlades(c-X*8.1,6.88,4,0);
        // Painted eyes and a serrated nose marking on the fabric.
        bead({29,s*10.34,23.71},{3.77,.82,1.84},IVORY);
        bead({30,s*10.81,23.79},{1.61,.71,1.29},RED);
        for(int j=0;j<5;j++){
            V a={25.81+j*2.14,s*(10.77-j*1.17),18.21+j*.4};
            face(a,a+V{2.12,-1.08*s,.4},a+V{.9,-.93*s,-1.81},IVORY);
        }
    }
    shield({0,0,7.28},34.21,10.46,8.19,HUB,2.31);
    p({12,0,6.87},10.31,9.96,4.26,WINDOW,2.16);
    for(double s:sides){
        for(int i=0;i<6;i++)slab({-12.61+i*3.71,s*5.31,7.27},2.72,.46,2.89,i%3?LINK:TEAM);
        line({{-14,s*4,8},{-21,s*8,14},{-.31,s*5,9.13},{13,s*9.71,14.71},{14,s*4.56,8}},.27,STEEL);
    }
}
inline void saucer(){
    tube({0,0,1},{0,0,6.5},4.2,HUB,36,22.11);
    disk(0,0,7,23.71,1.39,LINK,48);
    tube({0,0,7.62},{0,0,12.16},23.71,PANEL,48,12.21);
    button({0,0,12.51},12.34,1.13,TEAM,36);
    bead({0,0,12.81},{10.56,10.56,6.47},WINDOW,24);
    button({0,0,19.03},4.78,1.07,STEEL,24);
    for(int j=0;j<12;j++) {
        V d=course(TAU*j/12);
        bar(d*22.16+Z*8.71,d*12.32+Z*12.38,.29,HUB);
        bar(d*12.32+Z*12.38,d*4.14+Z*19.07,.25,BRONZE);
    }
    for(int j=0;j<12;j++) {
        V d=course(TAU*j/12+TAU/24),s=Z.cross(d);
        for(int k=0;k<4;k++){
            V a=d*(15.3+1.17*k)+Z*(11.05-.46*k);
            slab(a,.65,3.54,.32,k==0?STEEL:HUB,d*.927-Z*.38,s);
        }
    }
    button({0,0,19.66},3.77,.28,HUB,20);
    button({0,0,19.85},2.69,.21,SIGNAL,20);
    Joint spin(30,{0,0,7.38});
    for(int j=0;j<24;j++) {
        V d=course(TAU*j/24);
        box(d*23.64+Z*7.41,2.14,5.4,2.03,j%3?HUB:TEAM,.49,.17,d,Z.cross(d));
        slab(d*24.75+Z*7.41,.29,3.72,.99,SIGNAL,d,Z.cross(d));
    }
}
inline void effectBody(int style){
    // Compact visual-only routes for the game's airborne effect actors.
    double l=style==0?28:style==1?24:32,r=style==2?3.43:2.39;
    lathe({{-l*.5,r*.8,5,r*.8},{-l*.41,r,5,r},{l*.24,r,5,r},{l*.39,r*.7,5,r*.7},{l*.5,.18,5,.18}},style==0?HUB:HULL,16);
    for(double s:sides)wing({-l*.26,s*r*.67,5},{-l*.43,s*r*(style+1.75),5},l*.31,l*.16,.39,HUB);
    tube({l*.13,0,5},{l*.19,0,5},r+.06,TEAM,16);
    // High contrast livery for very brief effect sprites.
    for(int i=0;i<=style;i++)ring({l*(-.18+.064*i),0,5},Y,Z,r,.22,style==1?RED:IVORY,16);
    for(double side:sides)
        bar({-l*.32,side*r*.73,5+r*.69},{l*.114,side*r*.73,5+r*.69},.23,style==2?AMBER:TEAM);
}
