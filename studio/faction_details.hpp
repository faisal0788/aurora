// Architectural detailing in local coordinates before the footprint turn.
// All moving ornaments use the render skeleton, leaving placement to the game.
#pragma once

// Five folded points in a cast metal bezel. The face defaults to the +Y gate.
inline void starBadge(V p,double r,V u=X,V v=Z,int trim=Brass){
    V out=v.cross(u);
    pipe(p-out*(r*.29),p,r,IRON,24);
    pipe(p,p+out*(r*.07),r*.93,TEAM,24);
    rim(p+out*(r*.08),r*.94,r*.062,trim,24,u,v);
    auto corner=[&](int i){
        double t=TAU*i/10.;
        return p+out*(r*.101)+(u*sin(t)+v*cos(t))*(r*(i%2?.392:.885));
    };
    for(int i=0;i<10;i++)face(p+out*(r*.34),corner(i),corner(i+1),i%2?trim:int(STRIPE));
    m.finish();
}

inline void forgeGate(V p,double w,double h){
    Part a(Cap);
    for(double s:sides){
        V side=p+X*(w*.451*s);
        shape({rect(side,6.57,6.4,1.),rect(side+Z*(h*.35),6.57,6.4,1.),
               rect(side+Z*h,4.41,4.15,.68)},TEAM);
        strip(side+Z*(h*.29),6.98,6.74,1.01,Brass);
        panel(side+Y*2.37+Z*(h*.81),2.19,.48,h*.173,AMBER);
        beam(side+Z*h,p+Z*(h+4.91),3.97,3.34,TEAM,Y);
        beam(side+Y*1.36+Z*(h-1.44),p+Y*1.36+Z*(h+3.18),1.2,.76,Brass,Y);
    }
    starBadge(p+V{0,3.09,h+1.23},w*.144);
}

