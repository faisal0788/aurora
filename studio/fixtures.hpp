#pragma once
// Moving fittings on named models. Keep the editable mesh in bind pose.
// Each leg folds as one rigid assembly around a socket in the fuselage.
inline void appendGear(int slot){
    using namespace fleet;
    double size=slot==172?.79:1.;
    for(int n=-1;n<=1;n++){
        V pin={(n?-5.25:14.)*size,n*5.31*size,6.42};
        Joint leg(90,pin);
        V hub=pin+V{n?-.94:.35,0,-5.43};
        tube(pin,hub+(pin-hub)*.38,.44,12,8);
        tube(hub+(pin-hub)*.49,hub,.28,46,8);
        V end=pin+V{n?-2.21:-1.66,0,-.32};
        tube(end,hub+(pin-hub)*.26,.22,46,7);
        Joint wheels(96,pin);
        tube(hub-Y*.43,hub+Y*.43,.99,49,12);
        tube(hub-Y*.46,hub+Y*.46,.55,46,10);
        tube(hub-Y*.48,hub+Y*.48,.23,49,8);
    }
}
// Work lamps, festoon cable and an actual travelling hoist at the mill.
// Part 91 stores displacement along the insulated cable in the x pivot.
inline void appendHoist(bool allied){
    using namespace fleet;
    double x=allied?15.55:13.1,y=allied?5.1:.85,h=allied?17.7:16.1;
    V boom={x,y,h};
    {
        Joint fixed(63,{x,y,3});
        for(int side:{-1,1}){
            V top=boom+Y*(side*5.1);
            tube({x,top.y,3.3},top,.41,46,8);
            tube(top-Z*3,top-Y*(side*2.5),.23,49,7);
            slab(top,.94,.87,.68,15);
        }
        slab(boom,1.12,10.55,.69,49);
        slab(boom+X*.56,.18,10.55,.35,10);
    }
    for(int j=0;j<12;j++){
        double u=j/12.,v=(j+1)/12.;
        auto wire=[&](double a){return boom+V{.53,(a-.5)*10,1.-2.2*sin(a*3.14159265)};};
        Joint cable(91,{u,0,h});
        tube(wire(u),wire(v),.123,49,6);
    }
    Joint carrier(92,boom);
    slab(boom-Z*.98,1.44,2.4,1.37,46);
    tube(boom-Z*1.48,boom-Z*4.63,.16,49,6);
    slab(boom-Z*4.65,1.31,2.22,1.08,10);
}

// Stowed below the chassis. The common pivot encodes a jack socket.
inline void appendStands(){
    using namespace fleet;
    for(int end:{-1,1})for(int side:{-1,1}){
        V base={end*16.,side*9.,5.0};
        {
            Joint beam(93,base);
            slab(base,3.47,10.4,2.14,46);
            slab(base+X*(end*1.77),.18,10.3,.84,10);
            for(int n=-3;n<=3;n++)slab(base+V{0,n*1.41,1.11},3.14,.64,.17,n%2?49:10);
        }
        Joint piston(94,base);
        tube(base+Z*3.16,base-Z*1.94,1.12,49,10);
        tube(base+Z*4.36,base+Z*.64,1.72,10,10);
        tube(base+Z*4.54,base+Z*4.31,1.81,46,10);
        slab(base-Z*2.08,5.48,5.18,.73,46);
        slab(base-Z*1.59,4.21,4.02,.37,10);
    }
}
