#pragma once
// Architectural details in local building coordinates. Small accents are
// separate materials so that paint, bare metal and glass light independently.
enum Industrial{ZINC=36,APRON,OXIDE,SAFETY,STRIPE,LOUVER,IRON,SLATE,RIB,OPAQUEGLASS,PATCH,CLADDING,SEAL,PIPE,ASPHALT};
void drum(V p,double r,double h){
    rod(p,p+Z*h,r,OXIDE,16);
    for(double z:{.07,.31,.71,.965})rod(p+Z*(h*z-.075),p+Z*(h*z+.045),r+.06,IRON,12);
    rod(p+Z*h,p+Z*(h+.08),r*.93,HUB,16);
    rod(p+Z*(h+.07)+Y*.55*r,p+Z*(h+.14)+Y*.55*r,.13,GRILLE,8);
}
void fence(V p,V d,int n,double l,int color){
    for(int j=0;j<=n;j++)rod(p+d*(j*l/n),p+d*(j*l/n)+Z*1.7,.087,color,6);
    for(double h:{.84,1.7})rod(p+Z*h,p+d*l+Z*h,.084,color,6);
}
void archedHall(double x,double y,double width,double length,double wall,int trim){
    double r=width*.5,y0=y-length*.5,y1=y+length*.5;
    block(x,y,(wall+2)*.5,width-.38,length-.12,wall-2,CLADDING,.22,.08);
    // Rolled roof sheets and independent raised standing seams.
    auto vault=[&](double back,double front,double add,int mat){
        Ring a,b;
        for(int j=0;j<=28;j++){
            double t=TAU*.5*j/28;
            V k={x+(r+add)*cos(t),back,wall+(r*.824+add)*sin(t)};
            a.push_back(k);k.y=front;b.push_back(k);
        }
        reverse(a.begin(),a.end());reverse(b.begin(),b.end());
        shape({a,b},mat,true);
    };
    vault(y0,y1,0,ZINC);
    vault(y0-.24,y0+.96,.36,IRON);vault(y1-.39,y1+.28,.5,IRON);
    for(int j=1;j<10;j++){
        double yj=y0+j*length*.10;
        if(j==4||j==8)vault(yj-.80,yj+.76,.50,SLATE);
        else vault(yj-.071,yj+.071,.16,RIB);
    }
    double crown=wall+r*.824;
    block(x,y,crown,6.55,length-.9,.79,SEAL,.14);
    for(int j=0;j<10;j++){
        double a=y0+length*(j+.5)*.1;
        block(x,a,crown+.41,5.13,length*.083,.21,OPAQUEGLASS,.06);
        block(x,a,crown+.54,.12,length*.084,.12,IRON);
    }
    for(double k:sides){
        block(x+k*3.06,y,crown+.5,.42,length,.41,ZINC);
        block(x+k*(r-.42),y,wall-.22,1.83,length+.81,.91,IRON,.18);
        block(x+k*(r-.22),y,wall-3.2,.61,length-.75,4.24,GLAZE,.035);
        for(int j=0;j<10;j++){
            double t=y0+length*(j+.5)*.1;
            block(x+k*(r+.21),t,wall-3.01,.43,.39,5.38,trim);
        }
        for(int j=0;j<4;j++){
            double t=y0+length*(j+.5)*.25;
            shape({rect({x+k*(r+.15),t,2.2},3.91,length*.24,.33),
                   rect({x+k*(r-.35),t,wall-5.27},2.45,length*.232,.23)},CONCRETE);
            block(x+k*r,t,wall-5.21,2.9,length*.23,.35,RIB);
            if(j==2||j==0){
                rail({{x+k*(r+1.4),t-1.42,3},{x+k*(r+1.4),t-1.42,wall-1.1},{x+k*r,t-1.42,wall}},.32,PIPE);
            }
        }
    }
    // Loading bay, recessed shutter, steel uprights and glazed clerestory.
    block(x,y1+.13,wall*.62,width-6.4,1.1,wall*1.16,SEAL,.10);
    for(int j=0;j<21;j++)block(x,y1+.76,3.33+j*.77,width-7.78,.37,.704,LOUVER,.02,.081);
    for(double k:sides){
        double t=x+k*(r-3.32);
        block(t,y1+.63,wall*.65,1.28,2.1,wall*1.12,IRON,.17);
        block(t,y1+1.1,6,1.6,2.45,6,SLATE,.22);
        for(int j=0;j<4;j++)block(t,y1+2.35,3.86+j*1.29,1.56,.07,.55,SAFETY);
        block(t,y1+1.54,17.78,.51,.46,.99,AMBER,.1);
        block(x+k*(r-1.38),y1+.24,11.22,1.52,1.1,16.8,trim);
    }
    block(x,y1+.47,19.69,width-5,1.18,1.47,IRON);
    for(int j=-3;j<=3;j++)block(x+j*3.14,y1+.45,21.61,2.88,.91,2.56,OPAQUEGLASS);
    block(x,y1+1.,19.38,width-5.6,2.5,.42,RIB);
    for(int j=-1;j<=1;j++)block(x+j*9.1,y1+1.56,19.,1.84,.57,.21,LIGHT);
    for(double k:sides){
        rail({{x+14.7*k,y1+.64,19.7},{x+14.7*k,y1+.64,22.4},{x+12.65*k,y1+.64,24.7},
              {x+9.02*k,y1+.64,27.1},{x+5.21*k,y1+.64,28.2}},.23,RIB);
        for(int q=0;q<6;q++)box({x+k*9.38,y1+.57,23.17+q*.42},4.58,.39,.22,SLATE);
    }
    block(x,y1+.54,25.18,11.,1.1,3.36,SLATE,.16);
    label({x,y1+1.12,25.24},X,Z,2.24,7,IVORY);
    for(int j=0;j<3;j++)block(x-3.4+j*.69,y1+1.135,25.18,.38,.12,1.83,trim);
}
void yardCrane(){
    V o={-17,15,0};
    for(auto s:vector<vector<double>>{{3,4,9,IRON},{4,6,7.9,SLATE},{6,6.8,7.4,STEEL},{6.8,7.32,7.5,SAFETY},
        {7.32,18,5.48,ZINC},{18,18.8,5.93,IRON},{18.8,20.4,6.22,SAFETY},{20.4,25,5.82,SLATE},
        {25,25.56,6.22,IRON},{25.56,26.7,5.86,TEAM},{26.7,27.6,5.6,SLATE}})
        rod(o+Z*s[0],o+Z*s[1],s[2],int(s[3]),32);
    for(int j=0;j<18;j++){
        V d={cos(j*TAU/18),sin(j*TAU/18),0};
        rod(o+d*5.5+Z*7,o+d*5.5+Z*18,.18,RIB,6);
        rod(o+d*8.5+Z*4,o+d*8.5+Z*4.46,.3,BOLT,6);
    }
    rod(o+Z*27.6,o+Z*29.3,5.4,HUB,24,3.51);
    disk(o.x,o.y,29.6,3.61,.85,ZINC);disk(o.x,o.y,30.17,1.43,.56,SLATE);
    for(double k:sides)rod(o+V{-4.7,2.8+k*.86,6},o+V{-4.7,2.8+k*.86,26},.14,SAFETY,7);
    for(int j=0;j<16;j++)rod(o+V{-4.7,1.9,6.8+j*1.21},o+V{-4.7,3.7,6.8+j*1.21},.12,STEEL,6);
    // Open lattice boom. The slewing group includes the cab and suspended hook.
    m.part=10;
    V root=o+Z*22;
    box(root-X*6.8,6.1,7.6,5.71,SLATE,.87,.37);
    for(int j=0;j<3;j++)box(root+V{-7.6+j*1.33,0,1.08},1.16,7.94,4.7,IRON,.08);
    for(double k:sides){
        V p=root+Y*(k*1.87);
        for(double h:sides)rod(p+X*3.6+Z*(h*2.01),p+X*30+Z*(h*1.06),.36,SAFETY,8);
        for(int j=0;j<9;j++){
            double z=1.97-j*.105,step=2.92;
            V a=p+X*(3.8+j*step);
            rod(a-Z*z,a+Z*z,.218,SAFETY,6);
            rod(a+Z*(j%2?z:-z),a+X*step+Z*(j%2?-z+.1:z-.1),.243,SAFETY,6);
        }
        rod(p+X*3.6+Z*2.,p+X*6.4+Z*6.4,.33,SAFETY);
        rod(p+X*6.4+Z*6.4,p+X*28+Z*1.1,.132,IRON,6);
        rod(p+X*6.4+Z*6.4,p-X*6+Z*2.82,.142,IRON,6);
    }
    for(int n=0;n<14;n++)rod(root+V{3.9+n*1.9,-1.8,2.06-n*.068},root+V{3.9+n*1.9,1.8,2.06-n*.068},.13,HUB,5);
    box(root+X*6.44+Z*6.34,1.33,4.49,.55,SAFETY);
    box(root+X*29.9,2.43,4.14,2.42,SAFETY,.41);
    box(root+Y*4+X*4.4,4.38,3.67,5.28,SAFETY,.6);
    box(root+Y*4+X*4.4+Z*.37,4.55,3.8,2.82,OPAQUEGLASS,.64);
    box(root+Y*4+X*4.4+Z*2.95,4.83,4.18,.38,RIB,.32);
    for(double k:sides){
        rod(root+V{29,k*1.34,-.6},root+V{29,k*.47,-11.94},.128,IRON,7);
        rod(root+V{29,k*1.84,-.6},root+V{29,k*.69,-11.94},.084,IRON,7);
    }
    V hook=root+X*29-Z*12.5;
    box(hook,2.46,2.41,2.76,SAFETY,.65,.27);
    rod(hook-Y*1.36,hook+Y*1.36,.83,HUB);
    arc(hook-Z*2.65,X,Z,1.11,1.48,6.28,.27,IRON,10);
    m.part=0;
}
void serviceCourt(int style){
    // Irregular footprint and inset edge drains break up the foundation.
    Ring base={{-33,-30,0},{-29,-33,0},{24,-33,0},{30,-29,0},{32,-16,0},{34,-13,0},
      {34,11,0},{29,17,0},{29,26,0},{25,33,0},{-2,33,0},{-6,29,0},{-26,29,0},
      {-33,24,0},{-33,10,0},{-30,7,0},{-30,-12,0},{-33,-16,0}};
    Ring upper=base;
    for(auto& p:upper)p=p+Z*2.98;
    V mid={0,0,2.98};
    for(size_t j=0;j<base.size();j++){
        int n=(j+1)%base.size();
        face(mid,upper[j],upper[n],APRON);
        face(base[j],base[n],upper[n],CONCRETE);face(upper[n],upper[j],base[j],CONCRETE);
        rod(upper[j]-Z*.11,upper[n]-Z*.11,.17,SLATE,6);
    }
    m.finish();
    block(10,21,3,23.5,21.38,.13,ASPHALT,.36,.01);
    for(double k:sides){
        block(10+k*11.48,21,3.13,.34,21.72,.095,STRIPE);
        block(10+k*5.81,21,3.14,1.32,22,.13,SEAL);
        block(10+k*5.81,21,3.26,.63,22,.14,RIB);
        for(int j=0;j<7;j++)block(10+k*10.,12.+3*j,3.14,.37,1.39,.09,STRIPE);
        for(int j=0;j<3;j++){
            V a={10+k*12.8,16.+5.57*j,3};
            rod(a,a+Z*2.19,.48,IRON,10);
            rod(a+Z*1.42,a+Z*1.97,.5,SAFETY,10);
        }
    }
    for(int j=0;j<8;j++)block(10-10.45+j*3,31.68,3.14,1.85,.38,.11,STRIPE);
    archedHall(10,-10.25,34.4,41.5,17.7,TEAM);
    for(int j=0;j<3;j++){
        double y=-23.58+j*10.2;
        block(29.5,y,3.11,1.41,9.66,.19,SEAL);
        for(int u=0;u<16;u++)block(29.5,y+u*.58-4.5,3.24,1.51,.23,.18,HUB);
    }
    for(int j=0;j<2;j++){
        double y=-20.5+20*j;
        V base={29.1,y-3.45,3.5};
        for(int k=0;k<3;k++){
            V a=base+Y*k*.83;
            rail({a,a+Z*4.,a+Z*4.6+Y*.45,a+Z*4.6+Y*(5.1+k*.38),a+Z*5.05+Y*(5.5+k*.38),
                  a+Z*8.+Y*(5.5+k*.38)},.153,k==1?OXIDE:PIPE);
        }
        box(base+V{0,3.88,4.66},.73,1.56,1.74,IRON);
        box(base+V{.39,3.88,4.66},.14,1.3,1.38,RIB);
    }
    // Separate service sheds and cooling equipment behind the crane.
    block(-18,-13,10.7,21,33,15.8,CLADDING,1.1,.42);
    block(-18,-13,18.69,22.43,34,1.1,IRON,.54);
    for(int j=0;j<2;j++){
        V pos={-16.3,-20.9+16*j,19.2};
        rod(pos,pos+Z*3.5,8.38,SLATE,24,7.74);
        rod(pos+Z*3.2,pos+Z*4.03,7.93,ZINC,32);
        fan(pos+Z*4.04,6.97);
        for(int a=-5;a<=5;a++){
            double span=sqrt(45-a*a*1.44);
            rod(pos+V{-span,a*1.2,5.74},pos+V{span,a*1.2,5.74},.101,STEEL,5);
        }
    }
    for(int j=0;j<2;j++){
        V p={-26.2,-20.3+j*14,8};

        box(p+V{-.34,0,13.5+j*3},4.61,7.1,27+j*6.,TEAM,.49);
        box(p+V{-.34,0,27.16+j*6},5.1,7.5,.36,RIB,.42);
        box(p+V{-.34,0,27.4+j*6},4.15,6.9,.19,GRILLE,.42);
        double top=27.16+j*6;
        for(int k=0;k<10;k++){
            double z=top-7.+k*.58;
            box(p+V{2.02,0,z},.37,5.87,.28,IRON);
            box(p+V{-.34,3.57,z},3.58,.27,.29,IRON);
        }
        for(double h:{top-7.75,top-1.28})box(p+Z*h-X*.34,5.03,7.39,.38,HUB);
        for(double k:sides)rod(p+V{2.,k*3.32,9.},p+V{2.,k*3.32,top-.09},.173,RIB,6);
        for(int g=0;g<5;g++)box(p+V{-.34,-2.53+g*1.27,top+.39},4.06,.22,.18,HUB);
        disk(p.x+1,p.y+2.89,p.z+top+.62,.54,.73,IRON,10);
        disk(p.x+1,p.y+2.89,p.z+top+1.11,.38,.56,RED,8);
    }
    for(int j=0;j<3;j++){
        double x=-23.7+j*2.35;
        rail({{x,7,3.3},{x,7,12.5},{x,6,13.5},{x,3,13.5}},.56,j==1?OXIDE:PIPE);
        disk(x,7,8.8,.84,.29,IRON,12);
    }
    fence({-29.8,-27.,19.27},Y,9,30.,STEEL);
    fence({-28.9,25.3,3.12},X,7,16.,IRON);
    for(int j=0;j<7;j++)drum({25.+(j%2)*2.72,14.1+j*2.,3.06},1.09,2.83);
    for(int j=0;j<4;j++)drum({-27.+(j%2)*2.65,19.2+(j/2)*2.82,3.03},1.26,3.15);
    for(int j=0;j<3;j++){
        V p={-8.+j*2.7,25.21,3.04};
        box(p+Z*1.55,2.49,4.98,3.01,OXIDE,.08);
        for(double k:sides)box(p+Y*(k*1.73)+Z*1.59,2.56,.21,3.16,IRON,.02);
    }
    if(style==52){stack({-17,15,3},23,3,TEAM);dish({-17,15,29},12);}
    else yardCrane();
    if(style==51)for(double k:sides)stack({14+k*5.8,-25.4,29},13,1.71,OXIDE);
}

