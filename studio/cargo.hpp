#pragma once
// Runtime-only ore. Use the truck's normal draw, shadow and picking passes.
// Each fragment records the bed centre, floor and a gem threshold in its pivot.
static void appendCargo(bool chrono){
    const double x=chrono?-8.6:-7.3,z=chrono?17.4:14.6;
    const double dx=chrono?14.3:13.5,dy=chrono?8.5:8.6;
    const int previous=m.part;
    const V joint=m.joint;
    m.part=89;
    unsigned seed=3729;
    auto jitter=[&](){seed=1664525u*seed+1013904223u;return (seed>>16)/65536.;};
    m.joint={x,z,.5};
    // The underlying mound keeps the load solid between the loose stones.
    shape({rect({x,0,z},2*dx,2*dy,1.1),
           rect({x,0,z+5.4},2*dx,2*dy,1.3),
           rect({x,0,z+8.0},1.34*dx,1.26*dy,1.8)},201);
    for(int j=-2;j<=2;j++)for(int i=-4;i<=4;i++){
        const double a=i*.25,b=j*.5,phase=jitter()*TAU;
        V p={x+dx*a*.86+(jitter()-.5)*1.58,dy*b*.78+(jitter()-.5)*1.45,
             z+5.4+3.3*(1-a*a*.55-b*b*.45)+jitter()*1.36};
        m.joint={x,z,.01+.98*jitter()};
        Ring bottom,rim,top;
        double radius=1.96+jitter()*.93;
        for(int k=0;k<5;k++){
            double ang=phase+k*TAU/5;
            V ray={radius*cos(ang),radius*sin(ang),0};
            bottom.push_back(p+ray*.72-Z*2.9);
            rim.push_back(p+ray+Z*(jitter()-.5));
            top.push_back(p+ray*(.38+.36*jitter())+Z*(1.16+jitter()));
        }
        shape({bottom,rim,top},jitter()<.38?203:202);
    }
    m.joint=joint;m.part=previous;
}
