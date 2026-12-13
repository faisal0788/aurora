// Small vehicles retain readable team panels and an individually articulated
// running gear. The host supplies travel and heading for each instance.
inline void treadDeck(double l,double w,double h,int n,bool skirts, double offset=0){
    double tw=w*.193;
    shield({offset,0,h*.56},l-3,w-tw,6.82,SHADE,2.1);
    for(double s:sides){
        double y=(.5*w-tw*.52)*s;
        belts(offset,l-1.1,y,tw,n);
        p({offset-.7,y,7.94},l-1.9,tw+.56,1.19,HUB,.69,.18);
        int count=max(3,int(l/8));
        for(int j=0;j<count;j++){
            double pitch=(l-2.9)/count;
            double x=offset+((j+.5)/count-.5)*(l-2.9);
            p({x,y,8.65},pitch-.24,tw+.37,1.02,(j==1||j==count-2)?TEAM:PANEL,.3,.1);
            if(skirts){
                double side=y+s*(tw*.5+.34);
                p({x,side,6.95},pitch-.21,.82,3.36,j==1?TEAM:HULL,.18);
                for(double a:sides)tube({x+a*pitch*.33,side,7.58},{x+a*pitch*.33,side+s*.55,7.58},.15,BOLT,6);
                slab({x,side+s*.42,6.2},pitch*.77,.09,.22,HUB);
            }
        }
        slab({offset-l*.5+.19,y,7.95},.36,tw*.56,.65,RED);
    }
    shape({rect({offset,0,6.8},l-.8,w-tw,2.17),rect({offset-.6,0,9.6},l-1,w-tw+1.3,2.45),
        rect({offset-2.21,0,h-.37},l-8.5,w-tw-2.48,2.85),rect({offset-2.33,0,h},l-9.35,w-tw-3,2.5)},HULL,false,.41);
    lampPair({offset+l*.5-1,0,8.71},w*.278);
    for(double s:sides) {
        grate({offset-l*.5+6,s*w*.16,h+.13},7.5,w*.23,7);
        bar({offset+l*.5-.89,s*w*.16,6.52},{offset+l*.5-.5,s*w*.16,7.74},.24,STEEL);
        line({{offset+l*.5-1,s*w*.33,9.32},{offset+l*.5-1,s*w*.33,10.16},
              {offset+l*.5-6,s*w*.33,11.91},{offset+l*.5-6,s*w*.33,9.6}},.135,STEEL);
    }
}
inline void crown(double z,double r=7.45){
    disk(0,0,z,r,.94,LINK,28);
    disk(0,0,z+.51,r*.94,.56,HUB,28);
    disk(0,0,z+.91,r*.84,.4,PANEL,28);
}
inline void spine(V a,V b,double r,int material) {
    V d=(b-a).unit();
    tube(a,b,r,material,18,r*.83);
    tube(a,(a+b)*.5,r*1.31,HUB,16,r*1.14);
    tube(a,a+d*3,r*1.67,SHADE,14,r*1.47);
    for(double f:{.24,.53,.84}) tube(a+(b-a)*f,a+(b-a)*f+d*.53,r*(f>.8?1.02:1.27),f>.8?IVORY:STEEL,14);
    tube(b-d*2.2,b+d*.2,r*1.08,HUB,16);
    tube(b+d*.18,b+d*.23,r*.77,GRILLE,14);
}
inline void mainline(int style){
    bool lasher=style==1,mirage=style==2,art=style==4,unused=style==5,fixed=style==3;
    double l=lasher?48:fixed?57:mirage?47:unused?53:art?49:51;
    double w=lasher?24:fixed?28:art?23:mirage?25:27;
    treadDeck(l,w,11.8,lasher||art?6:7,!lasher&&!mirage);
    for(double s:sides) {
        boxSide({-l*.31,s*(w*.5-2.54),10.13},12.7,4.45,2.47,lasher?TEAM:HUB);
        box({l*.5-3.77,s*w*.109,10.75},6.32,3.14,.27,lasher?TEAM:PANEL,.25,.08,rise(-.381));
        for(int j=0;j<3;j++)slab({l*.3-2.1*j,s*w*.406,9.23},1.19,w*.14,.27,HUB);
    }
    cover({l*.28,-3.51,11.93},1.83,PANEL);
    p({l*.28+1.5,-3.51,12.63},.68,2.6,.73,WINDOW);
    if(!lasher)roll({-l*.43,0,13.04},w*.44);
    Joint head(fixed||art||mirage?0:1);
    crown(12.09,8.5);
    if(fixed||art){
        shield({-3,0,15.7},art?23:32,w-6,7.22,PANEL,3.28,-2.4);
        for(double s:sides){
            p({-6,s*(w*.5-3.7),16.45},14,3.17,4.26,TEAM,1.07);
            slab({-9,s*(w*.5-2.04),17.08},4,.32,.29,IVORY);
        }
        cover({-8,4.27,19.56},2,HULL);
        aerial({-8,-4,19.3},6.3);
        p({9,0,15.89},6,7.73,5.03,HUB,1.05,.42);
        spine({10,0,16.38},{fixed?44.:33.,0,art?25.:16.61},fixed?1.12:1.5,SHADE);
        if(art)for(double s:sides)box({19,s*2,20.63},13,1.1,2.08,HULL,.33,.23,rise(.36));
        return;
    }
    if(mirage){
        bead({-.85,0,14.08},{10.9,9.42,4.57},HUB,20);
        for(double s:sides) {
            p({-4,s*8.13,16.2},17,3.21,4.88,TEAM,1.45,.43);
            for(int j=0;j<4;++j)slab({-9.7+j*3.28,s*8.13,18.68},2.33,2.37,.31,LINK);
        }
        disk(0,0,18.63,6.14,.82,STEEL);
        bead({0,0,19},{5.29,5.29,4.04},WINDOW,20);
        for(int j=0;j<8;j++) {
            V d=course(j*TAU/8);
            bar(d*5.5+Z*19,d*3.31+Z*22.4,.21,EDGE);
            button(d*6.9+Z*17.63,.58,.51,SIGNAL,10);
        }
        return;
    }
    if(lasher) {
        shape({ellipse(-1,0,12.74,20,14),ellipse(-3,0,14.42,25,17.26),ellipse(-3.5,0,16.77,22,16),ellipse(-6,0,19.5,15,11)},HULL,true);
        for(double s:sides) {
            shape({rect({-4,s*7.42,13.4},21,3.48,1.44),rect({-7,s*8.55,16},21.27,3.6,1.59),rect({-11,s*8.6,19.77},11.94,2.32,.91)},PANEL,false,.43);
            p({-11,s*8.6,19.97},10.6,2.12,.68,TEAM,.65);
            for(int j=0;j<4;++j)slab({-.1-j*2.34,s*9.59,16.3},1.23,.42,1.14,SIGNAL);
            bar({-4,s*5,17.31},{1,s*3.31,17.31},.43,BRONZE);
        }
    } else if(unused){
        bead({-1,0,15.11},{13.14,10.65,5.31},HULL,24);
        for(double s:sides)tube({-8,s*8.74,16.39},{3,s*8.74,16.39},2.27,TEAM,14);
        roll({-12,0,17.2},15.16);
    } else {
        shield({-2.01,0,15.59},27.4,19.36,6.68,HULL,4.74,-1.42);
        for(double s:sides){
            for(int j=0;j<3;j++) {
                V a={2.33-5.54*j,9.24*s,15.57};
                p(a,5.3,2.38,4.07,j==1?TEAM:PANEL,.42,.27);
                for(double u:sides)tube(a+X*(u*1.72)+Z*.93,a+X*(u*1.72)+Z*.93+Y*(s*1.36),.16,EDGE,7);
            }
            V d=X*.707-Y*(s*.707);
            box({7.49,6.65*s,15.86},7.23,2.31,4.15,PANEL,.49,.22,d,Z.cross(d));
            box({7.49,6.65*s,15.86},1.7,2.53,4.24,TEAM,.24,.13,d,Z.cross(d));
        }
        roll({-16,0,16.45},13.7);
        p({-9.3,0,19.03},3.07,11.01,.4,TEAM);
        slab({-9.88,0,19.27},.41,10,.18,IVORY);
    }
    double top=lasher?19.45:unused?20.3:19.12;
    cover({-3.6,3.09,top},2.12,PANEL);
    cover({-2.71,-2.63,top},1.67,HULL);
    aerial({-9.86,-3.22,top-.27},lasher?4.8:7.42);
    p({1.74,2.11,top+.38},2.94,3.17,1.44,SHADE);
    slab({3.23,2.11,top+.47},.17,2.66,.82,WINDOW);
    p({9,0,15.91},6,5.48,4.13,SHADE,.96,.46);
    spine({10.24,0,15.82},{lasher?33.9:unused?36.:38.65,0,15.82},lasher?.82:1.01,PANEL);
    if(lasher)for(int j=0;j<4;j++)tube({14.+j*1.73,0,15.82},{14.45+j*1.73,0,15.82},1.39,BRONZE,12);
}
inline void cabFront(double cx,double cy,double width,double floor,double roof,int paint){
    double hi=roof-floor,split=floor+hi*.51;
    p({cx,cy,(floor+split)*.5},14.38,width,split-floor,paint,.92,.42);
    shape({rect({cx,cy,split-.32},14.2,width-.28,1.21),rect({cx-1.67,cy,roof-.49},10.82,width-1.4,1.04)},WINDOW);
    p({cx-1.43,cy,roof},11.63,width-.28,.87,PANEL,1.38,.23);
    for(double s:sides) {
        V foot={cx+6.55,cy+s*(width*.5-.86),split};
        bar(foot,foot+V{-3.36,-.4*s,roof-split},.41,paint);
        p({cx-6.21,cy+s*(width*.5-.73),(split+roof)*.5},1.87,1.44,roof-split,paint);
        V mir={cx+3.1,cy+s*(width*.5-.17),roof-1.31};
        line({mir,mir+Y*(s*1.8),mir+Y*(s*1.8)-Z*2.71},.16,HUB);
        slab(mir+Y*(s*1.8)-Z*1.92,.56,.94,1.85,LINK);
        slab({cx+.3,cy+s*width*.5,split-2.11},8.6,.28,1.21,TEAM);
        line({{cx+6.9,cy+s*width*.13,split},{cx+6.1,cy+s*width*.26,split+1.34},{cx+6.29,cy+s*width*.38,split+1.15}},.092,LINK);
        bar({cx+7.3,cy+s*(width*.37),floor+1.26},{cx+7.53,cy+s*(width*.37),floor+1.26},.73,LIGHT,9);
    }
    bar({cx+7.15,cy,split},{cx+3.59,cy,roof},.28,paint);
    radiator({cx+7.27,cy,floor+(split-floor)*.46},width*.51,hi*.35);
    p({cx+7.18,cy,floor+.53},1.71,width+.75,1.32,LINK,.33);
}
inline void gantry(double x,double z,double l){
    for(double s:sides) {
        double y=s*3.27;
        line({{x,y,z},{x+l,y,z},{x+l-1,y,z+4.31},{x+1,y,z+4.31},{x,y,z}},.42,PANEL);
        int n=int(l/4);
        for(int i=0;i<n;i++)bar({x+l*i/n,y,z+(i%2)*4.31},{x+l*(i+1)/n,y,z+((i+1)%2)*4.31},.32,i%3?HUB:TEAM);
    }
    for(int i=1;i<l/6;i++)bar({x+6*i,-3.3,z+4.23},{x+6*i,3.3,z+4.23},.34,LINK);
}
inline void construction(bool psychic){
    double l=psychic?81:71,w=psychic?28:31,x=l*.5;
    shield({0,0,7.59},l,w-4,8.28,SHADE,2.46);
    for(double s:sides) {
        int n=psychic?6:5;
        for(int j=0;j<n;j++)wheel((l-12.5)*(j/(n-1.)-.5),s*(w*.5-1.34),5.02,5.03);
        p({-.68,s*(w*.5-1.5),10.87},l-1,6.7,1.36,HUB,.86);
        for(int j=0;j<7;j++) {
            V a={-x+4.8+j*(l-19)/7,s*w*.48,12.35};
            p(a,(l-20)/7,3.18,2.57,j%3?PANEL:TEAM);
            slab(a+Y*(s*1.68),2.38,.21,.53,j%2?IVORY:AMBER);
        }
        slab({-x,s*w*.35,9.98},.24,3.76,.74,RED);
        pipe({x-17.31,s*(w*.5-3.68),11.61},16.48);
    }
    p({-.83,0,12.5},l-3,w-3,2.2,HULL,1.8);
    double cx=x-7.46;
    if(psychic){
        cabFront(cx,0,22,10.26,24.73,HULL);
        shield({-9,0,17.12},l-21,w-3,8.33,HULL,3.1);
        for(double s:sides){
            for(int j=0;j<6;j++) {
                V o={-x+5.2+j*8.53,s*11.48,17.18};
                p(o,8.42,6.63,8.33,(j==1||j==4)?TEAM:HUB,.79,.31);
                for(double t:sides)slab(o+Y*(3.39*s)+X*(2*t),.68,.21,5.31,STEEL);
                grate(o+Z*4.25,5.9,4.56,5);
            }
            aerial({-x+5,s*7.28,20.84},10.54);
        }
        for(double x0:{-28.,-7.}){
            button({x0,0,21.72},7.34,2.47,LINK,22);
            button({x0,0,23.03},6.23,1.18,TEAM,22);
            grate({x0,0,23.78},8.11,8.22,8);
        }
        V a={-22,0,25.46},d={-.65,0,.76};
        tube(a,a+d*6.25,5.72,HUB,26,12.12);
        tube(a+d*5.89,a+d*6.69,12.22,STEEL,32);
        tube(a+d*6.61,a+d*6.88,11.53,HULL,32);
        for(int i=0;i<14;++i){
            V r=Y*cos(i*TAU/14)+V{.76,0,.65}*sin(i*TAU/14);
            bar(a+d*6.89,a+d*6.89+r*11.4,.12,HUB);
            if(i%4==0)bar(a+d*6.89+r*9,a+d*11.96,.19,EDGE);
        }
        tube(a+d*11.93,a+d*13.71,1.72,TEAM,16);
        for(double s:sides){
            V a={7,s*7.2,22};
            tube(a-X*11,a+X*6,2.25,LINK,16);
            for(int j=0;j<5;++j)tube(a+X*(1.73*j-9.33),a+X*(1.73*j-8.54),2.41,BRONZE,14);
        }
    }else{
        cabFront(cx,-5.4,17.99,10.24,25.47,HULL);
        p({cx,9.71,16.18},15.11,10.71,10.21,PANEL,.88);
        grate({cx,9.71,21.43},11,7.29,9);
        radiator({cx+7.61,9.71,16.24},8.4,7.31);
        button({-10,0,14.6},12,2.32,LINK,28);
        shield({-10,0,19.02},36.1,25.3,7.28,PANEL,2.37);
        for(double s:sides) {
            p({-10,s*9.67,23.64},35,5.1,4.75,TEAM,.55);
            for(int j=0;j<5;j++)slab({-22.3+j*6.19,s*9.67,26.11},.75,5.44,.38,HUB);
            boxSide({-30,s*7.19,17.78},7,11.72,6.93,HUB);
            grate({-30,s*7.19,21.48},5.47,8.87,6);
            line({{-23,s*5.4,23},{-24,s*5.4,29},{14,s*5.4,29},{10,s*5.4,22}},.35,STEEL);
        }
        gantry(-28,25.2,45);
        lantern({cx-1,-10,26.1});
        cover({cx-2,-3,25.98},2.14,PANEL);
        p({-9,0,23.61},39.23,9.99,2.91,HUB);
        p({13,0,25.51},7,6.47,4.12,BRONZE,.52);
    }
}
inline void fortress(){
    treadDeck(62,36,13,8,true);
    shield({-2,0,17.11},59,34,13.84,HULL,4.8,-2.14);
    for(double s:sides){
        for(int j=0;j<5;j++){
            V pos={-24.1+9.96*j,s*16.4,17.4};
            V side={0,.957*s,.29};
            box(pos,9.69,2.46,7.4,(j==1||j==4)?TEAM:HULL,.83,.26,X,side);
            box(pos+side*1.27+Z*.94,6.66,.73,2.29,HUB,.33,.18,X,side);
            box(pos+side*1.75+Z*.94,5.47,.44,1.16,WINDOW,.27,.15,X,side);
            for(double k:sides)tube(pos+side+X*(k*3.84),pos+side*1.57+X*(k*3.84),.17,STEEL,7);
            if(j==0||j==3){
                V a=pos+side*1.84+Z*.53;
                tube(a,a+Y*(s*6.67),.29,LINK,10);tube(a+Y*(s*6.21),a+Y*(s*7.28),.38,HUB,10);
            }
        }
        box({24.87,6.54*s,19.52},10.26,4.4,.79,LINK,.68,.29,Y,rise(1.98));
        box({25.38,6.54*s,19.89},8.89,2.98,.53,WINDOW,.52,.19,Y,rise(1.98));
        grate({-20,7.48*s,24.25},11.1,9.71,10);
        cover({10,6.62*s,24.24},3.06,PANEL);
        aerial({-23.67,11.32*s,24.11},8.33);
        line({{-11.36,s*11.36,24},{-11.36,s*11.36,25.34},{4.45,s*11.36,25.34},{4.45,s*11.36,23.96}},.18,STEEL);
        for(double x:{-10.,-5.,0.})slab({x,s*8.49,24.42},4.48,4.17,.68,PANEL);
        p({-31.61,s*5.44,15.19},1.34,10.46,12.82,PANEL,.27);
        slab({-32.38,s*5.44,17.66},.37,6.4,2.17,WINDOW);
        for(double t:sides)slab({-32.42,s*8.7,15.36+4.25*t},.33,2.16,1.07,HUB);
    }
    p({19,0,24.28},4.89,21.34,.42,TEAM);
    p({-4,0,24.21},16.34,10.72,.45,LINK);
    p({-4,0,24.63},15.71,10.23,.52,HULL);
    for(double s:sides)slab({-4,1.53*s,24.976},10.25,1.31,.12,IVORY);
    p({30.24,0,12.42},5.88,29,5.26,LINK,1.1);
    radiator({33.3,0,12.3},16,4.1);
    lampPair({32.96,0,13.16},11.2);
}
inline void miner(int style){
    bool yuri=style==2,full=style==0,spare=style==3;
    double l=yuri?68:56,w=yuri?35:28;
    if(yuri){
        treadDeck(l,w,12.44,8,true);
        shape({rect({1,0,10.44},62,34,3.44),rect({1,0,17.52},60,33,2.6),rect({0,0,22.32},53,31,2.78)},HULL);
        for(double s:sides){
            p({-3,s*16,16.5},40,3.43,7.6,TEAM,.76);
            for(int j=0;j<6;j++){
                V a={-22.+j*7.6,s*17.58,16.38};
                slab(a,6.08,1.17,5.11,HUB);
                for(int k=0;k<4;k++)slab(a+Y*(.58*s)+Z*(1.08*k-1.51),5.64,.38,.4,STEEL);
            }
            for(double u:{-14.,4.}){
                V a={u,s*9.42,22.41};
                button(a,5.67,1.68,LINK,22);button(a+Z*2.28,4.99,3.76,TEAM,22);
                button(a+Z*4.11,4.43,.71,STEEL,24);button(a+Z*4.51,3.68,.48,GRILLE,24);
                for(int k=0;k<5;k++)slab(a+Z*4.84+X*(k-2)*1.21,.56,k==0||k==4?4.58:6.22,.27,HUB);
                for(double u:sides)line({a+X*(u*5.44),a+X*(u*5.44)+Z*4.31,a+X*(u*4.39)+Z*4.31},.32,BRONZE);
            }
            pipe({-25,s*10,20.81},8.18);
            p({24,s*7.26,20.64},7.99,11.93,5.1,HUB,1.28);
            p({27.72,s*7.26,20.75},1.83,9.31,2.06,WINDOW,.38);
            aerial({21,s*11.36,22.5},7);
        }
        p({-31.64,0,15.57},6.67,25.31,9.62,SHADE,.84);
        for(int j=0;j<7;j++)slab({-35.19,0,11.77+1.22*j},.53,24.83,.77,j==6?TEAM:HUB);
        Joint head(1);
        crown(23.41,6.45);
        p({0,0,26.43},10,9.23,4.26,HULL,1.14);
        spine({4,0,26.54},{19,0,32.3},.87,HUB);
        return;
    }
    p({0,0,6.88},l,w-9,7.91,SHADE,2);
    for(double s:sides){
        for(double a:{-20.,-10.6,7.,17.61})wheel(a,s*11.46,4.53,4.99);
        p({0,s*11.44,9.8},l-2,6.2,1.1,HUB,.81);
        p({-1,s*12.26,7.41},7.28,4.12,5.77,TEAM,.34);
        for(int j=0;j<3;j++)slab({-1.1,s*14.23,5.91+j*1.53},6.58,.7,.39,STEEL);
    }
    p({0,0,10.36},l-1,w,2.31,HULL,1.9);
    // Front bumper face is visible below the offset cabin.
    p({28.07,0,6.31},1.6,19.11,4.74,HUB,.57,.24);
    radiator({28.94,0,6.32},9.57,3.17);
    lampPair({28.66,0,6.93},7.28);
    cabFront(19.67,-4.62,17.21,8.92,22.32,HULL);
    p({19.74,8.63,15.38},14.69,9.41,8.49,PANEL,.81);
    grate({19.74,8.63,19.83},12.48,7.79,10);
    radiator({27.21,8.63,15.37},7.58,6.4);
    pipe({10.72,9.31,10.76},14.43);
    if(full){
        p({-8.58,0,13.21},35.11,25.73,3.59,SHADE,2.41);
        for(double s:sides) {
            V c={-8.61,s*11.39,18.74};
            p(c,36.82,3,9.93,TEAM,.74);
            for(int j=0;j<5;j++)p(c+X*(8.16*j-16.32),1.72,3.98,10.54,HULL);
            slab(c+Z*5.16,37.71,4.11,.67,STEEL);
            box(c+Z*(-1.1)+Y*(-s*4.7),32.29,8,1.08,PANEL,.27,.11,X,{0,.866,.5*s});
        }
        for(double x0:{-25.,7.54})p({x0,0,18.74},2.63,21,10.1,HUB);
        for(int j=0;j<7;j++)slab({-20.6+4.1*j,0,15.18},2.27,17,.61,HUB);
        for(double k:sides){
            V o={-9.21,k*4.12,15.63};
            button(o,3.96,1.23,STEEL);button(o+Z*.91,3.31,1.18,WINDOW);
            Joint spinner(25,o);
            for(int i=0;i<3;i++) {
                V d=course(i*TAU/3);
                slab(o+Z*1.71+d*2.22,2.81,.64,.38,SIGNAL,d,Z.cross(d));
            }
        }
    } else {
        for(double s:sides){
            p({-8,s*7.72,12.01},36.49,1.34,1.92,HUB);
            for(int j=0;j<4;j++)grate({-22.+j*9,s*4.,11.72},7.49,5.4,7);
            slab({-11.86,s*11.83,11.84},27,2.61,.36,TEAM);
        }
        if(spare) {
            boxSide({-12,0,15.6},22,13,6,HUB,5);
            aerial({-22,4.4,18.54},5.33);
        } else cover({-4,0,12.04},3.33,PANEL);
    }
}
inline void wheeled(double l,double w,int n) {
    p({0,0,6.4},l-3,w-6,6.46,SHADE,2.61);
    for(double s:sides){
        for(int j=0;j<n;++j)wheel((l-11)*(j/(n-1.)-.5),s*(w*.5-1.7),4.11,4.18);
        p({0,s*(w*.5-1.7),8.91},l-1,5.37,1.11,HUB,.83);
    }
    shield({0,0,11.42},l,w-1,7.24,HULL,3.1,-1.71);
    for(double s:sides) {
        boxSide({-l*.19,s*(w*.5-.74),11.52},l*.46,2.83,4.09,TEAM,4);
        V cab={l*.355,s*4.18,15.11};
        p(cab,5.27,6.43,2.96,HUB,.47,.22);
        slab(cab+X*2.74+Z*.36,.32,5.46,1.24,WINDOW);
        slab(cab+X*2.73+Z*1.07,.74,5.82,.24,STEEL);
        slab(cab+Y*(s*3.21)+Z*.36,3.81,.2,1.24,WINDOW);
        line({cab+V{-.54,-.84,1.42},cab+V{-.54,-.84,1.97},cab+V{-.54,.84,1.97},cab+V{-.54,.84,1.42}},.108,STEEL);
        V door={6.32,s*(w*.5-1.09),11.81};
        slab(door,7.63,1.17,4.63,PANEL);
        slab(door+Y*(s*.64)+Z*.82,5.67,.23,1.22,SHADE);
        for(double x:sides)slab(door+X*(x*2.73)+Y*(s*.62)-Z*1.53,1.23,.4,.51,HUB);
        line({{l*.44,s*w*.4,9.21},{l*.44,s*w*.4,10.91},{l*.29,s*w*.4,13.91},{l*.29,s*w*.4,9.21}},.119,STEEL);
        aerial({-l*.4,s*7,14.91},s>0?5.42:8.76);
    }
    p({l*.476,0,7.91},2.32,w*.77,2.34,HUB,.45);
    radiator({l*.505,0,7.91},w*.39,1.86);
    lampPair({l*.47,0,10.93},w*.32);
    grate({-l*.31,0,15.19},l*.19,w*.51,7);
}
inline void ifv(){
    wheeled(45,22.66,3);
    Joint head(1);
    crown(15.22,5.56);
    p({-.34,0,18.91},8.61,6.3,5.09,HUB,1.28);
    for(double s:sides){
        box({0,4.31*s,20.76},13.03,4.34,4.69,TEAM,.54,.21,rise(.22));
        box({-.7,4.31*s,22.92},11.6,3.99,.57,PANEL,.48,.16,rise(.22));
        for(double x:{-4.,-.7,2.6}){
            V n=rise(.22),h=n.cross(Y);
            V mid={-.7,4.31*s,22.92};
            slab(mid+n*x+h*.31,.42,4.11,.17,STEEL,n);
            slab(mid+n*x+Y*(s*2.2)-h*2,.44,.21,3.54,HUB,n);
        }
        for(double u:sides)for(double v:sides) {
            V c={6.45,4.31*s+u,22.16+v};
            tube(c-X*.5,c+X*.19,.88,STEEL,12);
            tube(c+X*.17,c+X*.27,.67,GRILLE,12);
        }
    }
    p({0,0,21.86},5.32,3.76,1.07,WINDOW);
}
inline void frontOutfit(double l,double h,double w){
    // Viewport, service hatch and two strips over the forward deck.
    double x=l*.5-11.47;
    cover({x,3.58,h+.14},2.21,PANEL);
    p({x+1.84,3.58,h+.73},1.16,3.42,1.24,HUB,.39);
    slab({x+2.45,3.58,h+.76},.17,2.89,.73,WINDOW);
    grate({x,-3.47,h+.14},4.29,4.67,4);
    double slope=atan2(h-9.6,6.51);
    V dir=rise(-slope);
    for(double s:sides){
        V cen={l*.5-3.74,s*w*.115,(9.6+h)*.5};
        box(cen,6.11,w*.16,.34,PANEL,.24,.08,dir);
        slab(cen+dir*.91+dir.cross(Y)*.21,.39,w*.134,.17,STEEL,dir);
        for(double t:sides){
            V a={x+t*2.12,s*w*.411,9.35};
            button(a,.29,.28,HUB,7);
        }
        bar({l*.5-10.07,s*w*.41,9.34},{l*.5-7.24,s*w*.41,9.34},.13,STEEL);
    }
}
inline void prism(){
    treadDeck(51,26,12.01,7,true);
    frontOutfit(51,12.01,26);
    for(double s:sides) {
        boxSide({-8,s*10.54,11.6},20,4.67,4.73,TEAM,3);
        grate({-15.39,s*5.12,12.21},7.46,5.92,6);
    }
    Joint head(1);crown(12.41);
    shield({0,0,16.21},15.42,15.14,5.51,HUB,3.14);
    for(int i=0;i<4;i++) {
        V d=course(i*TAU/4+.79),n=Z.cross(d);
        box(d*4.92+Z*20.2,2.6,3.41,8.58,TEAM,.49,.19,d,n);
        box(d*4.92+Z*24.59,2.72,3.69,.42,EDGE,.28,.11,d,n);
        line({d*6+Z*16,d*6+Z*21.5,d*4.55+Z*23.51},.23,HUB);
    }
    disk(0,0,20,3.86,5.43,WINDOW,12);disk(0,0,23.28,4.55,.84,STEEL,12);
    tube({0,0,23.59},{0,0,28.66},2.98,SIGNAL,6,4.21);pointed({0,0,28.66},{0,0,33.41},4.21,SIGNAL,6);
    ring({0,0,28.46},X,Y,4.37,.22,EDGE,12);
}
inline void psychic(int kind){
    bool chaos=kind==0,rotor=kind==1,mind=kind==2;
    if(chaos) {
        shield({0,0,6.32},33,16,6.47,SHADE,2.84);
        for(double s:sides){
            for(double x:sides)wheel(x*13.21,s*8.87,5.27,5.43);
            for(double x:sides){
                V top={x*12.92,s*8.13,10.68};
                p(top,11.68,7.41,1.07,TEAM,.71);
                if(x<0)grate(top+Z*.65,7.51,4.47,6);
                else {
                    for(double t:sides)slab(top+Y*(s*t*2.41)+Z*.59,8.47,.34,.18,PANEL);
                    bar(top-X*2.37+Z*.69,top+X*2.37+Z*.69,.19,HUB);
                }
            }
            tube({-8,s*6.47,11.37},{8,s*6.47,11.37},2.91,BRONZE,16);
            for(double x:sides)tube({x*5.42-.44,s*6.47,11.37},{x*5.42+.44,s*6.47,11.37},3.04,LINK,14);
            line({{-8,s*6.47,11.37},{-11,s*6.47,11.37},{-11,s*3.1,15.71},{-4,s*3.1,16.51}},.38,STEEL);
        }
        bead({.86,0,13.54},{9.71,7.44,8.07},PANEL,20);
        button({.86,0,20.18},6.37,1.21,TEAM,20);
        button({.86,0,21.05},4.96,1.19,HUB,20);
        button({.86,0,21.73},4.13,.39,WINDOW,20);
        for(int j=0;j<8;j++)button(V{.86,0,20.84}+course(j*TAU/8)*5.57,.28,.21,STEEL,8);
        for(int i=0;i<8;i++){
            V d=course(i*TAU/8);
            tube(d*7.68+Z*15.3,d*10.59+Z*15.62,.72,HUB,9,1.03);
        }
        lampPair({15.93,0,8.13},3.52);
        return;
    }
    if(rotor)wheeled(43,24,3);
    else treadDeck(mind?59:54,mind?36:26,13.27,mind?7:6,true);
    if(mind){
        bead({-4.92,0,15.2},{24.5,16.84,9.36},HULL,22);
        for(double s:sides){
            p({-7.72,s*14.86,14.27},36.42,6.34,8.21,HUB,2.49,.62);
            for(int j=0;j<4;++j)slab({-20+j*7.46,s*17.98,15.34},5.98,.51,5.41,TEAM);
            bar({-23,s*12,17.21},{-18,s*7.44,25.7},1.04,BRONZE,12);
            bar({-23,s*12,17.21},{-23,s*3.32,18.1},1.11,HUB,12);
        }
        disk(-5,0,22,13.69,3.31,LINK,32);
        disk(-5,0,24.02,13.33,1.54,TEAM,32);
        bead({-5,0,24.91},{11.99,11.99,8.67},WINDOW,24);
        for(int j=0;j<8;++j){
            V d=course(TAU*j/8);
            ring({-5,0,24.91},d,Z*.738,12.22,.27,HUB,6,0,1.33);
            button(V{-5,0,24.9}+d*12.4,.76,.88,SIGNAL);
        }
        bead({-5,0,34.25},{3.28,3.28,2.52},BRONZE);
        p({20,0,13.29},11.37,18.27,4.76,PANEL,2.2);
        p({23,0,15.01},6.13,12.64,2.35,WINDOW,1.87);
        bar({26.24,0,14.31},{25.89,0,16.4},.19,STEEL);
        grate({17.88,0,15.82},3.17,10.12,4);
        for(double s:sides){
            for(int i=0;i<5;i++)slab({-21.+i*6.86,s*14.63,18.44},1.31,5.38,.32,PANEL);
            line({{18.62,s*8.31,15.52},{18.62,s*8.31,16.2},{22.52,s*8.31,16.2},{22.52,s*8.31,15.52}},.141,HUB);
        }
        return;
    }
    if(!rotor)frontOutfit(54,13.27,26);
    Joint head(1);
    if(rotor){
        crown(15.29,6.41);
        bead({-1.36,0,18.42},{8.11,6.71,3.71},TEAM);
        cover({-3.81,0,22.03},1.78,HUB);
        p({.87,0,22.26},2.75,2.31,1.52,PANEL);
        slab({2.28,0,22.39},.17,1.99,.76,WINDOW);
        for(double s:sides){
            V a={-.4,4.12*s,19.42},dir=rise(.19);
            tube(a-dir*4,a+dir*6,2.69,HUB,16);
            for(int i=0;i<6;++i){
                V d=Y*cos(i*TAU/6)+rise(.19+TAU/4)*sin(i*TAU/6);
                tube(a+dir*5+d*1.16,a+dir*18+d*1.16,.48,STEEL,8);
            }
            for(double x:{6.,12.,17.4})tube(a+dir*x,a+dir*(x+.88),1.92,LINK,14);
        }
        return;
    }
    crown(13.62,8.72);
    bead({-5,0,19.14},{11.84,9.41,6.68},TEAM,20);
    for(double s:sides) {
        V a={-4,s*7.95,22.11};
        tube(a-X*4,a+X*19.29,1.93,STEEL,14);
        tube(a-X*2,a+X*5.46,3.67,HUB,16);
        for(int j=0;j<5;++j)tube(a+X*(4.1+j*2.31),a+X*(5.3+j*2.31),2.79,BRONZE,14);
        V tip=a+X*18.76+Y*(-s*4.52);
        ring(tip,X,Y*s,4.52,1.86,PANEL,9,0,TAU*.25);
        tube(tip+X*4.52+Y*(s*.49),tip+X*4.52-Y*(s*.41),1.84,HUB,14);
        tube(tip+X*4.52-Y*(s*.39),tip+X*4.52-Y*(s*.62),1.34,SIGNAL,14);
        ring({-3.6,0,22.48},Y*s,Z,9.91,1.17,EDGE,10,.04,TAU*.25);
        button(a+X*13.28+Z*2.37,.78,.42,SIGNAL);
    }
    grate({-5,0,25.87},8.22,7.2,7);
}
inline void robot(){
    for(double s:sides){
        V a={-9,0,6.22},b={7,s*12.41,4.23},d=(b-a).unit();
        box((a+b)*.5,(b-a).len(),4.03,3.34,HULL,.46,.21,d,Z.cross(d).unit());
        bead(b,{6.28,4.23,3.78},PANEL);
        disk(b.x,b.y,2.31,4.13,1.46,TEAM);
        disk(b.x,b.y,1.48,3.92,.33,SIGNAL);
        disk(b.x,b.y,7.79,2.79,.51,HUB);
        disk(b.x,b.y,8.08,2.34,.21,PANEL);
        for(int j=0;j<5;j++)slab(b+Z*4.01+X*((j-2)*.69),.36,j==0||j==4?2.47:3.26,.19,GRILLE);
        for(double u:sides)bar(a+d*4+Y*(u*.84)+Z*1.62,b+Y*(u*.84)+Z*1.62,.27,STEEL);
        slab(b+X*5.53+Z*1.07,1.19,1.89,.79,TEAM);
    }
    bead({-6.33,0,8},{12.72,5.11,4.8},HUB);
    lampPair({4.77,0,7.84},2.2);
    Joint head(1);crown(11.91,4.68);
    p({0,0,14.61},12.51,9.15,4.27,TEAM,2.1);
    p({2,0,16.61},7.91,6.51,1.94,WINDOW,1.52);
    slab({1.94,0,17.67},7.41,.37,.23,HUB);
    for(double s:sides){
        p({-.87,s*4.49,14.62},7.11,.62,2.37,HUB);
        for(int j=0;j<5;j++)slab({-2.96+j*1.03,s*4.84,14.82},.51,.27,1.43,PANEL);
    }
    grate({-3.94,0,16.92},3.32,4.58,4);
    spine({4,0,14.7},{22.66,0,14.7},.71,HUB);
    aerial({-4.15,-2.74,16.59},9.98);
}
