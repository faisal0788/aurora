#pragma once
// The rolling shutter and warning lamps belong to the runtime. Keep them
// on the same draw call, construction stage and shadow pass as their hall.
static void appendWorkshop(int slot){
    const int saved=m.part;
    const V pivot=m.joint;
    const bool allied=slot==301, soviet=slot==324;
    const double x=allied?25.64:soviet?20.93:19.77;
    const double y=allied?-.75:0.;
    const double bottom=allied?3.75:soviet?3.82:3.55;
    const double span=allied?20.66:soviet?20.14:18.97;
    const double h=allied?10.28:soviet?11.7:10.87;
    m.part=74;
    for(int j=0;j<9;j++){
        const double z=bottom+(j+.5)*h/9;
        m.joint={x,y,bottom+h};
        box({x,y,z},.48,span,h/9-.054,j==1?10:(allied?44:soviet?42:129),.045,.057);
        box({x+.222,y,z+.38*h/9},.155,span-.12,.114,49,.017,0.);
        if(j==5)for(int i=-2;i<=2;i++)
            box({x+.25,y+i*span*.18,z},.193,span*.136,h*.075,126,.026,.036);
    }
    m.part=75;
    for(int side:{-1,1}){
        m.joint={x,y,bottom+h};
        box({x+.22,y+side*span*.529,bottom+h+.58},.88,1.084,.77,15,.087,.12);
    }
    // Dual travelling inspection heads slide along the outside of the
    // lintel. A fixed carriage keeps the doorway clear at full travel.
    m.part=63;
    m.joint={x,y,bottom+h};
    box({x+.62,y,bottom+h+.97},.69,span,.66,49,.09,.04);
    box({x+.97,y,bottom+h+.96},.13,span,.18,46,.01,0.);
    for(int side:{-1,1}){
        m.part=95;
        double p=y+side*span*.396;
        m.joint={x,p,bottom+h+.97};
        box({x+1.17,p,bottom+h+.97},1.18,2.36,1.62,46,.19,.14);
        box({x+1.72,p,bottom+h+1.28},.27,2.19,.37,10,.06,.03);
        box({x+1.49,p,bottom+h+.02},.76,1.21,.73,49,.12,.08);
        box({x+1.83,p,bottom+h+.02},.24,.94,.47,15,.05,.07);
    }
    m.part=saved;m.joint=pivot;
}
