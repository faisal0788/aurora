// Civilian traffic. Individual wheelbases, glasshouse profiles, wheel wells,
// roof hardware, and rear bodies are part of the silhouette in the field.
inline void stripLight(V a){
    p(a,1.89,8.1,.51,LINK);
    for(double s:sides)p(a+V{0,2.36*s,.69},1.62,3.31,1.07,s<0?RED:SIGNAL,.33);
    slab(a+Z*.73,1.61,1.12,.84,IVORY);
}
inline void vanFrame(double l,double w,double r,int n=2){
    p({0,0,r*1.17},l-2.7,w-5,r*1.36,LINK,1.64);
    p({0,0,r*2.07},l,w,.98,HUB,.93);
    double front=l*.5;
    for(double s:sides){
        for(int i=0;i<n;i++){
            double x=i==0?front-r-3:-front+r+3.46+(i-1)*(r*2+.96);
            wheel(x,s*(w*.5-1.38),r,3.04,false);
            slab({x,s*(w*.5-1.13),2*r+.44},r*2.6,3.71,.38,HULL);
            slab({x-r-.47,s*(w*.5-1.11),r*1.46},.36,2.86,r*.9,LINK);
        }
        slab({-front+.12,s*(w*.5-2),r*1.71},.83,2.97,.83,RED);
    }
}
inline void saloon(int style){
    // CAR, BCAB, COP, EUROC, JEEP, LIMO, PICK, STANG, SUVB, SUVW, TAXI, YCAB, PTRUCK.
    struct Form {double length,width,tyre,nose,rear,cabin,roof,hood,back;int doors;};
    constexpr Form forms[]={
        {39,16,3.13,12.6,-12.4,22.8,13.92,7.87,-1.33,2},
        {39,16,3.23,12.5,-12.1,25.3,15.59,8.43,-3.62,2},
        {43,17,3.41,13.3,-13.8,24.8,14.32,8.37,-.88,2},
        {31,15.3,3,9.42,-9.8,23.61,14.08,7.35,-1.84,2},
        {41,19,4.02,13.1,-13.6,19.54,17.1,9.68,-2.2,1},
        {57,17.3,3.22,20.5,-20.8,39.6,14.17,7.98,-1.45,3},
        {44,17.4,3.72,14.61,-13.05,16,15.74,8.76,3.97,1},
        {42,17.2,3.45,12.37,-13.58,19.46,12.12,7.23,-3.36,1},
        {42,18.81,3.86,13.26,-13.49,30.4,16.81,9.24,-4.06,3},
        {43,18.78,3.85,13.63,-13.99,31.06,16.77,9.23,-4.45,3},
        {41,16.4,3.18,13.41,-12.91,23.12,14.45,7.9,-2.41,2},
        {39,16,3.29,12.51,-12.41,23.23,14.38,7.93,-1.13,2},
        {47.2,18.1,3.91,15.69,-15.15,19.88,17.11,9.13,4.91,2}
    };
    auto a=forms[style];
    double w=a.width,l=a.length,h=a.hood,r=a.tyre,x=a.back,front=l*.5;
    bool sports=style==7,pick=style==6||style==12,off=style==4,suv=style==8||style==9;
    bool hatch=style==3||style==1||suv;
    double xx=x+(pick?.95:hatch?-1.51:-.97),top=a.cabin-(sports?9.71:hatch?5.7:7.97);
    double glassW=w-1.09;
    p({0,0,4.05},l-3.21,w-5.81,3.21,LINK,1.94);
    shape({rect({0,0,h-3.42},l-1,w-5.04,1.86),rect({-.11,0,h-1.97},l,w,1.68),
           rect({-.14,0,h-.37},l-.56,w-.49,1.69),rect({-.49,0,h},l-2.2,w-1.12,1.38)},HULL,false,.38);
    // Deliberate split at the front and rear pillars gives the glass its rake.
    shape({rect({x,0,h-.07},a.cabin,glassW,1.58),
           rect({xx,0,a.roof-.56},top,w-3.86,1.53)},WINDOW);
    box({xx,0,a.roof-.23},top+.28,w-3.36,.89,off?TARP:HULL,1.34,.24);
    for(double s:sides){
        double side=s*(w*.5-.64);
        for(double e:sides){
            V start={x+(a.cabin*.5-.89)*e,side-s*.71,h};
            V end={xx+(top*.5-.85)*e,s*(w*.5-2.33),a.roof-.43};
            bar(start,end,suv?.57:.42,HULL);
        }
        for(int j=1;j<a.doors;j++){
            double t=j/(double)a.doors-.5;
            bar({x+t*a.cabin,side,h},{xx+t*top,s*(w*.5-1.79),a.roof-.34},.41,style==5?RUBBER:HULL);
        }
        for(double pos:{a.nose,a.rear}){
            wheel(pos,side-s*.59,r,2.51,false);
            ring({pos,side+s*.34,r+.19},X,Z,r+.29,.28,HULL,10,.05,TAU*.5-.05);
        }
        double sill=a.nose-a.rear-2*r-1.92;
        p({(a.nose+a.rear)/2,s*(w*.5-1.46),h-3.19},sill,2.41,h-3.54,HULL,.49);
        slab({0,side+s*.66,h-1.52},l-3,.14,.27,style==2?IVORY:STEEL);
        for(int j=0;j<a.doors;j++){
            double at=x+a.cabin*((j+.3)/a.doors-.5);
            slab({at,side+.54*s,h-.71},1.47,.19,.27,EDGE);
        }
        p({x+a.cabin*.37,side+s*1.13,h+.92},1.67,1.72,.93,HULL);
        p({front-.48,s*(w*.5-2.6),h-1.23},.74,3.81,1.11,LIGHT);
        p({-front+.3,s*(w*.5-2.3),h-1.26},.61,2.74,1.29,RED);
        if(off) {
            line({{-13,side,h},{-9,side,14},{0,side,15},{3,side,h}},.37,LINK);
            slab({2,s*(w*.5-.11),6.11},13,1.64,.47,STEEL);
        }
        if(suv)line({{xx-9,s*5.16,a.roof},{xx-8,s*5.16,a.roof+1.09},{xx+8,s*5.16,a.roof+1.09},{xx+9,s*5.16,a.roof}},.21,LINK);
        if(pick){
            double b=x-a.cabin*.5,span=b+front-1.61;
            slab({b-.5*span,side,h+.92},span,1.21,2.68,HULL);
            slab({b-.5*span,side,h+2.34},span,1.29,.27,EDGE);
            if(style==12)slab({b-.5*span,side*.43,h+1.38},span-1.29,w*.43,1.71,TARP);
            else for(int j=0;j<3;j++)slab({b-.5*span,s*(j*2.11+1.21),h+.17},span-.29,.81,.27,HUB);
        }
    }
    for(double t:sides)p({t*(front-.17),0,h-3.11},1.34,w-.73,1.13,off||suv?LINK:EDGE,.43);
    radiator({front-.01,0,h-1.74},w*.38,2.21);
    slab({-front-.31,0,h-1.76},.21,3.4,1.47,IVORY);
    if(pick)slab({-front+.98,0,h+.77},1.16,w-1.74,3.2,HULL);
    if(style==1||style==10||style==11) {
        p({xx,0,a.roof+.24},3.51,6.34,.47,LINK);
        p({xx,0,a.roof+1.19},2.14,5.9,1.71,style==1?AMBER:IVORY,.52);
        for(int i=-3;i<=3;i++)slab({xx+1.12,i*.67,a.roof+1.18},.14,.33,.62,LINK);
    }
    if(style==2){
        stripLight({xx,0,a.roof+.37});
        slab({0,0,a.roof+.23},8.11,10.14,.28,IVORY);
        for(double s:sides){slab({-2,s*w*.5,5.41},15,.28,3.81,IVORY);button({xx,4.46*s,a.roof+.34},.63,.23,HUB);}
    }
    if(style==5) {
        for(double s:sides)slab({xx,s*4,a.roof+.21},top-3,1,.18,STEEL);
        slab({xx,0,a.roof+.24},9,8,.25,WINDOW);
    }
    if(sports){
        for(double s:sides) {
            slab({13,s*2.26,h+.11},10.58,1.72,.18,IVORY);
            slab({xx,s*2.26,a.roof+.26},top-1.8,1.72,.14,IVORY);
            slab({-17,s*4.41,h+.66},1.51,.37,1.91,HUB);
        }
        slab({-17,0,h+1.72},3.71,w-.89,.49,HULL);
    }
    if(off||style==8) {
        tube({-front+1,0,9.93},{-front-2.19,0,9.93},3.99,RUBBER,20);
        tube({-front-2.12,0,9.93},{-front-2.4,0,9.93},2.36,HUB,16);
    }
    if(style==9)for(double t:sides)slab({xx+t*6.71,0,a.roof+.85},.43,11,.56,HUB);
}
inline void coach(int style){
    bool school=style==0,doubledeck=style==1,cable=style==2,rv=style==3;
    double l=school?61:doubledeck?55:cable?49:51,w=cable?15.3:doubledeck?17.6:19.2;
    double h=doubledeck?25.7:cable?22.4:school?18.7:20.49;
    double body=l-(school?10:1.15),cx=school?-4.84:0;
    vanFrame(l,w,cable?2.61:3.54);
    p({cx,0,h*.5+2.83},body,w,h-5.67,HULL,1.27,.38);
    p({cx,0,h-.04},body+.16,w+.28,1.14,school?HULL:cable?CANVAS:IVORY,1.48,.33);
    int rows=doubledeck?2:1,windows=school?9:doubledeck?8:cable?7:5;
    for(double s:sides){
        double side=s*w*.5;
        for(int row=0;row<rows;++row){
            double z=h-4.29-row*8.56;
            double stride=(body-3)/windows;
            for(int j=0;j<windows;j++){
                double x=cx+stride*(j+.5-windows*.5);
                if(rv&&(j==1||j==3))continue;
                p({x,side,z},stride-.29,.41,5.65,LINK,.18,.07);
                slab({x,side+s*.23,z},stride-.71,.18,5.05,WINDOW);
                if(cable||school)slab({x,side+s*.38,z+1.17},stride-.55,.11,.17,HUB);
            }
            slab({cx,side+s*.21,z-3.48},body-.94,.28,.29,school?RUBBER:IVORY);
        }
        if(cable){
            p({0,side,7.88},l-11,1.02,6.77,CANVAS);
            for(int i=0;i<7;i++)slab({-16.+i*5.3,side+s*.53,7.51},.27,.16,5,BRONZE);
        } else {
            slab({cx,side+s*.15,9.17},body-.95,.41,.74,school?LINK:IVORY);
            if(rv)slab({-4,side+s*.19,8.3},body-9,.38,1.23,BRONZE);
        }
        for(double e:sides) {
            double x=cx+e*(body*.5-.38);
            p({x,s*w*.222,h-4.51},1.15,w*.415,5.48,WINDOW);
            if(doubledeck)p({x,s*w*.222,h-13.19},1.15,w*.415,5.79,WINDOW);
            slab({x+.56*e,s*w*.39,h-1.35},.36,1.16,.57,e>0?AMBER:RED);
            slab({x+.49*e,s*w*.383,7.71},.36,1.55,.77,e>0?LIGHT:RED);
        }
    }
    if(school){
        p({l*.5-5.1,0,9.11},10.24,w-2.23,5.6,HULL,1.73,.44);
        radiator({l*.5+.21,0,9.17},9.45,4.28);lampPair({l*.5-.47,0,9.61},6.4);
        p({cx+body*.5,0,h-1.52},1.34,8.67,1.68,LINK);
    }
    if(cable){
        p({0,0,h+.73},l*.6,w*.57,1.58,HUB);
        for(double s:sides)line({{-11,s*3.21,h+1.52},{-2,s*3.21,h+7.67},{10,s*3.21,h+1.6}},.19,LINK);
        bar({-2,-4.16,h+7.67},{-2,4.16,h+7.67},.31,HUB);
    }else for(double t:sides){
        p({cx+t*l*.18,0,h+.68},rv?10:7.21,7.8,.95,IVORY);
        grate({cx+t*l*.18,0,h+1.21},rv?9.17:6.54,6.82,6);
    }
    if(rv)for(double s:sides)slab({0,s*w*.456,h-.04},l*.91,1.28,.91,TARP);
    if(doubledeck)p({l*.5-.1,0,16.24},.87,11.61,2.08,LINK);
}
inline void utility(int style){
    bool medic=style==0,fire=style==1,propaganda=style==2,load=style==4;
    double l=fire?62.6:medic?55:52,w=fire?22.14:19.84,roof=fire?21.61:19.24;
    int n=fire||load?3:2;
    vanFrame(l,w,3.8,n);
    double nose=l*.5-7.45;
    cabFront(nose,0,w-.74,7.15,roof,HULL);
    double len=l-16.6,cx=-7.63;
    if(medic||fire) {
        double h=medic?21.22:18.51;
        p({cx,0,(h+7.81)*.5},len,w,h-7.81,HULL,1.07,.37);
        p({cx,0,h},len,w+.05,.74,IVORY,.77);
        stripLight({nose,0,roof+.68});
        for(double s:sides){
            if(medic){
                V cross={cx,s*w*.50,15.84};
                slab({cx,s*(w*.5+.17),10.91},len-.96,.41,1,RED);
                slab(cross,7.19,.41,2.16,RED);slab(cross,2.16,.46,7.19,RED);
                slab({-l*.5+.14,s*4.53,16.44},.41,6.64,4.37,WINDOW);
            } else {
                for(int j=0;j<4;++j){
                    V a={cx+10.27*(j-1.5),s*w*.50,13.34};
                    p(a,9.78,.67,8.17,STEEL);
                    for(int k=0;k<7;++k)slab(a+Y*(s*.38)+Z*(k-3),9.51,.18,.18,HUB);
                }
                tube({cx-len*.42,s*6.64,h+1.08},{cx+len*.42,s*6.64,h+1.08},1.4,LINK,12);
            }
        }
        if(fire) {
            for(double s:sides)slab({-2,s*3.86,h+2.35},54,.81,1.82,STEEL);
            for(int j=0;j<17;j++)slab({-27.+3.09*j,0,h+2.44},.51,7.72,.49,EDGE);
            p({-15,0,h+1.31},11.01,10.3,2.28,RED);
        } else {
            slab({cx,0,h+.46},10,3.21,.25,RED);
            slab({cx,0,h+.47},3.21,10,.26,RED);
        }
        return;
    }
    p({cx,0,9.27},len,w,1.41,PANEL);
    for(double s:sides){
        p({cx,s*w*.48,11.71},len,1.13,4.74,HULL);
        for(int j=0;j<5;j++)slab({cx+len*(j*.22-.44),s*w*.51,11.56},.98,.39,4.84,HUB);
        slab({cx,5.44*s,10},len-1,2,.24,HUB);
        if(load) {
            boxSide({cx-8,s*4.24,13.76},14.01,7.4,7.23,TARP);
            boxSide({cx+6.57,s*4.24,12.56},13.76,7.62,5.11,CANVAS);
            for(double t:sides)tube({cx+1,s*3.74+1.39*t,16.66},{cx+13.32,s*3.74+1.39*t,16.66},1.27,HUB,12);
        }
        if(propaganda){
            if(s<0)p({cx,0,15.42},len-4,w-4,11.01,IVORY);
            for(int i=0;i<3;i++){
                V c={cx+8.67*(i-1),s*3.2,23.16};
                tube(c,c+Y*(s*5.92),1.03,HUB,16,3.88);
                tube(c+Y*(s*5.82),c+Y*(s*6.09),3.87,GRILLE,16);
                tube(c+Y*(s*5.91),c+Y*(s*6.38),1.43,STEEL,16);
            }
            slab({cx,s*(w*.5-1.9),16.41},21.47,.38,4.41,RED);
        }
    }
    slab({-l*.5+.81,0,11.54},1.17,w,4.58,HULL);
}
inline void excavator(){
    for(double s:sides)belts(0,36,s*8,5.03,6);
    p({0,0,7.89},36,20.84,3.22,LINK);
    crown(9.48);
    shield({-4,0,12.88},29.57,21.61,6.67,HULL);
    p({.53,-5.47,19.52},13.86,9.97,11.07,WINDOW,1.11,.46);
    p({.53,-5.47,25.17},14.01,10.17,1.26,HULL);
    for(double s:sides)for(double t:sides)slab({.53+6.2*s,-5.47+t*4.41,19.57},1.08,1.07,10.89,HULL);
    grate({-12,0,16.46},6.71,15.11,7);
    V a={6,4,13},b={17,4,29},c={29,4,19},d={24,4,7};
    for(auto pair:vector<pair<V,V>>{{a,b},{b,c},{c,d}}){
        V u=(pair.second-pair.first).unit();
        box((pair.first+pair.second)*.5,(pair.second-pair.first).len(),3.52,3.67,HULL,.63,.23,u,Y);
        tube(pair.first-Y*2.12,pair.first+Y*2.12,1.61,HUB,14);
        bar(pair.first+Y*2.19,pair.second+Y*2.19,.41,STEEL);
    }
    p(d,7.76,11,5.09,LINK,1.86,.32);
    for(int i=-2;i<=2;i++)slab(d+V{-3.,i*2.,-2.41},4.21,1.2,1.37,STEEL);
}
inline void dolly(){
    vanFrame(24,10.7,2.28);
    button({-4,0,6.12},3.48,1.92,LINK);
    p({2,0,8.22},18,4.11,2.64,HUB);
    double z=14;
    for(double s:sides)bar({-4,-1.1,8},{1,s*2,z},.29,LINK);
    p({1,0,z+.73},10.28,5.41,5.66,HULL,.63);
    tube({6,0,z+.73},{12.81,0,z+.73},1.67,LINK,14,2.47);
    tube({12.76,0,z+.73},{13.01,0,z+.73},2.16,WINDOW,16);
    for(double s:sides)tube({.44+2.11*s,-1.58,z+4.16},{.44+2.11*s,1.58,z+4.16},2.19,HUB,18);
}
