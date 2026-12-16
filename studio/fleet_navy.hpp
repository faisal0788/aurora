// Waterline silhouettes. Stations widen at the bilge and taper towards the
// bow. The thin dark boot stripe stays visible along the lower contour.
inline Ring sheer(double l,double w,double z,double dx=0){
    return {{dx-l*.49,-w*.288,z},{dx-l*.39,-w*.449,z},{dx-l*.22,-w*.5,z},{dx+l*.14,-w*.5,z},
            {dx+l*.32,-w*.398,z},{dx+l*.434,-w*.212,z},{dx+l*.5,0,z+.19},{dx+l*.434,w*.212,z},
            {dx+l*.32,w*.398,z},{dx+l*.14,w*.5,z},{dx-l*.22,w*.5,z},{dx-l*.39,w*.449,z},{dx-l*.49,w*.288,z}};
}
inline void hull(double l,double w,double h){
    shape({sheer(l*.9,w*.78,-2.29,-.82),sheer(l*.941,w*.91,1.1,-.54)},LINK);
    shape({sheer(l*.941,w*.91,1.07,-.54),sheer(l*.956,w*.93,1.89,-.29)},HUB);
    shape({sheer(l*.955,w*.93,1.88,-.29),sheer(l,w,h-.49),sheer(l,w,h)},HULL,false,.42);
    shape({sheer(l*.987,w*.975,h+.04),sheer(l*.984,w*.962,h+.31)},DECK);
    for(double s:sides){
        V a={-l*.224,s*(w*.5-.62),h+.39};
        brace(a,l*.35,1.21,STEEL);
        for(int j=0;j<9;j++) {
            double x=l*(-.2+.038*j);
            tube({x,s*(w*.5-.64),h-1.68},{x,s*(w*.5+.11),h-1.68},.32,GRILLE,8);
        }
        line({{l*.17,s*w*.465,h+1.39},{l*.31,s*w*.372,h+1.58},{l*.43,s*w*.19,h+1.69},{l*.49,0,h+1.92}},.119,STEEL);
        for(double t:{.32,.41})bar({l*t,s*w*(t>.4?.24:.36),h+.23},{l*t,s*w*(t>.4?.24:.36),h+1.65},.105,STEEL);
        for(double x:{-.31,.18}) {
            V o={x*l,s*(w*.36),h+.51};
            p(o,3.7,1.66,.51,HUB);
            for(double u:sides)button(o+X*u+Z*.55,.47,.82,STEEL,10);
        }
        p({0,s*(w*.5-.12),h-1.11},l*.14,.64,1.49,TEAM);
    }
    grate({l*.33,0,h+.48},6.67,w*.36,7);
    button({l*.419,0,h+.78},1.34,.8,STEEL);
}
inline void helm(V o,double l,double w,double h,int paint=HULL){
    p(o+Z*(.28*h),l,w*.87,.57*h,paint,.74,.29);
    shield(o+Z*(.61*h),l+1.17,w+.38,1.37,TEAM,1.14);
    shape({rect(o+Z*(.61*h),l-.11,w-1,1.12),rect(o+V{.32,0,h-.64},l+.84,w+.31,1.28)},WINDOW);
    p(o+Z*h,l+1.88,w+1.15,1.24,PANEL,1.26,.27);
    for(double s:sides) {
        for(int j=-2;j<=2;j++){
            V a=o+V{j*(l-.9)/5,s*(w*.5-.34),h*.63};
            bar(a,a+V{.24,s*.54,h*.35},.137,HUB);
        }
        for(int j=-1;j<=1;j++){
            V a=o+V{s*l*.5,j*w*.26,h*.61};
            bar(a,a+V{.51*s+.32,0,h*.34},.147,HUB);
        }
        p(o+Y*(s*w*.49)+Z*(h*.31),3.51,.54,h*.41,HUB);
        slab(o+Y*(s*(w*.5+.22))+Z*(h*.39),2.03,.23,1.24,WINDOW);
        button(o+Y*(s*w*.38)+Z*(h+.97),.47,.86,s>0?RED:SIGNAL,8);
    }
}
inline void funnel(V o,double r,double h,int shade=TEAM){
    tube(o,o+Z*h,r,HUB,14,r*.81);
    tube(o+Z*(h*.56),o+Z*(h*.81),r*.92,shade,14,r*.89);
    tube(o+Z*(h*.84),o+Z*(h+.13),r*.89,STEEL,14);
    tube(o+Z*(h+.1),o+Z*(h+.24),r*.74,GRILLE,16);
}
inline void mast(V a,double h,double width,bool sweep){
    tube(a,a+Z*h,.71,LINK,12,.23);
    for(double s:sides)bar(a+Y*(s*1.69),a+Z*(h*.66),.23,HUB);
    for(double j:{.38,.57})slab(a+Z*(h*j),1.12,width*(1-j),.41,STEEL);
    line({a+X*4,a+Z*(h*.91),a-X*4},.066,HUB);
    if(sweep){
        Joint scan(25,a+Z*(h*.76));
        V o=a+Z*(h*.76);
        p(o,1.01,width,2.51,HUB);
        for(double s:sides)grate(o+X*(s*.57),width-.11,2.32,9,Y*s,Z);
    } else {
        bead(a+Z*(h*.8),{2.09,2.09,2.24},IVORY,16);
    }
    button(a+Z*(h+.14),.39,.52,RED,9);
}
inline void launch(V p0,double side){
    bead(p0,{5.16,1.73,1.57},IVORY);
    slab(p0+Z*.98,7.71,2.44,1.27,AMBER);
    for(double s:sides)line({p0+V{s*3.21,-1.72*side,-1.2},p0+V{s*3.21,-1.72*side,2.16},p0+V{s*3.21,.72*side,1.24}},.17,HUB);
}
inline void bridgeBoat(int style){
    bool aegis=style==0,patrol=style==1,scorpion=style==2;
    double l=patrol?73:scorpion?64:aegis?96:89,w=patrol?17:scorpion?21:aegis?23:22,h=patrol?5.74:scorpion?6.1:7.22;
    hull(l,w,h);
    if(patrol){
        for(double s:sides){
            brace({-7.62,s*5.73,h+10.15},13.66,1.42,IVORY);
            line({{10,s*7.44,h+.31},{10,s*7.44,h+2.43},{24.31,s*5.74,h+2.43},{24.31,s*5.74,h+.31}},.21,STEEL);
            ring({3.,s*6.32,h+3.01},X,Z,1.45,.38,AMBER,12);
        }
        grate({-25.,0,h+2.55},6.67,7.6,5);
        aerial({2.67,-3.5,h+10.13},6.67);
        helm({-1,0,h},17,12,9.61,IVORY);
        mast({-3,0,h+10.21},10.24,10.12,true);
        cover({16,0,h+.38},2.11,IVORY);
        for(double s:sides){
            launch({-16,s*3.72,h+2.1},s);
            p({2,s*(w*.5-.21),h-2.17},8.47,.84,3.45,RED);
        }
        p({-25,0,h+1.21},8,10.63,2.41,IVORY);
        return;
    }
    if(scorpion){
        shield({-3,0,h+2.93},29.3,17.3,5.92,HUB,2.63);
        helm({-7,0,h+5.42},10.91,11.91,6.41);
        mast({-9,0,h+12.42},8.74,8.71,true);
        for(double s:sides){
            funnel({-16.8,s*4.4,h},2.66,9.71);
            shield({13,s*4.46,h+3.41},12.1,7.31,6.41,TEAM,1.81);
            for(double t:sides)tube({14,s*4.46+t*1.24,h+4.61},{22,s*4.46+t*1.24,h+10.29},.69,HUB,10);
            tube({-25,s*8.31,3.2},{12,s*8.31,3.2},2.41,HUB,14);
        }
        return;
    }
    shield({-5,0,h+3.73},40.6,17.08,7,HULL,2.66);
    helm({4,0,h+6.86},11.93,15.04,7.34);
    mast({3,0,h+14.68},11.4,10.54,true);
    for(double s:sides) {
        launch({-8.65,s*8.13,h+4.6},s);
        brace({-14.27,s*6.17,h+7.22},11.51,1.49);
        funnel({-14.25,s*4.29,h+7.29},2.34,7.72);
    }
    if(aegis){
        for(double x:{-29.,21.}){
            button({x,0,h+1.06},6.98,1.83,LINK,20);
            p({x,0,h+3.27},8.1,6.34,4.41,HUB,.98);
            for(double s:sides){
                V dir=rise(.6);
                V a={x,s*4.13,h+6.84};
                box(a,12.2,5.77,6.27,TEAM,.68,.2,dir,Y);
                for(double t:sides)for(double u:sides) {
                    V c=a+Y*(t*1.33)+dir.cross(Y)*(u*1.4)+dir*6.21;
                    tube(c-dir*.77,c+dir*.33,.94,STEEL,12);
                    tube(c+dir*.23,c+dir*.39,.77,LINK,10);
                }
            }
        }
        bead({-5.82,0,h+14.28},{3.1,3.1,3.66},IVORY,16);
    } else {
        disk(22,0,h+2.34,5.31,4.48,LINK);
        shield({22,0,h+5.54},11.71,10.91,5.31,PANEL,2.14);
        spine({25,0,h+5.38},{38,0,h+7.79},.61,HUB);
        p({-28,0,h+1.63},23,17.16,2.29,PANEL,2.26);
        ring({-28,0,h+2.91},X,Y,6.53,.24,IVORY,24);
        for(double s:sides)slab({-28,s*1.74,h+2.98},6.91,.86,.21,IVORY);
        slab({-28,0,h+2.98},.92,4,.21,IVORY);
    }
}
inline void dread(bool hero){
    double l=hero?114:103,w=hero?31:29,h=8.16;
    hull(l,w,h);
    shield({-17,0,h+3.48},32,21,6.91,HUB,2.37);
    helm({-12,0,h+6.92},15.38,17,10.73,hero?IVORY:HULL);
    mast({-13,0,h+18.23},15,13.6,hero);
    if(hero){
        for(double side:sides){
            brace({-19.,8.46*side,h+18.36},13.99,1.67,BRONZE);
            p({-8.,9.37*side,h+11.67},7.94,2.91,3.32,IVORY);
            ring({-9.32,10.81*side,h+11.92},X,Z,1.23,.32,RED,14);
            aerial({-17.,6.9*side,h+17.79},8.81);
            grate({-38.5,side*5.29,h+.49},7.9,5.79,6);
        }
    }
    for(double s:sides){
        funnel({-26,5.71*s,h+6.91},3.17,14.87);
        launch({-17,11*s,h+5.32},s);
        p({15,s*7.43,h+2.41},36,10.91,4.71,TEAM,1.91);
        V c={15,s*7.43,h+6.11},d=rise(.238);
        box(c,34,8.71,3.28,HUB,.96,.24,d,Y);
        tube(c-d*16+Z*3.31,c+d*12+Z*3.31,3.64,PANEL,18);
        tube(c+d*12+Z*3.31,c+d*19+Z*3.31,3.63,TEAM,18,.29);
        for(double x:{-12.,-4.,5.})tube(c+d*x+Z*3.31,c+d*(x+.61)+Z*3.31,3.84,STEEL,18);
        p({-36,s*5.44,h+1.87},8.91,7.74,3.42,HULL,.87);
        if(hero)for(int j=0;j<5;j++)slab({-15.+j*7.07,s*15.22,h-1.18},4.81,.64,1.36,BRONZE);
    }
    if(hero){
        tube({-40,0,h},{-40,0,h+16},.39,HUB,12);
        for(int i=0;i<6;i++){
            double y=sin(i*.94);
            slab({-41.-i*1.36,y,h+13.4},1.6,1.11,5.49,TEAM);
        }
        p({-12,0,h+18.67},9.81,9.23,1.49,BRONZE);
        // Ceremonial ship paint follows the hull stations around the bow.
        shape({sheer(l*.981,w*.976,4.14,-.12),sheer(l*.998,w*.996,6.32,-.04)},TEAM);
        for(double s:sides){
            line({{-42.,11.8*s,h+.18},{-41.,11.8*s,h+3.21},{-26.,14.11*s,h+3.21},
                  {-23.,14.11*s,h+.13}},.31,BRONZE);
            p({-6.11,8.48*s,h+15.67},6.22,3.79,2.21,TEAM);
            V pin={-26.,5.71*s,h+21.79};
            ring(pin,X,Y,2.73,.42,BRONZE,18);
            tube(pin-Z*1.97,pin-Z*.27,2.86,RED,18);
            brace({-19.,14.66*s,h+.27},29.,2.31,STEEL);
        }
    }
}
inline void carrier(){
    hull(117,32,8.31);
    shape({rect({0,0,8.5},116,32,5.01),rect({-.72,0,10.98},122,39,5.71)},HUB);
    p({-.7,0,11.26},122,39,.77,DECK,5.78,.27);
    for(double s:sides){
        slab({0,-5.3+9.23*s,11.74},111,.65,.18,IVORY);
        if(s<0)for(int j=0;j<10;j++)slab({-49.+j*10.41,-5.3,11.74},6.14,.76,.18,IVORY);
        for(int j=0;j<5;j++)slab({-47.+j*18.93,s*18.63,11.78},13.3,.61,.19,TEAM);
        for(int j=0;j<4;j++)button({-46.+j*26,s*18.14,12.07},.51,.44,AMBER,8);
        for(double x:{-31.,29.})launch({x,15.81*s,7.84},s);
    }
    for(int i=0;i<5;i++)slab({-46.+i*3,-5.3,11.74},.39,15.61,.19,IVORY);
    shield({-8,11,16.21},23.71,10.09,9.36,HULL,1.61);
    helm({-6,11,20.92},16.91,10.38,7.72);
    mast({-6,11,29.18},11.76,13.21,true);
    bead({-13,11,29.63},{2.5,2.5,3.21},IVORY);
    label({36,10,11.78},X,Y,8.57,68);
    for(double x:{-43.,21.}){
        lathe({{x-8,1.1,13.2,1.29,11.1},{x,1.77,13.55,1.76,11.1},{x+9,.31,13.31,.39,11.1}},PANEL,10);
        for(double s:sides)wing({x,11.1,13.56},{x-4.27,11.1+s*6.47,13.91},7.11,2.49,.59,HULL);
        fin({x-5,11.1,14.71},{x-7,11.1,17.44},4.08,1.72);
        bead({x+2.61,11.1,14.7},{2.53,.83,.87},WINDOW,10);
    }
}
inline void ocean(int style){
    bool liner=style==0;
    double l=liner?119:57,w=liner?31:19,h=liner?8:6;
    hull(l,w,h);
    if(liner){
        shape({sheer(l*.979,w*.976,4.28,-.12),sheer(l*.998,w*.995,6.56,-.04)},TEAM);
        for(int i=0;i<3;i++){
            double len=87-i*14.32,width=25-i*3.74,z=h+2.56+i*4.37;
            p({-3,0,z},len,width,4.48,IVORY,3.32,.32);
            for(double s:sides){
                for(int j=0;j<14;j++)slab({-3+(j-6.5)*len/15,s*width*.5,z},len/15-.74,.49,1.87,WINDOW);
                slab({-3,s*width*.5,z+1.79},len-.94,.56,.38,TEAM);
                if(i==1)for(double x:{-26.,-12.,2.,16.})launch({x,s*11.27,z-.71},s);
            }
        }
        for(double side:sides){
            brace({-29.,side*8.28,h+13.51},54.,1.57,IVORY);
            for(int j=0;j<5;j++){
                V pin={-28.+j*8.37,side*6.31,h+13.72};
                tube(pin,pin+Z*2.29,.179,STEEL,6);
                tube(pin+Z*2.24,pin+Z*3.31,1.82,j%2?AMBER:TEAM,12,.31);
            }
            ring({35.,side*12.61,h+2.57},X,Z,1.27,.36,AMBER,12);
        }
        helm({18,0,h+13.72},14.41,15,6.52,IVORY);
        mast({20,0,h+20.45},9.7,8.37,true);
        for(double x:{-20.,-4.}){
            funnel({x,0,h+13.44},4.08,10.08,RED);
            ring({x,0,h+22.41},X,Y,3.54,.41,IVORY,18);
            button({x,0,h+23.76},3.53,.88,LINK);
        }
        for(double side:sides){
            for(int j=0;j<7;j++){
                V a={-35.+j*9.91,side*12.61,h+4.81};
                slab(a,9.38,1.28,.41,IVORY);
                brace(a,4.41,1.27,STEEL);
            }
            line({{-31.,6.38*side,h+13.53},{-29.,6.38*side,h+17.41},
                  {-24.,6.38*side,h+17.41},{-24.,6.38*side,h+13.53}},.21,IVORY);
        }
    }else{
        for(double s:sides){
            V tow={16.,s*3.91,h+1.51};
            button(tow,1.46,2.73,HUB);
            button(tow+Z*1.33,1.79,.61,AMBER);
            ring({-.54,s*7.21,h+3.41},X,Z,1.74,.44,AMBER,16);
            brace({-6.,s*6.77,h+11.47},14.2,1.38,HUB);
            bar({-9.,s*2.36,h+10.27},{-16.,s*5.67,h+.19},.34,STEEL);
        }
        helm({2,0,h+.32},16.71,13.54,10.56,IVORY);
        funnel({-10,0,h+.41},2.99,14.33,RED);
        mast({4,0,h+11.81},8.21,8.51,false);
        for(double s:sides)for(int j=0;j<4;j++){
            V v={-13.+8.11*j,s*w*.5,h*.71};
            tube(v-Y*.42,v+Y*.42,1.69,RUBBER,14);
            tube(v-Y*.46,v+Y*.46,.84,HUB,14);
        }
        cover({-18,0,h+.62},3,HUB);
    }
}
inline void submarine(bool yuri){
    double l=yuri?87:91,w=yuri?11.41:8.42;
    lathe({{-l*.5,.81,4,.84},{-l*.41,w*.44,4,4.11},{-l*.27,w*.92,4,6.1},{0,w,4,7.83},
           {l*.31,w*.92,4,7.17},{l*.43,w*.66,4,4.81},{l*.48,1.41,4,1.12}},HUB,24);
    shield({yuri?10.:-6.,0,13.57},yuri?22:17,9.71,yuri?13.44:9.37,HULL,3.07);
    double x=yuri?10.:-6.,z=yuri?20.34:18.51;
    p({x-.84,0,z-.6},12.69,7.63,1.42,TEAM,2.47);
    for(double s:sides) {
        wing({x,s*2,15},{x-3,s*(yuri?20.71:11.61),15.1},10,5.84,1.17,HULL);
        wing({-l*.41,s*1.51,4},{-l*.47,s*12.61,4.27},12.57,4.26,.91,PANEL);
        for(int j=0;j<5;j++)p({(yuri?-24.:4.)+j*4.69,s*3.44,10.91},4.12,4.46,1.31,LINK,.74);
        bar({x+s*2,0,z},{x+2*s,0,z+4.61+s*1.26},.27,HUB);
        p({x+2*s,0,z+4.61+s*1.26},1.43,.97,.67,WINDOW);
        if(yuri){
            tube({-30,s*8.13,4.81},{20,s*8.13,4.81},2.67,TEAM,16);
            p({x+1,s*4.23,15.96},10.48,1.26,2.87,TEAM);
        }
    }
    fin({-l*.4,0,6},{-l*.47,0,yuri?19.:14.56},12.03,4.83,yuri?TEAM:HUB);
    cover({30,0,10.08},1.86,HUB);
}
inline void landing(int style){
    bool soviet=style==1,yuri=style==2;
    double l=yuri?63:soviet?67:64,w=yuri?37:soviet?31:33;
    // Ribbed flotation skirt around the deck.
    shape({rect({0,0,-1.17},l-4,w-3,7),rect({0,0,2.33},l,w,7.6),rect({0,0,5.43},l-1,w-1,8)},RUBBER,true);
    p({0,0,6.07},l-2,w-2,2.51,HUB,6.33);
    p({6,0,7.46},l-16,w-12,1.61,DECK,1.48);
    for(double s:sides){
        double side=s*(w*.5-3.94);
        for(int j=0;j<11;j++)slab({-l*.35+j*l*.0699,s*(w*.5-.29),2.33},.71,.84,4.73,LINK);
        p({4,side,8.71},l-23,5.49,4.89,HULL,1.06);
        for(int j=0;j<5;j++)p({-12.+8*j,side,11.33},6.32,4.56,1.26,j%2?TEAM:PANEL);
        for(int j=0;j<10;j++)slab({-8.+3.67*j,s*4.41,8.32},.41,7.55,.35,STEEL);
        V c={-l*.36,s*w*.262,13.11};
        if(yuri){
            bead(c,{7.71,7.26,6.17},PANEL);
            disk(c.x,c.y,c.z+4.46,4.51,1.48,TEAM);
            button(c+Z*5.51,3.06,1.14,SIGNAL);
        }else{
            ring(c,Y,Z,6.61,.98,HUB,24);ring(c-X*1.47,Y,Z,6.61,.61,TEAM,24);
            fanBlades(c,5.94,soviet?6:4,0);
            bar(c-Z*6,c,.57,LINK);
            for(double t:sides)bar(c,c+Y*(t*6.27),.19,STEEL);
        }
    }
    double dx=l*.5-2.81;
    box({dx,0,6.21},7.1,w-13,1.28,PANEL,.34,.13,rise(-.68));
    if(yuri) {
        bead({-13,0,12.54},{9.44,9.67,7.03},WINDOW,18);
        button({-13,0,19.41},4.72,1.72,TEAM);
    } else if(soviet){
        helm({-10,0,9.81},12.43,17.63,8.84);
        aerial({-10,4,19.31},6.77);
    }else {
        helm({-9,-8,9.61},11.7,10.71,8.19);
        mast({-11,-8,18.31},6.71,6.26,false);
        boxSide({-10,8.21,11.27},12.6,7.41,6.49,TEAM);
    }
}