inline void orrery(V p,double r,int stone){
    {Part b(Bob,p);oval(p,{r,r,r*1.16},stone,22);}
    Part a(Halo,p);
    for(double k:sides){
        V y=(Y+Z*(k*.63)).unit();
        rim(p,r*(1.6+k*.136),r*.087,Brass,32,X,y);
        oval(p+y*(k*r*(1.6+k*.136)),{1.27,1.27,1.27},Lime);
    }
}
// Large details have to read from above. The appliance on the roof, the
// door profile and the ground plan should each identify the faction.
inline void gildedCupola(V p,double r,double h){
    column(p-Z*2,r*.86,2.6,IRON,r);
    column(p,r,1.48,Brass,r*.98);
    vector<Ring> skin;
    for(auto a:vector<V>{{0,.74,0},{.21,1.,0},{.47,.89,0},{.72,.45,0},{1.,.086,0}}){
        Ring layer;
        for(int j=0;j<24;j++)layer.push_back(p+Z*(1.41+h*a.x)+radial(TAU*j/24.)*(r*a.y*(j%2?.88:1.)));
        skin.push_back(layer);
    }
    shape(skin,Brass);
    for(int j=0;j<12;j++)for(int i=0;i<4;i++)
        pipe(skin[i][j*2],skin[i+1][j*2],.205,STRIPE,6);
    spire(p+Z*(h+1.),9.81,Brass);
}
inline void dial(V p,double r,int metal,int lamp){
    pipe(p,p+Y*1.33,r,metal,16);
    pipe(p+Y*1.29,p+Y*1.83,r*.68,lamp,16);
    pipe(p+Y*1.79,p+Y*2.14,r*.34,IRON,14);
}
inline void sovietYard(){
    foundation(true);
    V door={-4,2.9,3};
    apron(door+Y*1.3,24.,24.);
    workshop({-4,-13,3},34.,31.,19.2,1,false,false);
    shutter(door,21.,18.4,1);
    for(double k:sides){
        V side=door+X*(k*14.27);
        shape({rect(side,6.2,14.,.78),rect(side+Z*9.,6.19,10.1,.78),
               rect(side+Z*25.9,5.8,5.82,.46)},Brick);
        strip(side+Z*26.,6.44,6.28,1.06,Nickel);
        for(int i=0;i<3;i++){
            V q={-4.+k*17.3,-17.+i*5.27,3};
            rail({q+X*(4.*k),q+V{4.*k,0,15.},q+V{2.1*k,0,18.},q+Z*18.},1.25,PIPE);
            column(q+V{4.*k,0,5.},1.54,1.34,IRON);
        }
        V vent={-4.+k*12.,-19.,23.};
        V end=vent+V{0,4.8,8.9};
        beam(vent-Z*2,end,9.4,6.72,Slate);
        V axis=(end-vent).unit(),front=V{0,axis.z,-axis.y};
        beam(vent+front*3.4,end+front*3.4,9.56,1.61,TEAM);
        for(int j=1;j<6;j++)beam(vent+axis*(j*1.7)+front*4.26-X*3.71,vent+axis*(j*1.7)+front*4.26+X*3.71,1.,.78,SEAL,front);
    }
    strip(door+Z*23.8,34.1,6.2,5.,Brick);
    windowBand(door+Z*23.9+Y*3.21,30.,3.4,9);
    strip(door+Z*20.5+Y*1.5,25.,7.,1.33,Slate);
    for(int j=-1;j<=1;j++)panel({-4.+j*3.8,-14.,23.7},3.,16.,1.9,TEAM);
    starBadge(door+V{0,2.53,10.},7.54);
    V turret={22.,-19.,3.};
    column(turret,10.3,5.,IRON,9.1,12);
    column(turret+Z*4.8,8.,20.,Brick,6.92,12);
    for(int j=0;j<10;j++){
        V u=radial(j*TAU/10.);
        panel(turret+u*7.4+Z*19.,1.83,1.07,7.22,Slate,Z.cross(u),u);
    }
    gildedCupola(turret+Z*24.8,8.77,13.3);
    V p={22.,11.,3.};
    strip(p+Z*2.,19.,17.7,4.1,Slate,1.92);
    strip(p+Z*10,14.,13.,14.,IRON,1.9);
    for(int j=-1;j<=1;j++)beam(p+V{j*4.-1.7,6.63,5.},p+V{j*4.+1.7,6.63,10.9},1.3,1.2,STRIPE,Y);
    column(p+Z*16.,8.74,2.5,STEEL,8.12);
    V hinge=p+Z*18.;
    Part arm(Boom,hinge);
    V pivot=hinge+Z*6.,elbow=pivot+V{-10.,4.6,11.},tip=pivot+V{-24.32,10.7,-4.56};
    strip(pivot,10.84,11.31,11.9,Slate,1.);
    for(double k:sides){
        V offset=Y*(k*2.76);
        beam(pivot+offset,elbow+offset,3.64,5.31,TEAM);
        beam(elbow+offset,tip+offset,2.84,4.07,TEAM);
        pipe(elbow+offset-Z*1.28,tip+offset-Z*4.12,.55,Nickel);
    }
    for(V q:{pivot,elbow,tip}){
        double r=q.z==tip.z?2.45:3.52;
        pipe(q-Y*5.,q+Y*5.,r,IRON,12);
        dial(q+Y*5.,r*.76,Brass,Nickel);
    }
    V claw=tip-Z*4.;
    column(claw,2.43,4.,IRON);
    for(double k:sides){
        V mid=claw+V{3.91*k,0,-4.11};
        beam(claw,mid,3.66,2.8,TEAM,Y);
        beam(mid,claw+V{k*1.33,0,-9.33},3.35,1.86,TEAM,Y);
    }
}
inline void sovietPower(){
    foundation();
    V bulb={0.,0.,31.};
    column({0.,0.,3.},16.,4.,Slate,15.);
    column({0.,0.,7.},14.2,3.,Brass,12.);
    for(int i=0;i<3;i++)rim({0.,0.,11.+i*3.3},10.+i,.87,ArcGlass,24);
    {Part a(Bob,bulb);oval(bulb,{13.7,13.7,13.7},ArcGlass,28);}
    for(double k:sides){
        V p={k*21.3,-1.,3.};
        strip(p+Z*2.1,16.42,44.,4.16,Slate,2.13);
        shape({rect(p+Z*3.,16.,38.,1.),rect(p+V{0.,-4.,19.},14.,23.,1.),
               rect(p+V{0.,-5.,38.},13.,19.,1.)},Brick);
        strip(p+V{0.,-5.,38.},14.56,20.,2.74,IRON);
        grate(p+V{0.,-5.,39.4},10.2,14.,7);
        for(int i=0;i<3;i++){
            double z=12.8+i*10.;
            pipe(p+Z*z,p-X*(k*9.8)+Z*z,1.26,Nickel,10);
            rail({p+Z*z,p+V{k*8.91,0,z},p+V{k*10.,2.,z-2.},p+V{k*10.,8.,z-2.}},1.57,PIPE);
        }
        V low=p+Y*24.+Z*4.,high=p+Y*5.+Z*23.;
        beam(low,high,14.,3.42,IRON);
        beam(low+Z*2.41,high+Z*2.41,12.2,2.09,TEAM);
        for(double j:sides){
            V shift=X*(j*4.26);
            beam(low+shift+Z*4.,high+shift+Z*4.,.9,.69,Nickel);
            pipe(high+shift,high+shift+Z*13.9,1.45,Nickel);
        }
        for(int j=0;j<3;j++)strip(p+V{0.,-11.+j*6.,40.1},11.4,4.32,1.7,TEAM);
    }
}
inline void sovietFactory(){
    foundation();apron({1,15,3},29.,17.,true);
    foundry({1.,-4.,3.},41.,36.,19.1,true);
    for(double k:sides){
        V p={k*24.,-16.,3.};
        stackTower(p,6.36,42.+4.*k,1);
        for(int i=0;i<3;i++){
            V a={k*24.,-3.+i*6.7,3.};
            column(a,4.61,15.7,IRON,4.27,12);
            column(a+Z*3,4.86,9.2,Copper,-1,12);
            pipe(a+Z*16.,a+Z*21.-X*(k*6.),1.5,PIPE);
        }
        V post={k*20.,17.,3.};
        shape({rect(post,10.,17.,1.2),rect(post+Z*16.,9.,11.,1.),
               rect(post+Z*30.,7.11,9.28,.62)},Brick);
        strip(post+Z*30.,8.7,11.4,1.91,Slate);
        for(int i=0;i<3;i++)panel(post+V{0,5.59,19.+i*2.84},5.78,1.2,1.39,AMBER);
        beam(post+Z*30.,V{0,17,36},5.72,3.11,TEAM,Y);
        for(int i=-1;i<2;i++)beam(post+V{i*2.53-1.,8.61,1.},post+V{i*2.53+1.,7.77,6.91},1.39,1.13,STRIPE,Y);
    }
    strip({0,17,27.},39.,8.2,7.4,IRON,1.);
    windowBand({0,21.16,27.},34.8,4.51,12);
    starBadge({0.,22.4,30.42},8.01);
    flag({-16.,-6.,27.},17.,13.,true);
}
// Ribbed copper casings flare out at ground level and curl inward at the top.
inline void fin(V p,double side,double h,double w,int mat=Plum){
    vector<Ring> shell;
    vector<V> edge;
    for(auto b:vector<V>{{.0,1.8,1.6},{.18,.69,1.09},{.55,.0,.86},{.85,.02,.7},{1.,-.47,.48}}){
        V q=p+V{side*b.y*w,0.,b.x*h};
        shell.push_back(rect(q,w*b.z,1.32*w,.46));
        edge.push_back(q+Y*(w*.661));
    }
    shape(shell,mat);
    for(double k:sides){
        vector<V> path;
        for(int i=0;i<5;i++)path.push_back(edge[i]+X*(k*w*(.78-i*.142)));
        rail(path,.43,Brass);
    }
    for(int j=0;j<3;j++){
        V q=edge[1]+(edge[2]-edge[1])*(.27+.22*j);
        panel(q,w*.86,.83,.86,mat==Plum?int(TEAM):int(Jade));
    }
    strip(edge.back()-Y*(w*.66),w*.68,w*1.41,1.37,Brass);
}
inline void eye(V p,double r){
    oval(p,{r,1.89,r*.61},Plum,20);
    for(double k:sides){
        auto at=[&](int j){double x=(j-7)/7.;return p+V{r*x,1.56,r*.58*k*(1-x*x)};};
        for(int j=0;j<14;j++)pipe(at(j),at(j+1),r*.089,Brass,8);
    }
    oval(p+Y*1.72,{r*.4,1.92,r*.42},Lime,16);
    oval(p+Y*3.37,{r*.126,.96,r*.38},Carbon,10);
    pipe(p+V{-.77,3.91,1.11},p+V{-.77,4.3,1.11},.51,IVORY,9);
}
inline void yuriYard(){
    foundation(true,2);
    V bay={9.,-7.,3.};
    apron({9,8,3.},22.,21.);
    workshop(bay,25.,27.,12.,2,false);
    shutter({9.,7.52,3.},18.86,12.51,2);
    {Part roof(Cap);
        for(int i=0;i<16;i++){
            auto at=[&](double j){return bay+V{12.44*cos(TAU*j/32),0.,11.4+7.2*sin(TAU*j/32)};};
            beam(at(i),at(i+1.),28.4,1.21,Nickel);
            for(int k=-2;k<=2;k++){
                V off=Y*(k*7.1)+Z*.68;
                beam(at(i)+off,at(i+1.)+off,k==2?2.18:1.,1.41,k==2?int(Brass):int(Plum));
            }
        }
        eye({9.,8.13,18.11},6.4);
        for(double k:sides){
            fin({9.+k*12.,6.,3.},k,21.,4.1);
            fin({9.+k*13.,-18.,3.},k,31.,4.21);
            for(int i=0;i<4;i++){
                V q={9.+k*12.,-12.+i*3.94,3.};
                rail({q+X*(k*4.78)+Z*1.,q+X*(k*1.7)+Z*4.2,q+Z*10.8},1.08,TEAM);
            }
        }
        column({9.,21.,4.28},7.96,.46,Brass);
        column({9.,21.,4.71},7.19,.28,TEAM);
        for(double k:sides)beam({9.,17.,5.1},{9.+k*4.,24.,5.1},1.13,.41,IVORY);
    }
    // Asymmetric control bank and a slender twin-rail hoist.
    for(int i=0;i<3;i++){
        V p={-23.+i*11.,-21.,3.};
        double h=22.+i*5.;
        strip(p+Z*(h*.5),9.62,10.4,h,Plum,2.2);
        panel(p+Y*5.31+Z*(h*.52),6.71,.46,h*.74,TEAM);
        strip(p+Z*h,10.08,11.27,1.62,Brass);
        column(p+Z*(h+.6),4.35,2.78,IRON,4.01,12);
        column(p+Z*(h+3.36),3.84,.46,Jade);
        for(double k:sides)spire(p+X*(3.9*k)+Z*h,7.83+i*1.97);
    }
    V p={-18.,5.,3.};
    column(p,9.71,4.,IRON,8.81);
    column(p+Z*3.98,8.63,14.,Plum,5.8);
    for(int i=0;i<9;i++){
        V u=radial(TAU*i/9.);
        pipe(p+u*8.5+Z*4.,p+u*5.76+Z*18.,.67,Brass);
    }
    V hub=p+Z*18.;
    Part arm(Boom,hub);
    dome(hub,7.38,5.92,Brass,STRIPE,false);
    V tip=hub+V{9.,18.,6.};
    for(double k:sides){
        V a=X*(k*2.53);
        beam(hub+a+Z*3.1,tip+a,2.11,2.49,Brass);
        beam(hub+a+Z*4.5,tip+a+Z*1.28,.77,.76,TEAM);
        pipe(tip+a,tip+a-Z*9.41,.63,Nickel);
    }
    pipe(tip-X*4.,tip+X*4.,2.1,Plum,12);
    column(tip-Z*11.,3.81,2.42,Brass,3.31);
    oval(tip-Z*12.,{2.5,2.5,2.3},Jade,14);
}
inline void yuriFactory(){
    foundation(false,2);
    apron({0,11,3},29.,20.,true);
    V core={0.,-7.,3.};
    {Part wall(Wall);
        column(core,24.8,5.34,Slate,23.1,16);
        column(core+Z*5.,23.,12.,Plum,21.6,16);
        column(core+Z*16.9,22.4,2.72,Brass,21.7,16);
        for(int j=0;j<16;j++){
            V u=radial((j+.5)*TAU/16.);
            panel(core+u*22.35+Z*11.4,6.38,.96,8.53,TEAM,Z.cross(u),u);
        }
        workshop({0.,9.,3.},33.,17.,16.,2,false,false);
        shutter({0.,18.3,3.},26.8,16.54,2,true);
    }
    Part cap(Cap);
    dome(core+Z*19.6,20.86,12.,Mosaic,Brass,false);
    for(double k:sides){
        fin({k*17.36,16.25,3.},k,29.7,5.28);
        V a={k*23.,-11.,3.};
        column(a,7.86,5.,Brass,6.86);
        column(a+Z*5.,6.68,29.,Plum,5.86,12);
        for(int j=0;j<5;j++)column(a+Z*(12.+j*4.47),7.36-j*.26,1.38,j%2?int(TEAM):int(Brass));
        dome(a+Z*34,5.92,7.52,Jade);
        for(int j=0;j<3;j++){
            V t={k*(23.41-j*1.37),3.+j*3.96,3.};
            rail({t,t+Z*9.,t-X*(k*1.68)+Z*13.,t-X*(k*8.)+Z*16.},1.47,Brass);
        }
        beam({k*17.,16.,29.},{0.,14.5,24.},3.,3.6,Brass,Y);
    }
    eye({0.,18.,23.86},9.87);
    orrery({0.,-8.,42.},8.12,Prism);
}
inline void yuriBarracks(){
    foundation(false,2);
    V p={0.,-7.,3.};
    column(p,23.,4.76,IRON,22.,12);
    column(p+Z*4.5,22.6,13.,Plum,19.52,12);
    column(p+Z*17.,20.11,2.46,Brass,18.86,12);
    Part roof(Cap);
    dome(p+Z*19.4,18.3,16.95,Mosaic,Brass,false);
    for(double k:sides){
        fin({k*19.,-11.,3.},k,43.,5.6);
        fin({k*16.,10.,3.},k,28.,5.3);
        V a={k*10.7,17.,3.};
        column(a,4.3,19.8,Plum,3.1,12);
        dome(a+Z*19.8,3.27,5.68,Jade,Brass,false);
    }
    for(int j=0;j<7;j++)strip({0,29.-j*2.56,3.48+j*.76},22.4-j*.34,3.,1.04,j%2?int(Tarnish):int(Brass));
    shutter({0.,15.,7.91},16.62,14.34,2);
    for(double k:sides)beam({k*11.,16.,20.},{0.,14.,29.},3.08,2.64,Brass,Y);
    eye({0.,14.5,26.},8.75);
    spire({0.,-7.,38.},12.);
}
inline void bioPlant(){
    foundation(false,2);
    V p={0,0,3.};
    column(p,26.5,5.,Plum,24.,18);
    column(p+Z*4.82,23.,2.2,Brass);
    column(p+Z*6.,8.04,27.,Plum,6.14,14);
    for(int j=0;j<4;j++){
        double angle=TAU*j/4+.19;
        V u=radial(angle),a=p+u*17.;
        column(a,10.55,8.66,IRON,9.71);
        column(a+Z*8.6,9.87,3.61,Brass,9.21);
        column(a+Z*12.,8.98,14.56,Serum,8.93);
        Part cap(Cap);
        dome(a+Z*26.4,8.99,6.85,Serum,Nickel,false);
        for(int k=0;k<4;k++){
            V b=a+radial(k*TAU/4+angle+.785)*8.93;
            pipe(b+Z*11.,b+Z*26.81,.42,Brass);
        }
        column(a+Z*32.61,4.16,3.01,Brass,3.12);
        rail({a+Z*35.,a+Z*40.,p+u*10.+Z*44.,p+Z*44.},1.73,PIPE);
        column(a+Z*36.,2.44,1.75,TEAM);
        panel(a+u*10.01+Z*6.,5.61,.61,3.52,TEAM,Z.cross(u),u);
    }
    Part roof(Cap);
    column(p+Z*30.,6.38,19.,Brass,5.62);
    for(int j=0;j<4;j++)column(p+Z*(37.+3.*j),6.93-j*.15,2.01,TEAM);
    dome(p+Z*49.,5.83,5.44,Lime,Brass,false);
}
inline void yuriRefinery(){
    foundation(false,2);apron({-4.,12.,3.},22.,19.,true);
    V p={-5,-4,3.};
    column(p,19.,13.61,Plum,17.6,12);
    dome(p+Z*13.4,17.7,9.91,Jade,Brass,false);
    shutter({-5.,14.,3.},17.4,12.,2,true);
    for(double k:sides){
        fin({-5.+k*11.,11.,3.},k,23.,4.);
        V q={-24.,k*13.-8.,3.};
        column(q,5.8,25.,Plum,4.36,12);
        for(int i=0;i<4;i++)column(q+Z*(6.7+i*4.97),5.86,1.38,i%2?int(TEAM):int(Brass));
        dome(q+Z*25.,4.71,7.,Lime,Brass,false);
    }
    bin({19.,-15.,3.},2,true);
    column({19,12,3},10.,10.,IRON,8.4);
    orrery({19.,12.,21.},5.87,Lime);
}
inline void wingMark(V center,double r){
    for(double k:sides){
        for(int i=0;i<3;i++){
            V a=center+V{k*r*.19,0.,r*(.03-i*.112)};
            V b=center+V{k*r*(.97-.14*i),0.,r*(.48-.208*i)};
            beam(a,b,r*.112,r*.113,IVORY,Y);
        }
    }
    panel(center,r*.42,1.17,r*.42,TEAM,(X+Z).unit(),Y);
    panel(center+Y*.7,r*.245,.7,r*.245,STRIPE,(X+Z).unit(),Y);
}
inline void factionDetails(int slot){
    Part roof(Cap);
    switch(slot){
    case 300:{
        // Ribbed hangar and a triangular, enamelled badge above the door.
        V p={10.,12.3,27.11};
        for(double k:sides){
            beam(p+X*(k*9.)+Z*4.13,p-Z*4.16,1.3,1.31,Nickel,Y);
            V foot={10.+k*16.86,4.82,3.};
            shape({rect(foot,5.2,8.3,.87),rect(foot+Z*11.4,4.7,5.9,.67),
                   rect(foot-X*(k*1.72)+Z*19.,3.5,4.9,.4)},Slate);
            for(int i=0;i<3;i++)panel(foot+V{0.,3.3,10.+i*1.41},3.83,.86,.65,IVORY);
        }
        beam(p-X*9.6+Z*4.,p+X*9.6+Z*4.,1.4,1.2,Nickel,Y);
        face(p+X*9.+Z*4.,p-X*9.+Z*4.,p-Z*4.,Slate);m.finish();
        wingMark(p+V{0.,.91,1.04},5.41);
        // Recessed coolers below the windows and separate curved covers.
        for(int j=0;j<4;j++){
            V root={27.58,-20.+j*5.72,3.};
            shape({rect(root,6.2,5.24,.72),rect(root+Z*6.85,6.17,5.24,.71),
                   rect(root+V{-.84,0.,8.2},4.49,5.14,.68)},Nickel);
            panel(root+V{3.11,0.,4.18},.27,3.83,4.81,Slate);
            for(int k=0;k<4;k++)panel(root+V{3.32,0.,2.71+k*.96},.42,3.71,.39,PIPE);
            panel(root+V{3.24,0.,1.39},.38,3.9,.48,TEAM);
            panel(root+V{-.71,0.,8.34},3.84,4.72,.32,Slate);
        }
        for(int k=0;k<3;k++){
            V light={23.97,11.8,18.46-k*1.21};
            strip(light,1.29,.59,1.19,SEAL);
            pipe(light,light+Y*.46,.35,k==0?int(AMBER):int(PIPE),8);
        }
        break;
    }
    case 301:{
        // Twin swept shoulders give the factory a lower, wider profile.
        for(double k:sides){
            V p={1.+k*19.6,-6.,3.};
            shape({rect(p,13.5,32.,2.41),rect(p+Z*9.,13.,32.,2.16),
                   rect(p+V{-3.8*k,1.,21.},12.,30.,2.),
                   rect(p+V{-7.9*k,-3.,26.},10.7,22.,1.81)},Nickel);
            for(int i=0;i<5;i++){
                V a=p+V{k*6.4,-12.+i*4.78,8.};
                beam(a,a+V{-4.31*k,0,13.},2.43,2.11,TEAM);
            }
            V lip=p+V{k*5.11,5.3,4.4};
            windowBand(lip,9.,3.81,4,Y,X*k);
        }
        break;
    }
    case 302:
        for(double k:sides){
            V p={-6.+k*11.,12.6,3.};
            shape({rect(p,5.3,8.2,.91),rect(p+Z*13.,4.49,5.,.68)},TEAM);
            for(int j=0;j<3;j++)panel(p+V{0.,3.72,2.8+j*1.51},4.76,.89,.75,STRIPE);
            beam(p+Z*12.61,V{-6.,13.,18.},2.62,2.78,Nickel,Y);
        }
        wingMark({-6,14.9,16.8},6.3);
        break;
    case 303:{
        V tower={0.,3.,3.};
        strip(tower+Z*9.,7.23,18.,18.96,Slate,1.2);
        strip(tower+Z*18.,8.89,18.64,2.2,TEAM);
        windowBand(tower+V{0,8.45,21.},7.9,5.51,3);
        strip(tower+Z*21.,7.93,16.71,5.18,Nickel,.81);
        strip(tower+Z*24.3,10.,19.1,1.43,Nickel);
        for(double k:sides){
            V q={k*14.67,19.,20.33};
            panel(q,13.17,1.63,4.69,Slate);
            wingMark(q+Y*.92,6.64);
            for(int i=-1;i<=1;i++)panel({k*14.67,-4.+i*9.,24.51},5.94,6.91,.92,Glaze);
        }
        break;
    }
    case 304:
        for(int j=0;j<3;j++){
            V u=radial(TAU*j/3.-.37),p=u*19.7;
            for(double k:sides){
                V q=p+Z*29.+Z.cross(u)*(k*4.62);
                column(q,2.34,13.7,Nickel,1.92,10);
                column(q+Z*13.55,2.21,1.3,STRIPE);
            }
            for(int i=0;i<4;i++)beam(p+Z*(16.+i*3.),V{0,0,16.+i*3.},1.47,1.26,Brass);
        }
        break;
    case 306:
        strip({0,-10,60},20.44,23.76,2.27,TEAM,2.4);
        for(double k:sides){
            V q={k*11.,-10.,41.};
            beam(q-X*(k*2.),q+V{k*5.,0.,14.},5.77,3.31,Nickel);
            pipe(q+X*(k*5.)+Z*13.,q+X*(k*5.)+Z*25.,.62,Nickel);
            oval(q+X*(k*5.)+Z*25.,{1.,1.,1.51},LIGHT);
        }
        wingMark({0.,1.31,49.},8.33);
        break;
    case 325:
        for(double k:sides){
            V q={-6.+k*9.,-12.,22.};
            beam(q-Y*4.,q+Y*3.+Z*7.,7.,3.31,TEAM);
            for(int i=0;i<3;i++)panel(q+V{0.,-5.4+i*1.63,1.17+i*1.65},6.1,1.27,1.13,IRON);
        }
        forgeGate({-6.,12.01,3.},22.,14.2);
        for(int i=0;i<3;i++){
            V p={17.,7.+i*5.,12.94};
            pipe(p-X*7.81,p+X*7.81,2.38,TEAM,14);
            for(double k:sides)pipe(p+X*(k*5.1),p+X*(k*6.27),2.62,Brass,14);
        }
        break;
    case 326:
        forgeGate({0.,18.,3.},43.,21.3);
        for(double k:sides){
            strip({k*16.,-6.,28.},6.33,23.,5.3,Slate);
            for(int j=0;j<3;j++)panel({k*16.,-13.+j*6.,31.4},5.81,4.57,2.32,TEAM);
        }
        column({-.64,-5.,31.},12.51,5.51,TEAM,12.,12);
        column({-.64,-5.,36.41},12.28,1.46,Brass,-1,12);
        for(double k:sides)panel({k*23.44,-4.,20.88},1.27,40.,5.94,TEAM);
        break;
    case 329:
        column({0,-8,38},15.57,3.33,TEAM,15.);
        rim({0,-8,41.3},14.38,.85,Brass,24);
        gildedCupola({0.,-8.,47.},8.04,9.32);
        starBadge({0.,8.11,35.},6.17);
        break;
    case 333:
        for(double k:sides)beam({-7.+k*12.,-11.,20.},{-7.+k*3.,-11.,39.},2.45,2.42,TEAM);
        strip({-6.,-4.,18.07},35.36,38.99,3.33,TEAM);
        starBadge({-6.,16.47,14.41},6.6);
        for(double k:sides)column({19.,7.+k*7.2,14.2},6.14,2.36,TEAM);
        break;
    case 347:
        for(double k:sides)fin({k*19.,-13.,22.},k,35.,4.69);
        for(double k:sides){
            rim({21.*k,12.,23.92},9.01,1.29,Brass);
            spire({21.*k,12.,31.},15.76);
        }
        rim({0,-8,40.5},15.83,1.41,TEAM,24);
        orrery({0.,-8.,59.},5.36,Prism);
        break;
    case 350:
        for(double k:sides)fin({k*18.,0.,3.},k,48.,6.23);
        for(int i=0;i<8;i++){
            V u=radial(TAU*i/8),p=u*22.1+Z*6.6;
            pipe(p,p-u*4.+Z*21.,2.19,Brass,8,1.46);
            oval(p-u*4.+Z*21.,{1.91,1.91,3.03},Lime);
        }
        break;
    }
}
