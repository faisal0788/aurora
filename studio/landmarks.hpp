// Distinct silhouettes for the two 3x3 landmarks. Coordinates are local to
// the foundation. The turntable mesh and the game use the same moving groups.
#pragma once
constexpr int StormSilver=155;
inline void collector(V p,double r,int steps){
    // Lathed collector with broad specular facets and recessed polar seams.
    vector<Ring> skin;
    for(int j=-9;j<=9;j++){
        double a=j*1.47/9.;
        Ring ring;
        for(int k=0;k<steps;k++)
            ring.push_back(p+(radial(TAU*k/steps)*cos(a)+Z*sin(a))*r);
        skin.push_back(ring);
    }
    size_t first=m.v.size();
    shape(skin,StormSilver,true);
    // Give the polished shell one continuous reflection across latitude rings.
    for(size_t i=first;i<m.v.size();i++){
        auto &q=m.v[i];
        V n=(V{q.x,q.y,q.z}-p).unit();
        q.nx=n.x;q.ny=n.y;q.nz=n.z;
    }
    column(p+Z*(r*.708),r*.712,r*.084,SEAL,r*.64,steps);
    column(p+Z*(r*.739),r*.691,r*.096,Nickel,r*.56,steps);
    column(p+Z*(r*.925),r*.404,r*.08,Slate,r*.347,steps);
    column(p+Z*(r*.994),r*.282,r*.051,Nickel,r*.24,steps);
    column(p+Z*(r*1.045),r*.139,r*.015,ArcGlass,-1,12);
}
// Solid curved yokes have depth and cast their own shadows at low tilt.
inline void collectorBand(V origin,V axis,double r,double w,double lo,double hi,int mat){
    V side=Z.cross(axis);
    vector<Ring> strip;
    for(int j=0;j<=22;j++){
        double a=lo+(hi-lo)*j/22;
        V n=axis*cos(a)+Z*sin(a),q=origin+n*r;
        strip.push_back({q-side*w,q+side*w,q+side*w+n*(.44*w),q-side*w+n*(.44*w)});
    }
    shape(strip,mat,true);
}
inline void weatherControl(){
    {
        Part slab(Floor);
        column({},30.6,1.45,SEAL,31.7,44);
        column(Z*1.44,31.65,1.21,LOUVER,30.3,44);
        column(Z*2.65,30.,2.15,TEAM,29.2,44);
        column(Z*4.77,28.3,.86,Nickel,-1,44);
        column(Z*5.61,25.2,.68,IRON,24.6,44);
        for(int j=0;j<32;j++){
            V u=radial(j*TAU/32);
            panel(u*27.1+Z*5.69,2.63,4.73,.29,j%4?int(RIB):int(LIGHT),u,Z.cross(u));
        }
    }
    {
        Part tower(Base);
        column(Z*6.15,21.,3.38,Nickel,17.,32);
        column(Z*9.51,16.97,13.5,TEAM,6.57,32);
        column(Z*22.97,6.69,5.88,Slate,5.09);
        column(Z*27.33,6.61,2.07,ArcGlass);
        column(Z*29.37,8.,2.75,IRON,9.69);
        column(Z*32.,9.57,4.57,Nickel,12.44);
        for(int j=0;j<8;j++){
            V u=radial(TAU*j/8),v=Z.cross(u);
            beam(u*19.87+Z*8.,u*4.53+Z*26.,j%2?3.42:2.46,2.64,Nickel,Z);
            beam(u*6.+Z*23.,u*4.3+Z*30.,2.45,2.33,Nickel,Z);
            panel(u*22.07+Z*6.42,2.31,3.62,.77,ArcGlass,u,v);
            // Narrow intake ribs between the large silver braces.
            V k=radial(TAU*(j+.5)/8);
            for(int a=0;a<3;a++){
                double h=11.41+a*1.11;
                panel(k*(15.72-.76*(h-11.41))+Z*h,1.26,2.9,.49,Slate,k,Z.cross(k));
            }
        }
    }
    V center=Z*45.;
    {
        Part head(Cap);
        collector(center,16.32,40);
        for(int j=0;j<4;j++){
            V u=radial((j+.5)*TAU/4);
            collectorBand(center,u,16.31,2.91,-1.19,1.22,SEAL);
            collectorBand(center,u,16.64,2.27,-1.24,1.24,Nickel);
            for(double a:{-.77,.48,.84}){
                V n=u*cos(a)+Z*sin(a);
                pipe(center+n*17.51,center+n*17.78,.56,PIPE,8);
            }
        }
    }
    {
        Part sweep(Halo,center);
        for(int j=0;j<8;j++){
            V u=radial(TAU*j/8);
            panel(center+u*6.7+Z*15.39,.77,3.17,.52,j%2?int(Nickel):int(ArcGlass),u,Z.cross(u));
        }
    }
    for(int j=0;j<4;j++){
        V u=radial(TAU*j/4),v=Z.cross(u),foot=u*31.1;
        V p=foot+Z*14.72;
        Part pod(Trim);
        column(foot,11.5,2.61,IRON,11.8);
        column(foot+Z*2.59,11.87,1.34,Nickel,11.15);
        column(foot+Z*3.92,10.81,2.57,Slate,9.2);
        column(foot+Z*6.47,8.41,3.84,TEAM,6.33);
        pipe(p-u*16.-Z*1.2,p-u*5.3,3.18,IRON,12);
        for(double side:sides){
            V k=v*side;
            beam(foot+k*8.21+Z*5.5,foot+k*7.83+Z*15.76,3.32,2.53,Nickel);
            pipe(p+k*6.,p+k*9.8,2.41,Slate,14);
            pipe(p+k*9.77,p+k*10.18,1.62,ArcGlass,12);
            beam(foot+k*4.81+Z*6.02,foot+k*4.81+u*7.38+Z*5.,1.67,1.22,TEAM);
        }
        collector(p,7.64,24);
        collectorBand(p,u,7.61,2.04,-1.04,2.54,IRON);
        collectorBand(p,u,7.93,1.44,-1.06,2.56,Nickel);
        column(foot+u*9.21+Z*4.,.87,1.29,ArcGlass,-1,10);
        for(int n=-3;n<=3;n++){
            V a=u*cos(.31*n)+v*sin(.31*n);
            V b=Z.cross(a);
            panel(foot+a*10.2+Z*4.88,.98,1.74,1.21,n?int(RIB):int(ArcGlass),a,b);
        }
    }
}
// Raised enamel insignia on both broad faces of the tower.
inline void foundryMark(V p,V u,V out){
    Part badge(Trim);
    auto at=[&](double x,double y){return p+u*x+Z*y;};
    for(int j=0;j<21;j++){
        double a=-2.24+j*.18,b=a+.184;
        V l=at(10.76*cos(a),11.02*sin(a)),r=at(10.76*cos(b),11.02*sin(b));
        beam(l,r,3.45-j*.145,1.03,TEAM,out);
    }
    beam(at(-4.37,-6.05),at(-11.29,-13.38),2.93,1.25,TEAM,out);
    beam(at(-7.25,6.23)+out*.55,at(10.37,-11.26)+out*.55,2.27,1.45,TEAM,out);
    beam(at(-11.75,1.97)+out*.62,at(-2.17,10.95)+out*.62,5.13,1.54,TEAM,out);
}
inline void commandSilo(){
    {
        Part slab(Floor);
        box(Z*1.63,69.,69.,3.2,CONCRETE,11.7,.52);
        box(Z*3.34,67.8,67.8,.47,Nickel,11.5,.09);
        box(Z*3.64,57.4,57.4,.41,APRON,8.5,.09);
        for(int j=0;j<4;j++){
            V u=radial(TAU*j/4.),v=Z.cross(u);
            guard(u*32.1+v*21.+Z*3.6,u*32.1-v*21.+Z*3.6,PIPE,3.56);
            pipe(u*32.12+v*21.1+Z*7.11,u*32.12-v*21.1+Z*7.11,.24,RIB,6);
            for(int k=-2;k<=2;k++){
                panel(u*28.+v*(k*8.)+Z*3.93,5.81,.16,.12,LOUVER,u,v);
                panel(u*30.19+v*(k*8.)+Z*3.92,.73,4.83,.15,IVORY,u,v);
            }
            for(int k=-3;k<=3;k++){
                beam(u*24.+v*(k*2.23)+Z*4.02,u*28.1+v*(1.21+k*2.23)+Z*4.02,.97,.21,k%2?int(STRIPE):int(SEAL));
            }
            column((u+v)*25.2+Z*3.67,1.12,2.43,IRON,-1,8);
            column((u+v)*25.2+Z*6.09,.92,1.,RED,-1,8);
        }
        box(Z*4.41,48.,32.6,1.22,SEAL,3.11,.18);
        box(Z*5.29,46.3,31.4,.74,RIB,2.86,.15);
    }
    {
        Part base(Base);
        shape({rect(Z*5.57,45.,30.,2.2),rect(Z*8.8,45.,30.,2.2),
               rect(Z*24.,33.,25.,1.1)},IRON);
        for(double s:sides){
            V u=X*s,v=Y*s;
            beam(u*22.36+Z*7.83,u*16.33+Z*24.28,18.61,2.14,TEAM);
            for(double k:sides){
                beam(u*22.9+v*(k*10.16)+Z*7.8,u*16.75+v*(k*10.16)+Z*24.01,1.63,1.96,PIPE);
                beam(u*23.51+v*(k*3.98)+Z*10.,u*18.46+v*(k*3.98)+Z*22.1,2.67,1.04,BRONZE);
            }
            beam(u*23.68+Z*8.29,u*17.82+Z*23.61,2.36,1.23,SEAL);
        }
    }
    {
        Part tower(Wall);
        box(Z*33.28,32.8,24.,32.46,Slate,1.28,.47);
        box(Z*37.9,34.11,25.3,3.21,SEAL,1.64,.25);
        for(double h:{36.27,39.54})box(Z*h,34.66,25.81,.75,Brass,1.55,.12);
        for(double s:sides){
            V u=X*s,v=Y*s;
            for(int i=-3;i<=3;i++){
                panel(u*16.56+v*(i*2.48)+Z*30.,.81,1.95,11.67,i%2?int(SHADE):int(IRON),u,v);
                panel(u*16.57+v*(i*2.48)+Z*43.83,.83,1.98,7.93,IRON,u,v);
            }
            for(double k:sides){
                pipe(u*17.47+v*(9.56*k)+Z*22.61,u*17.47+v*(9.56*k)+Z*47.,.54,Brass);
                panel(v*12.06+u*(14.18*k)+Z*33.67,1.47,1.72,30.83,PIPE,u,v);
                beam(v*14.91+u*(k*19.9)+Z*6.,v*12.36+u*(k*13.36)+Z*25.,1.42,1.43,RIB);
            }
            rung(u*17.83+Z*24.,24.,v,RIB);
            panel(v*12.31+Z*24.29,25.2,1.32,23.76,SEAL,u,v);
            panel(v*13.+Z*24.36,24.4,.38,22.89,IRON,u,v);
            panel(v*13.31+Z*30.43,.44,.55,37.29,SEAL,u,v);
            foundryMark(v*14.77+Z*25.8,u,v);
            for(double side:sides){
                V d=v*13.26+u*(11.38*side);
                for(int n=0;n<7;n++)pipe(d+Z*(14.4+3.26*n),d+v*.33+Z*(14.4+3.26*n),.27,RIB,6);
                for(int n=0;n<4;n++)panel(u*(7.18*side)+v*12.18+Z*(41.1+1.48*n),9.67,.51,.66,SEAL,u,v);
                beam(v*12.28+u*(12.1*side)+Z*49.17,v*12.28+u*(1.51*side)+Z*58.22,.84,.69,IRON,v);
            }
            for(int j=-2;j<=2;j++)panel(v*14.96+u*(2.94*j)+Z*8.7,2.23,.41,2.77,TEAM,u,v);
        }
    }
    {
        Part crown(Cap);
        box(Z*48.93,34.89,25.36,2.04,IRON,1.44,.27);
        shape({rect(Z*49.81,34.02,24.88,1.22),rect(Z*61.03,7.,24.21,.83)},Slate);
        for(double s:sides){
            V u=X*s,v=Y*s;
            for(int i=-2;i<=2;i++){
                V a=u*16.51+v*(i*4.13)+Z*50.29,b=u*3.1+v*(i*4.13)+Z*61.16;
                beam(a,b,3.94,1.54,SEAL);
                beam(a+Z*1.22,b+Z*1.22,2.46,1.66,TEAM);
                for(double f:{.13,.88}){
                    V pin=a+(b-a)*f+Z*2.39;
                    pipe(pin,pin+u*.29+Z*.32,.34,PIPE,7);
                }
            }
            for(double k:sides)
                beam(u*17.81+v*(k*11.59)+Z*49.71,u*3.54+v*(k*11.59)+Z*62.19,2.38,2.23,PIPE);
            for(int j=0;j<6;j++)
                panel(u*16.83+v*(j*3.6-9.)+Z*47.26,.8,1.74,.82,AMBER,u,v);
            beam(v*12.42+Z*41.23,v*12.42+Z*62.,1.14,1.19,SEAL,v);
            for(double k:sides){
                V l=u*(15.32*k)+v*10.82+Z*49.42;
                column(l,.81,2.86,SEAL,-1,8);
                column(l+Z*2.81,.97,1.66,RED,-1,10);
                column(l+Z*4.43,.91,.31,SEAL,-1,10);
            }
        }
        box(Z*62.,7.8,26.6,2.71,IRON,.74,.22);
        for(int i=-4;i<=4;i++)panel(Y*(i*2.69)+Z*63.56,6.97,1.68,.66,RIB);
        panel(Z*63.96,.65,26.59,.31,SEAL);
    }
    Part fit(Trim);
    for(double k:sides){
        V p={-24.5*k,18.6*k,3.88};
        crate(p,4.54,Brass);
        for(int j=0;j<2;j++){
            V q={k*(25.4+2.68*j),k*12.,3.84};
            column(q,.76,5.+j*2.,IRON,-1,10);
            column(q+Z*(4.92+j*2.),.8,.92,STRIPE,-1,10);
        }
    }
}
