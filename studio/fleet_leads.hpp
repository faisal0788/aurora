// Named line vehicles. Keep the recognition features on the body, so
// the profile survives a turn of the upper assembly or a team remap.
inline void grizzly(){
    treadDeck(45.,34.,11.8,7,false);
    for(double s:sides){
        double y=13.87*s;
        // Three separate fenders, interrupted by the stowage rack and hinge.
        boxSide({-15.33,y,10.38},10.98,6.51,2.86,HULL,2);
        for(int i=0;i<3;i++){
            V c={-5.78+8.63*i,y,9.71};
            p(c,8.39,6.64,1.39,i==2?PANEL:TEAM,.54,.16);
            slab(c+Y*(s*3.32)-Z*.96,8.26,.54,2.98,i==2?HULL:TEAM);
            slab(c+Y*(s*3.62)-Z*1.93,7.93,.17,.37,LINK);
            for(double k:sides)button(c+X*(k*3.24)+Y*(s*2.58)+Z*.74,.25,.2,STEEL,8);
        }
        V lip={18.6,y,9.};
        box(lip,6.53,6.29,1.16,TEAM,.6,.16,rise(-.33));
        for(double x:{7.,8.74})slab({x,y,10.48},.81,6.47,.095,IVORY);
        line({{12.,y,10.4},{12.,y,11.14},{16.,y,11.14},{16.,y,10.1}},.17,EDGE);
    }
    lampPair({20.11,0,9.67},13.97);
    V u=rise(-.35),n=u.cross(Y);
    box({17.62,0,10.58},8.17,19.52,.61,HULL,1.1,.13,u);
    // Painted wing flash over the break in the glacis.
    V badge=V{17.62,0,10.58}+n*.374+u*.86;
    slab(badge,1.91,1.91,.09,TEAM,(u+Y).unit(),(Y-u).unit());
    slab(badge+n*.078,.97,.97,.1,IVORY,(u+Y).unit(),(Y-u).unit());
    for(double s:sides){
        for(int j=0;j<3;j++){
            V a=badge+Y*(s*1.07)+u*(j*.78-.93);
            V b=badge+Y*(s*(5.38-.63*j))+u*(j*.98-2.14);
            V span=(b-a).unit();
            slab((a+b)*.5,(b-a).len(),.51,.097,TEAM,span,n.cross(span));
        }
        V a={17.62,s*8.63,10.58};
        slab(a+n*.35,7.35,1.42,.12,TEAM,u);
        for(int i=0;i<3;i++)slab(a+n*.41+u*(i*1.23-1.26)-Y*(2.49*s),.57,2.16,.23,HUB,u);
    }
    p({13.52,-3.71,12.08},3.38,5.19,.83,SHADE,.63);
    p({14.2,-3.71,12.5},.81,3.56,.63,WINDOW);
    roll({-20.84,0.,12.61},13.5);
    Joint head(1);
    crown(12.05,9.32);
    // Broad swept cheeks and a continuous cast rim under the silver cap.
    shape({rect({-.54,0,12.93},23.7,19.38,4.4),rect({-.83,0,14.1},26.37,22.4,5.03),
           rect({-1.73,0,17.9},24.91,20.64,4.67),rect({-2.4,0,19.8},19.22,16.53,4.07)},HULL,false,.21);
    p({-1.04,0,14.18},26.63,22.67,.54,SHADE,5.15);
    for(double s:sides){
        V o={-2.46,10.74*s,16.71};
        box(o,14.55,2.05,4.75,TEAM,.93,.21);
        for(int i=0;i<2;i++)slab(o+X*(2.92+i*1.65)+Y*(1.055*s),.84,.12,4.29,IVORY);
        label(o-X*2.44+Y*(s*1.119),X*s,Z,2.68,7);
        line({o+V{-5.8,0,2.3},o+V{-5.8,0,3.16},o+V{-1.,0,3.16},o+V{-1.,0,2.3}},.144,STEEL);
    }
    p({-2.46,0,19.8},18.87,16.41,.53,PANEL,3.98);
    p({-12.48,0,16.57},5.97,13.58,5.34,TEAM,1.18,.23);
    grate({-12.72,0,19.33},4.19,10.3,6);
    for(double s:sides){
        slab({-2.78,s*6.99,20.11},9.74,.16,.12,HUB);
        for(int j=0;j<4;j++)button({-6.73+j*2.93,s*7.56,20.11},.18,.16,STEEL,6);
    }
    grate({3.18,2.99,20.18},4.73,4.38,6);
    cover({-4.14,3.34,20.23},3.26,HULL);
    cover({-5.53,-3.74,20.21},2.36,SHADE);
    p({1.1,-4.41,20.48},3.37,2.23,1.25,HUB);
    slab({2.81,-4.41,20.52},.216,1.82,.77,WINDOW);
    p({10.2,0,16.16},6.27,7.82,5.17,SHADE,1.28,.32);
    spine({11.6,0,16.32},{39.65,0,16.87},1.39,HULL);
    tube({30.,0.,16.69},{32.48,0.,16.74},1.44,TEAM,12);
    aerial({-9.35,-5.62,19.96},9.1);
}

