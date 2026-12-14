// The large shapes are built on the chassis before export. Each rotating group
// inherits its original pivot and all accents remain separate editable solids.
#pragma once
namespace fleetArt {
using namespace structures;
using accent::Lens;
using accent::Velvet;
using accent::Gilt;
inline void arcPod(V p,double r,double h,int glass,int band){
    column(p,r,h*.69,SHADE,-1,12);
    column(p+Z*(.22*h),r*1.02,h*.61,glass,-1,16);
    for(double f:{.16,.77})column(p+Z*(h*f),r*1.12,h*.09,band,-1,16);
    column(p+Z*(h*.85),r,h*.15,STEEL,.64*r,16);
}
inline void foldedBoom(double x,double z,double l,int color){
    for(double k:sides){
        V p={x,2.3*k,z},q=p+V{l,0,4.};
        beam(p,q,1.97,3.1,color);
        beam(p+Z*3.4,q+Z*3.4,1.02,.98,color);
        for(int j=0;j<6;j++){
            V a=p+(q-p)*(j/6.);
            pipe(a+Z*(3.4*(j%2)),a+(q-p)*(1./6.)+Z*(3.4*(1-j%2)),.35,IVORY);
        }
        pipe(p,p+Y*(1.41*k),2.27,GRILLE,12);
        pipe(p+Y*(1.36*k),p+Y*(1.65*k),1.2,STEEL,12);
    }
}
// Broad swept shoulders and an inset white stripe on the Allied fleet.
inline void wing(double length,double y,double z,double x){
    for(double k:sides){
        V p={x,k*y,z};
        shape({rect(p-X*(length*.5),4.3,1.83,.61,Y,Z),
               rect(p-X*(length*.31)+Y*k+Z*2.,6.62,4.18,1.22,Y,Z),
               rect(p+X*(length*.17)+Z,6.03,4.26,1.1,Y,Z),
               rect(p+X*(length*.50)-Z*2.1-Y*k,3.67,2.02,.51,Y,Z)},TEAM);
        beam(p-X*(length*.31)+Y*(1.71*k)+Z*4.,p+X*(length*.17)+Y*(.71*k)+Z*3.,1.46,.48,IVORY);
        beam(p+X*(length*.17)+Y*(.71*k)+Z*3.,p+X*(length*.50)-Y*(.41*k)-Z,1.46,.48,IVORY);
        panel(p+X*(length*.50)-Z*1.64-Y*k,.62,2.21,.95,LIGHT);
    }
}
inline void fleet(unsigned slot){
    switch(slot){
    case 100: // Grizzly
        wing(44.,12.,9.12,-2.7);
        {Part rotating(1);
            for(double k:sides){
                beam({-9.,k*8.,13.},{4.,k*7.2,14.},2.04,3.,TEAM);
                beam({-8.,k*8.,14.61},{4.,k*7.2,15.61},1.97,.42,IVORY);
            }
            strip({-10.,0.,13.},5.83,13.37,4.44,HULL,1.38);
            grate({-10.,0.,15.32},3.5,10.,4);
        }
        break;
    case 109: // IFV
        for(double k:sides){
            beam({12.,k*7.6,16.},{24.,k*6.,8.},2.32,1.44,TEAM);
            strip({23.4,k*6.,8.94},1.64,2.,1.19,LIGHT);
            beam({-12.,k*8.,18.},{-4.,k*8.,18.},2.8,2.,IVORY);
            pipe({-14.,k*7.,11.},{-11.,k*7.,22.},1.22,SHADE);
            pipe({-11.,k*7.,21.},{-11.,k*7.,23.},1.33,STEEL);
        }
        break;
    case 104: // Battle Fortress
        for(double k:sides){
            strip({-5.,k*17.,25.3},37.,4.,7.21,TEAM,1.5);
            strip({-5.,k*17.,29.},37.2,4.33,1.,IVORY);
            for(int j=0;j<4;j++){
                V p={-19.+j*9.2,k*16.4,30.};
                strip(p,6.72,4.66,4.81,HULL,1.04);
                panel(p+Y*(2.35*k),4.78,.51,1.37,WINDOW);
            }
            for(int j=0;j<3;j++)beam({-19.+j*14.,k*26.,12.},{-15.+j*14.,k*22.,22.},3.17,3.,TEAM,Y);
        }
        break;
    case 107:case 108: // Chrono Miner, empty and loaded
        for(double k:sides){
            V p={-6.,k*13.,8.5};
            arcPod(p,3.37,18.,ArcGlass,IVORY);
            beam({-27.,k*12.5,25.},{-10.,k*13.7,24.},2.,2.04,IVORY);
            beam({7.,k*9.,24.},{21.,k*7.,20.5},2.59,1.73,TEAM);
        }
        strip({17.,0.,24.8},5.5,18.4,1.31,TEAM);
        break;
    case 102:
        foldedBoom(-24.,21.4,34.,AMBER);
        for(double k:sides){
            strip({0.,k*11.,20.},19.,4.34,8.,TEAM,1.);
            grate({0.,k*11.,24.},16.,3.38,8);
            arcPod({-18.,k*8.,11.},3.4,10.,SIGNAL,IVORY);
        }
        strip({33.,0.,19.27},8.,25.66,1.43,IVORY);
        break;
    case 114:
        wing(36.,12.,8.76,3.);
        {Part rotating(1);
            column({1.,0.,24.},4.41,1.9,Gilt,3.57,6);
            column({1.,0.,25.7},3.84,5.,ArcGlass,2.92,6);
            column({1.,0.,30.62},2.92,4.45,SIGNAL,.19,6);
        }
        break;
    case 130:
        for(double k:sides){
            pipe({-16.,k*12.43,10.},{7.,k*12.43,10.},2.09,CANVAS,12);
            for(double x:{-14.,-4.,4.})pipe({x,k*12.43,10.},{x+.94,k*12.43,10.},2.25,TARP,10);
            beam({6.,k*12.43,10.},{20.,k*8.,6.},5.,3.6,CANVAS);
        }
        break;
    }
}
// Riveted slab skirts are deliberately broken into broad masses at map scale.
inline void skirt(double x,double y,double z,int count,double width){
    for(double k:sides)for(int j=0;j<count;j++){
        V p={x+(j-(count-1)*.5)*width,k*y,z};
        double l=width-.52;
        shape({rect(p-Z*3.25,l-1.44,2.78,.48),rect(p+Z*1.4,l,4.36,.89),
               rect(p+Z*3.5,l-1.47,3.66,.65)},j==0?SHADE:TEAM);
        for(double s:sides)pipe(p+X*(.28*l*s)+Y*(k*1.92)+Z,p+X*(.28*l*s)+Y*(k*2.45)+Z,.43,STEEL,6);
    }
}
inline void forge(unsigned slot){
    switch(slot){
    case 91: // Rhino
        skirt(1.,15.67,8.89,4,10.32);
        {Part rotating(1);
            shape({rect({-2.,0.,12.6},22.,20.,3.74),rect({-3.,0.,17.39},17.,16.,3.11)},HULL);
            strip({-9.,0.,17.11},6.,16.35,2.31,TEAM);
            for(double k:sides)beam({-9.,k*9.,16.},{5.,k*8.,14.},3.44,3.55,TEAM);
            column({-2.,-3.7,17.37},2.42,.95,STEEL);
        }
        beam({12.,0.,11.},{25.,0.,6.},5.1,1.53,TEAM);
        break;
    case 95:
        for(double k:sides){
            strip({-10.,k*10.,12.},20.,4.86,7.42,TEAM,.88);
            pipe({-9.,k*12.,13.},{-9.,k*14.7,13.},4.35,RUBBER,16);
            pipe({-9.,k*14.,13.},{-9.,k*15.,13.},2.58,STEEL,12);
            pipe({-9.,k*15.,13.},{-9.,k*15.53,13.},1.24,TEAM,10);
        }
        break;
    case 90:
        skirt(-3.,18.57,11.3,5,11.73);
        for(double k:sides){
            beam({27.,k*6.7,12.},{37.,k*10.,3.72},13.02,1.84,STEEL);
            beam({27.,k*6.7,13.},{37.,k*10.,4.75},3.38,.53,GRILLE);
            pipe({-32.,k*15.,17.},{-17.,k*15.,17.},3.18,GRILLE,12);
            for(double x:{-30.,-24.,-20.})pipe({x,k*15.,17.},{x+1.44,k*15.,17.},3.3,TEAM,12);
        }
        strip({23.4,0.,13.46},11.4,16.,1.6,SHADE,1.4);
        // A raised crest on the sloping front plate.
        starBadge({23.4,0.,14.37},5.17,Y,X,Gilt);
        break;
    case 93:case 94:
        for(double k:sides){
            strip({-12.,k*11.8,19.99},36.,2.8,2.53,TEAM);
            for(int j=0;j<4;j++)beam({-28.+j*8.,k*12.,9.},{-23.+j*8.,k*12.2,20.3},2.14,1.8,SHADE,Y);
            pipe({1.,k*9.,12.},{1.,k*9.,24.},1.88,GRILLE,10);
            pipe({1.,k*9.,22.},{1.,k*9.,24.4},2.,STEEL,10);
        }
        break;
    case 92:
        foldedBoom(-19.,20.2,34.,TEAM);
        for(double k:sides){
            for(int j=0;j<3;j++)strip({-8.+j*9.,k*11.,14.},2.56,3.1,10.,SHADE);
            beam({17.,k*11.6,10.},{21.,k*11.6,18.},3.61,3.27,TEAM,Y);
            strip({24.,k*11.,18.},9.,2.31,2.34,TEAM);
        }
        break;
    case 96:
        skirt(1.,12.6,8.51,3,12.31);
        {Part rotating(1);
            for(double k:sides){
                V a={0.,k*6.04,20.6};
                oval(a+Z*3.65,{3.18,3.18,3.35},ArcGlass);
                rim(a+Z*3.21,3.27,.43,STEEL);
                column(a,3.15,1.34,TEAM);
            }
        }
        break;
    case 99:
        strip({24.,0.,15.6},12.6,19.9,1.76,TEAM,.84);
        for(double k:sides){
            strip({-9.,k*8.4,8.9},39.,3.01,2.69,TEAM);
            for(int j=0;j<3;j++)strip({-25.+15.*j,k*8.4,9.1},2.47,3.24,2.91,IVORY);
            pipe({17.,k*8.46,8.},{17.,k*8.46,21.},1.06,SHADE);
        }
        break;
    }
}
// A curved carapace drops to a point at the nose and rises behind the cabin.
inline void shell(double x,double y,double z,double length,double rise){
    for(double k:sides){
        auto point=[&](double t,double offset,double h){return V{x+t*length,(y+offset)*k,z+h*rise};};
        shape({rect(point(-.51,-1.,1.),2.67,1.61,.45,Y,Z),
               rect(point(-.34,0.,.48),6.86,7.1,2.06,Y,Z),
               rect(point(-.13,1.,.25),7.54,7.6,2.35,Y,Z),
               rect(point(.23,1.1,.13),6.74,6.82,2.23,Y,Z),
               rect(point(.47,-.5,-.14),4.42,3.72,1.14,Y,Z),
               rect(point(.52,-2.,-.32),1.67,1.48,.48,Y,Z)},Velvet,true);
        vector<V> ridge={point(-.51,-1.,1.)+Z*.74,point(-.34,0.,.48)+Z*3.51,
            point(-.13,1.,.25)+Z*3.73,point(.23,1.1,.13)+Z*3.36,
            point(.47,-.5,-.14)+Z*1.79,point(.52,-2.,-.32)+Z*.57};
        for(int j=1;j<6;j++)beam(ridge[j-1],ridge[j],j==1?1.17:1.81,.86,Gilt);
        for(int j=1;j<=3;j++){
            V a=ridge[j];
            beam(a-Y*(k*2.44),a+Y*(k*2.44),2.1,.61,TEAM);
            beam(a+Y*(k*2.42),a+V{2.,k*3.81,-4.4},1.75,.58,TEAM,X);
        }
        oval(ridge[3]+Z*.37,{2.48,1.32,1.52},Lens,10);
    }
}
inline void cult(unsigned slot){
    switch(slot){
    case 101:
        shell(.5,11.3,8.,51.,7.);
        {Part rotating(1);
            oval({-3.,0.,13.14},{9.4,7.44,4.2},TEAM);
            oval({-5.,0.,16.21},{5.84,4.15,1.72},Velvet);
            oval({-5.,0.,17.45},{2.37,1.7,1.18},Lens,8);
        }
        break;
    case 112:
        shell(.5,11.41,7.97,43.,12.73);
        for(double k:sides){
            V p={-12.,k*6.39,13.};
            for(int j=0;j<3;j++){
                V a=p+X*(3.53*j);
                pipe(a,a+V{-4.,k*2.,8.-j*1.71},1.97,Gilt,9,.34);
            }
        }
        break;
    case 113:
        shell(0.,16.6,8.4,56.,10.);
        for(double k:sides){
            V a={18.,k*6.5,9.};
            beam(a-X*6.+Z*1.5,a+X*8.-Z*2.,5.42,2.12,Velvet);
            beam(a-X*6.+Z*2.55,a+X*8.-Z,1.52,.73,Gilt);
        }
        rim({-2.,0.,14.5},11.7,.78,Gilt,24);
        for(int j=0;j<6;j++){
            V p={-2.,0.,12.},u=radial((j+.5)*TAU/6);
            rail({p+u*12.,p+u*10.+Z*6.,p+u*6.+Z*10.,p+u*3.+Z*11.},.57,Gilt);
        }
        oval({-2.,0.,23.53},{4.33,4.33,3.91},Lens);
        rim({-2.,0.,23.42},4.45,.56,TEAM);
        break;
    case 105:case 106:
        shell(-1.,16.5,8.47,65.7,6.57);
        for(double k:sides)arcPod({-20.,k*6.,10.},5.48,15.14,Serum,Gilt);
        break;
    case 103:
        for(double x:{-22.,22.})shell(x,12.76,8.,41.,10.);
        for(double k:sides){
            arcPod({-24.,k*7.,9.},3.78,16.34,Lens,Gilt);
            for(double x:{-18.,-11.,-4.})
                rail({{x,k*10.,9.},{x,k*9.,20.},{x,k*5.,25.},{x,0.,26.}},.87,Gilt);
        }
        oval({28.,0.,12.},{7.8,5.6,3.81},Lens);
        break;
    case 151:
        oval({0.,0.,11.},{7.,7.,4.18},Lens,16);
        {Part disk(30);
            rim({0.,0.,6.6},24.1,.91,Gilt,32);
            for(int j=0;j<12;j++){
                V u=radial(TAU*j/12);
                V a=u*21.93+Z*6.81;
                pipe(a-Z*2.,a+Z*2.,1.92,Velvet,10,1.62);
                oval(a+Z*1.98,{1.33,1.33,1.64},Lens,8);
                pipe(a-Z*1.84,a-Z*5.22,1.66,Gilt,9,.22);
            }
        }
        break;
    case 111:
        oval({-6.,0.,17.},{7.5,7.5,7.57},Serum,16);
        rim({-6.,0.,17.},7.55,.86,Gilt,20);
        for(double k:sides){
            beam({-14.,k*9.,9.},{-9.,k*8.,17.},2.24,3.21,Velvet);
            pipe({-9.,k*8.,17.},{-12.,k*9.,23.},1.53,Gilt,8,.22);
        }
        break;
    }
}
inline void detail(unsigned slot){
    Part chassis(0);
    if(slot>=90&&slot<100)forge(slot);
    else if(slot==101||slot==103||slot==105||slot==106||slot==111||
            slot==112||slot==113||slot==151)cult(slot);
    else fleet(slot);
}
} // namespace fleetArt