// Reuse the rolled roof system at two scales. Transform the normals by
// inverse scale as well, so the sun follows the corrugations.
void serviceShed(V center,V scale,bool sideDoor){
    size_t first=m.v.size();
    archedHall(0,0,34.4,41.5,17.7,TEAM);
    for(size_t i=first;i<m.v.size();i++){
        auto& p=m.v[i];
        V a={p.x*scale.x,p.y*scale.y,(p.z-3)*scale.z+3};
        V n=V{p.nx/scale.x,p.ny/scale.y,p.nz/scale.z}.unit();
        if(sideDoor){a={a.y,-a.x,a.z};n={n.y,-n.x,n.z};}
        a=a+center;
        p.x=a.x;p.y=a.y;p.z=a.z;p.nx=n.x;p.ny=n.y;p.nz=n.z;
    }
}
void productionHall(int style){
    bool small=style==58;
    if(small){
        for(double k:sides){
            serviceShed({k*15.1,-1,0},{.743,1.19,.746},false);
            for(int j=0;j<4;j++){
                block(15.1*k,24+j*1.71,3.31-j*.06,15,1.68,.39,CONCRETE);
            }
        }
        rod({-29,-25,3},{-29,-25,48},.39,STEEL);
        for(int j=0;j<5;j++)for(int k=0;k<9;k++){
            auto flag=[](int u,int v){return V{-29.-1.78*u,-25.+1.34*sin(u*.82+v*.18),47.-1.76*v-.65*sin(u*.44)};};
            int mat=j==2?int(IVORY):int(SLATE);
            face(flag(k,j),flag(k+1,j),flag(k+1,j+1),mat);
            face(flag(k,j),flag(k+1,j+1),flag(k,j+1),mat);
        }
        m.finish();
    }else{
        serviceShed({-4,-8,0},{1.18,1.2,.998},true);
        for(int j=0;j<2;j++){
            V hub={-18.+j*18,20,3};
            double height=style==57?32.:18.;
            rod(hub,hub+Z*height,8.3,CLADDING,26,7.41);
            for(double level:{1.,4.,height-2.})rod(hub+Z*level,hub+Z*(level+1.1),8.75,IRON,25);
            disk(hub.x,hub.y,3.4+height,7.8,1.15,ZINC,27);
            if(style==57){
                stack(hub+Z*height,18,4.03,TEAM);
                disk(hub.x,hub.y,21.4+height,4.76,2.,ZINC);
                disk(hub.x,hub.y,22.5+height,3.61,.28,GRILLE);
            }else fan(hub+Z*(height+1.16),5.8);
        }
        for(int j=0;j<10;j++){
            block(22.+1.31*j,-8,3.58-j*.065,1.28,20.,.54,IRON);
            for(double k:sides)block(22.+1.31*j,-8+k*7,3.87-j*.065,.54,4.17,.08,RIB);
        }
        for(int j=0;j<5;j++)drum({12.+3.16*j,17.+j%2*3.1,3.3},1.41,3.42);
        fence({29.,14,3.31},Y,4,17.,STEEL);
    }
}
void districtPower(){
    V hub={0,0,3.46};
    disk(0,0,5.2,28,4.4,IRON,32);disk(0,0,7.1,24.2,2.1,CLADDING,32);
    disk(0,0,15.5,16,18,SLATE,30);
    for(int i=0;i<18;i++){
        V d={cos(TAU*i/18),sin(TAU*i/18),0};
        rod(hub+d*16.+Z*3.,hub+d*14.6+Z*22.,1.02,STEEL,8);
    }
    for(int j=0;j<4;j++){
        V u={cos(j*TAU/4.),sin(j*TAU/4.),0};
        V p=hub+u*18.5;
        rod(p,p+Z*16,7.56,CLADDING,20,6.36);
        rod(p+Z*16,p+Z*33,6.48,SLATE,20,4.69);
        rod(p+Z*33,p+Z*45,4.61,ZINC,24,5.33);
        for(double h:{5.,14.,17.,33.,44.5})rod(p+Z*h,p+Z*(h+1.13),h<18?7.24:5.89,h==33?int(TEAM):int(IRON),20);
        rod(p+Z*45.5,p+Z*45.76,4.33,GRILLE,22);
        for(double k:sides)rail({p+u*6.2+Z*6.,p+u*6.2+Z*24.,p+u*3.8+Z*27.+Z.cross(u)*k*2.},.46,PIPE);
    }
    disk(0,0,26.2,15.2,2.61,IRON,32);
    disk(0,0,27.6,13.38,1.43,OXIDE,32);
    disk(0,0,28.4,11.4,.44,SAFETY,32);
    for(int i=-8;i<=8;i++)block(i*1.21,0,28.8,.32,2.*sqrt(121.-i*i*1.46),.6,IRON);
}