// A pointed lower jaw and paired upswept fins give Yuri a distinct profile.
// The teeth are individual solids, so the gaps also read from the side.
inline void lasher(){
    p({-1.,0.,5.34},39.,19.67,6.34,SHADE,2.76,.55);
    shape({rect({1,0,6.66},43.12,20.73,4.3),rect({-.47,0,9.52},44.5,21.98,5.56),
           rect({-2.,0,11.63},40.24,17.7,5.47)},HULL);
    for(double s:sides){
        double y=11.27*s;
        belts(-.67,42.33,y,6.1,6,3.04);
        V root={-1.,y,7.13};
        shape({rect(root,42.8,6.85,2.92),rect(root+V{-1.,.18*s,1.87},42.16,7.08,2.94),
              rect(root+V{-4.61,.36*s,4.52},32.65,5.48,2.43),
              rect(root+V{-8.2,.64*s,5.37},21.4,3.85,1.51)},HULL,false,.31);
        for(int i=0;i<4;i++){
            double x=-13.83+i*7.98;
            V foot={x,y+s*2.86,6.84};
            shape({rect(foot,7.79,1.86,.57),rect(foot+V{-1.9,0,2.62},7.47,2.01,.79),
                   rect(foot+V{-3.5,-.52*s,4.42},6.68,1.45,.42)},i==2?BRONZE:TEAM);
            slab(foot+Y*(s*.97)+Z*.7-X*.89,4.1,.18,.61,SHADE);
        }
        grate({-14.3,y,12.63},8.3,3.55,7);
        // Sweep the two flanking tips into the narrower jaw.
        V o={15.,s*10.47,9.55};
        box(o,10.9,5.71,3.7,TEAM,2.17,.44,rise(-.33));
        bead({18.67,10.52*s,9.42},{1.97,1.63,1.22},152,12);
        for(double j:sides)bar({12.,y+j*1.87,12.18},{17.6,y+j*1.87,10.36},.24,BRONZE);
    }
    V jaw=rise(-.498),normal=jaw.cross(Y),center={20.3,0,8.7};
    box(center,8.65,18.65,2.72,GRILLE,2.37,.23,jaw);
    box(center-jaw*3.55+normal*1.33,4.22,19.23,.93,TEAM,.82,.14,jaw);
    for(int i=-3;i<=3;i++){
        V root=center-jaw*1.95+Y*(i*2.52)+normal*1.69;
        V tip=root+jaw*(abs(i)==3?10.21:abs(i)==1?8.96:8.18)-normal*.23;
        Ring r={root-Y*1.14,tip-Y*.18,tip+Y*.18,root+Y*1.14};
        shape({r,{r[0]+normal*1.23,r[1]+normal*.32,r[2]+normal*.32,r[3]+normal*1.23}},IVORY);
        slab(root+normal*.74-jaw*.59,1.36,2.44,1.49,BRONZE,jaw);
    }
    Joint head(1);
    crown(11.89,8.05);
    shape({ellipse(-1,0,12.45,20,14),ellipse(-3,0,14.53,25,18.26),
           ellipse(-4.5,0,17.29,22,16),ellipse(-6,0,19.65,15,11)},TEAM,true);
    for(double s:sides){
        V a={-4,s*7.38,13.49};
        shape({rect(a,21.87,3.65,1.37),rect({-7,s*8.67,16.32},21.77,3.95,1.62),
               rect({-12,s*8.83,19.91},12.42,2.74,1.12),rect({-16.28,s*9.35,22.9},5.22,1.88,.8)},SHADE,false,.37);
        box({-11.96,s*8.87,20.67},13.58,1.93,.73,BRONZE,.84,.12,rise(-.46));
        for(int j=0;j<4;j++)slab({-1.13-j*2.14,s*10.55,16.24},1.17,.44,1.61,TEAM);
        bar({-5,s*5.32,18.73},{3,s*3.31,16.79},.43,BRONZE);
    }
    bead({-5,0,19.33},{6.11,4.54,1.18},HUB,20);
    bead({-5.8,0,20.13},{3.42,2.57,1.66},152,18);
    // Inset bronze ribs leave the central jewel readable from above.
    for(double s:sides){
        line({{-12.,s*3.8,18.27},{-8.,s*4.52,19.13},{-3.,s*4.52,19.7},
              {1.,s*3.63,18.91},{5.,s*1.69,17.75}},.34,BRONZE);
        for(int j=0;j<3;j++)bar({-11.+2.19*j,s*3.44,19.61},
                                  {-11.76+2.19*j,s*6.31,17.76},.23,HUB);
    }
    p({8.42,0,15.74},6.2,6.27,4.61,SHADE,1.99,.44);
    spine({9.42,0,15.99},{34.48,0,16.39},1.15,HUB);
    for(int j=0;j<4;j++)tube({13.+j*1.73,0,16.1},{13.71+j*1.73,0,16.1},1.81,BRONZE,12);
}
