    void needle(int mode)const{
        if(mode==1){
            for(double s:sides)for(double t:sides){
                V foot=at(s*26,t*26,1.57),p=at(s*13,t*13,22),a=at(s*7,t*7,38),q=at(s*2.4,t*2.4,83);
                beam(foot,p,2.31,POST,8);beam(p,a,1.54,POST,8);beam(a,q,1.23,POST,8);
                rim(26*s,26*t,0,7.9,7.9,5.71,5.71,2.76,MORTAR,.76);
            }
            for(int k=0;k<4;k++){
                View a=to(0,0,0,k);
                for(int i=0;i<18;i++){
                    auto edge=[&](int k){double t=TAU*k/36,z=8.4+11.46*sin(t);return a.at(22.1*cos(t),26.-13.*z/22.,z);};
                    beam(edge(i),edge(i+1),1.04,POST);
                    if(i%2==1)beam(edge(i),a.at(13.5*cos(TAU*i/36),13.,21.47),.26,IRON);
                }
                for(int j=0;j<14;j++){
                    auto xy=[&](int t){
                        return t<=4?26.-13.*t/4:t<=7?13.-6.*(t-4)/3:7.-4.6*(t-7)/7;
                    };
                    auto h=[](int t){return t<=4?22.*t/4:t<=7?22.+16.*(t-4)/3:38.+45.*(t-7)/7;};
                    if(j>=4)for(double s:sides)a.link(xy(j)*s,xy(j),h(j),-xy(j+1)*s,xy(j+1),h(j+1),.31,POST,5);
                    if(j>=4)a.b(0,xy(j),h(j),xy(j)*2,.37,.32,POST);
                }
            }
            for(int k=0;k<3;k++){
                double span=k==0?32:k==1?19:9,z=k==0?21:k==1?37:81;
                b(0,0,z,span,span,1.31,IRON);parapet(span,span,z+1.31,1.33,POST,.34);
            }
            for(double s:sides){
                link(3*s,2.6,75,2*s,2,81,.35,POST);
                link(-3*s,-2.6,75,-2*s,-2,81,.35,POST);
            }
            c(0,0,82,3.41,4.14,GLASS,12);c(0,0,86.12,3.91,.81,IRON,12);
            mast(0,0,86.93,10.74);return;
        }
        if(mode==2){
            c(0,0,0,7.31,1.64,MORTAR);
            for(int k=0;k<3;k++){
                View a=to(0,0,0,k*4./3);
                a.link(0,7.21,0,0,2.72,33,.86,IVORY);
                a.link(0,2.72,33,0,8.9,52,.86,IVORY);
            }
            c(0,0,0,2.18,53,LOUVER,12);
            c(0,0,51,7.21,3.54,MORTAR,24,13.31);
            c(0,0,54.54,13.31,4.71,GLASS,24,15.34);
            c(0,0,59.23,15.92,.67,IVORY,24);
            c(0,0,59.87,15.82,3.37,SAFETY,24,5.79);
            c(0,0,62.49,6.12,2.11,IVORY,18);
            for(int i=0;i<21;i++){
                View a=to(0,0,0,i*4./21);
                a.link(0,13.41,54.41,0,15.39,59.41,.21,ZINC);
                a.link(0,15.83,59.94,0,5.91,63.33,.16,BRONZE);
            }
            ring(0,0,54.41,13.67,.37,IVORY,24);mast(0,0,64.48,17.31);return;
        }
        if(mode==3){
            podium(38,38);
            rim(0,0,1.32,9.11,9.11,6.3,6.3,72,MARBLE);
            spire(0,0,73.32,6.31,6.71,MARBLE);
            for(int k=0;k<4;k++)for(double s:sides)to(0,0,0,k).pane(s*1.18,3.31,70.72,.63,1.26,INK);
            return;
        }
        if(mode==4){
            // Tapered steel arch. The cap and feet have distinct sections.
            View a=to(0,0,0,1);
            for(int k=0;k<32;k++){
                double t=TAU*.5*k/32,tn=TAU*.5*(k+1)/32;
                double x=51*cos(t),z=70*sin(t),nx=51*cos(tn),nz=70*sin(tn);
                rod(a.at(x,0,z),a.at(nx,0,nz),4.32-.027*z,ZINC,7,4.32-.027*nz,0);
            }
            return;
        }
        if(mode==5){
            for(double s:sides) {
                rim(22*s,0,0,20,41,17,38,35,MARBLE);
                for(double r:sides)for(double k:sides)b(22*s+k*7.84,r*19,0,1.79,2.12,31,CREAM);
                b(s*22,0,0,20.81,42,2.67,MORTAR);
            }
            for(int j=0;j<16;j++){
                double z=21.12+sqrt(max(0.,14.*14-pow((j-7.5)*1.72,2)));
                b((j-7.5)*1.72,0,z,1.77,37.74,35.98-z,MARBLE);
            }
            b(0,0,35.41,65,42,1.84,MORTAR);
            b(0,0,37.12,61.64,40,5.82,MARBLE);
            parapet(61.64,40,42.93,1.57,MORTAR,.96);
            for(double s:sides)arch(0,19.44*s,21.12,28.88,14.08,.76,CREAM,16);
            return;
        }
        // The nine connected volumes of the Chicago skyline tower.
        double heights[]={61,83,63,98,111,70,53,83,54};
        for(int k=0;k<9;k++){
            double z=heights[k],x=(k%3-1)*17.11,y=(k/3-1)*17.11;
            b(x,y,0,17.11,17.11,z,SLATES);
            for(int j=0;j<4;j++){
                View a=to(x,y,0,j).to(0,8.61);
                for(int i=-2;i<=2;i++)a.pane(i*3.27,.09,2.53,2.17,z-4,GLASS);
                for(double h=5;h<z;h+=5.77)a.pane(0,.19,h,16.87,.45,SLATES);
            }
            b(x,y,z,17.23,17.23,.79,IRON);
        }
        for(double s:sides)mast(-4,s*4.71,111.76,18.36);
    }
    void sculpture(int style)const{
        if(style==0||style==1){
            rim(0,0,0,23,21,18,16,5.23,MORTAR);
            rim(0,0,5.22,18,16,12,11,style==0?15.61:6.43,WALL);
            double z=style==0?20.8:11.63;
            if(style==1)rim(0,0,z-1,28,14,11,8,6.74,POST,3.1);
            if(style==1)z+=4.7;
            rim(0,0,z,11.21,9.7,15,13,17.24,WALL,2.71);
            for(double s:sides){
                b(s*3.81,6.27,z+10,5.23,1.73,2.1,POST);
                b(s*3.7,6.87,z+12.49,6.73,2.63,2.76,WALL);
                b(s*6.41,1.6,z+8.17,2.12,3.13,6.78,WALL);
            }
            rim(0,7.1,z+5.42,4.4,5.47,1.67,1.9,8.37,WALL);
            b(0,5.56,z+2.72,7.03,1.34,1.27,POST);
            if(style==1)cap(0,0,z+16.81,7.41,5.34,WALL,16,.91);
            return;
        }
        bool liberty=style==2,group=style==4;
        double z=liberty?27:6;
        rim(0,0,0,liberty?28:17,liberty?26:17,liberty?16:13,liberty?16:13,z,MORTAR,1.48);
        b(0,0,z-.73,liberty?19:15,liberty?19:15,1.32,CREAM);
        if(liberty){
            for(int k=0;k<4;k++){
                View wall=to(0,0,0,k).to(0,10.68);
                for(int i=-2;i<=2;i++)wall.link(i*3.33,1.19,7.81,i*3.33,-1.14,20.45,.71,CREAM,8);
                wall.pane(0,1.71,5.66,5.06,5.12,INK);
            }
            b(0,0,0,31.91,30.71,3.08,SLATES);
            b(0,0,6.76,26.3,25.8,1.12,CREAM);
            b(0,0,20.31,21.41,21.41,1.18,MARBLE);
            b(0,0,21.49,18.43,18.43,5.3,MORTAR);
            for(int j=0;j<4;j++)to(0,0,0,j).to(0,9.19).rails(0,0,26.92,18.41,1.54,IRON,1.22);
            c(0,0,z+.39,7.21,1.32,COPPER,16);
            // Copper cladding wraps a bent waist. The floor-length robe
            // interpolates between drifting, folded horizontal sections.
            vector<Ring> contour;
            for(V p:vector<V>{{0,6.49,0},{-.26,6.12,3.11},{.79,4.79,9.14},{.99,4.38,14.81},
                    {.24,3.66,17.39},{-.32,4.17,20.13},{-.62,5.29,23.38},{-.37,4.41,25.3},{-.49,1.83,26.71}}){
                Ring edge;
                for(int j=0;j<36;j++){
                    double a=TAU*j/36,t=p.y+.47*sin(8*a+p.z*.14)+.31*cos(5*a-p.z*.11);
                    edge.push_back(at(p.x+t*cos(a),t*.76*sin(a),z+.98+p.z));
                }
                contour.push_back(edge);
            }
            shape(contour,COPPER,true);
            View a=to(-.51,0,z+27.27);
            a.c(0,0,0,1.34,1.84,COPPER,12);
            a.c(0,.41,1.47,1.42,4.14,COPPER,14,2.56);
            a.cap(0,.41,5.56,2.56,2.03,COPPER);
            a.c(0,.41,5.84,3.02,.59,COPPER,16);
            a.rim(0,2.47,2.63,.74,1.26,.57,.36,1.34,COPPER);
            for(double s:sides)a.link(s*.31,2.42,4.41,s*1.69,2.26,4.48,.22,COPPER);
            for(int k=0;k<7;k++)a.to(0,.41,5.92,k*4./7).link(0,2.71,0,0,5.44,1.13,.23,COPPER);
            rod(a.at(-2.6,0,-3.11),a.at(-6.14,.41,3.84),3.14,COPPER,12,1.41);
            rod(a.at(-6.14,.41,3.81),a.at(-6.93,.29,11.37),1.31,COPPER,12,.77);
            a.c(-6.92,.3,10.65,1.01,2.36,COPPER);
            a.c(-6.94,.31,12.98,1.42,2.37,COPPER,16,2.61);
            a.c(-6.94,.31,15.31,3.13,.59,COPPER,16);
            a.cap(-6.94,.31,15.86,2.22,3.44,BRONZE);
            a.c(-6.94,.31,18.61,1.38,2.66,BRONZE,10,.11);
            a.link(3.4,0,-3.6,5.41,3.31,-8.51,1.87,COPPER,10);
            a.link(5.41,3.31,-8.51,4.14,5.1,-6.47,1.1,COPPER,10);
            box(a.at(4.16,4.19,-5.14),4.26,1.21,7.54,COPPER,.25,.16,V{.938,0,-.347},Y);
            for(int i=0;i<4;i++)a.link(-5.54,.98,1.36-.73*i,4.45,3.14,-6.19-.91*i,.36,COPPER,8);
            return;
        }
        for(int i=0;i<(group?5:1);i++){
            View a=to(group?(i-2)*3.:0,group?i%2*5.:0,z+.47);
            double h=group?11.31:16.51,r=h*.162;
            int col=group?POST:WALL;
            a.c(0,0,0,r*1.24,h*.57,col,12,r*.71);
            a.c(0,0,h*.55,r*.7,h*.24,col,10,r*.99);
            a.c(0,0,h*.78,r*.41,h*.18,col,10,r*.56);
            a.cap(0,0,h*.96,r*.55,r*.57,col,12);
            for(int k=0;k<9;k++){
                View fold=a.to(0,0,0,k*4./9);
                fold.link(0,r*1.26,0,r*.22,r*.76,h*.57,r*.079,col);
            }
            a.link(-r*.74,0,h*.73,-r*1.47,r*.29,h*1.27,r*.28,col,8);
            a.link(r*.77,0,h*.74,r*.93,r*.88,h*.55,r*.29,col,8);

        }
        if(group)to(-2,0,15).flag(0,16.94);
    }
    void ancient(double w,double d,int type)const{
        int mat=type==3?MORTAR:SAND;
        if(type==2){
            rim(0,0,0,w*.93,d*.81,w*.85,d*.67,4.32,SAND);
            chamfer(-8,0,4.28,w*.63,19.6,10.54,SAND,4.32);
            for(double s:sides){
                b(24,6.46*s,4.11,21,5.12,4.81,SAND);
                c(-24,s*7.1,4.11,5.17,8.12,SAND,9);
            }
            rim(12,0,13.91,20,21,16,10,10.14,SAND);
            rim(18,0,21.39,13,11,12,13,9.43,SAND,2.01);
            for(double s:sides)b(24.17,2.87*s,27,1.43,3.48,.51,POST);
            b(24.62,0,24.37,2.53,1.84,3.86,SAND);return;
        }
        if(type<6){
            double a=min(w,d)*.966,h=type==1?22.3:type==3?78.49:type==5?10.63:60.87;
            int n=type==1?10:type==5?6:23;
            double top=type==5?.54:type==4?.12:.003;
            for(int j=0;j<n;j++){
                double p=a*(1.-(1.-top)*j/n),q=p-a*(1.-top)*.91/n;
                rim(0,0,h*j/n,p,p,q,q,h/n,j>n-3&&type==4?BRONZE:mat);
            }
            if(type==3)spire(0,0,h-2,5.7,5.63,BRONZE);
            if(type!=5)to(0,a*.488).entrance(0,0,5.69,7.24,MORTAR);
            return;
        }
        double h=type==6?26:type==7?24:type==8?12:type==9?19:6;
        int n=type==10?3:type==7?8:5;
        for(int j=0;j<n;j++){
            double f=.89-.56*j/n;
            rim(0,0,j*h/n,w*f,d*f,w*(f-.034),d*(f-.034),h/n,MORTAR);
            b(0,0,(j+1)*h/n-.44,w*(f-.011),d*(f-.011),.58,SAND);
        }
        for(int i=0;i<(type==7?4:1);i++)to(0,0,0,i).stairs(0,(i%2?w:d)*.162,0,w*.16,(i%2?w:d)*.31,h,18,SAND);
        if(type==10)return;
        b(0,0,h,w*.316,d*.31,7.14,WALL);
        b(0,0,h+7.1,w*.34,d*.37,1.45,MORTAR);
        to(0,d*.158,h).entrance(0,0,4.57,5.67,MORTAR);
        if(type==6)spire(0,0,h+8.49,6.3,7.74,SIGNAL);
    }
    void spanBridge(int segment)const{
        // Each neighboring tile reuses the exact endpoint elevation.
        const double h[]={17,23,48,80,80,48,23,17};
        int k=segment==0?3:segment<4?segment-1:segment;
        b(0,0,11.81,32.86,100,2.08,IRON);
        b(0,0,13.87,31.19,100,.63,ASPHALT);
        for(int j=0;j<10;j++)tile(0,j*10-45,14.56,.36,5.29,IVORY);
        for(double s:sides){
            View a=to(s*15.41,0,0,1);
            a.rails(0,0,14.53,100,2.06,WALL,5.11);
            double lo=h[k],hi=h[k+1];
            auto height=[&](double t){return segment==0?103.-46.*abs(t-.5):lo+(hi-lo)*t-4.1*t*(1.-t);};
            for(int j=0;j<12;j++){
                double x=j*100./12-50,z=height(j/12.);
                a.link(x,0,z,x+100./12,0,height((j+1)/12.),.57,WALL);
                a.b(x,0,14.32,.29,.36,max(.36,z-14.27),WALL);
            }
            if(!segment){
                a.rim(0,0,0,8.72,8.12,3.47,4.21,106.74,WALL);
                a.c(0,0,106.73,.61,.94,RED,8);
            }
        }
        if(!segment)for(double z:{27.,52.,77.,97.}){
            b(0,0,z,31,4.34,3.21,WALL);
            for(double s:sides)link(s*14,0,z-4.17,s*9.7,0,z,.86,WALL);
        }
    }
    void stadium(int segment)const{
        double turn=segment*.5;
        View a=to(0,0,0,turn);
        bool corner=segment%2==1;
        double width=corner?54.:77.2;
        a.b(0,0,0,width,62,1.1,MORTAR);
        for(int j=0;j<13;j++){
            double pitch=3.1,jy=j*pitch-16,edge=width-(corner?2.7*(12-j):0.);
            a.b(0,jy,1,edge,pitch,1+j*1.04,MORTAR);
            for(int k=0;k<4;k++)a.b(edge*((k+.5)/4.-.5),jy,2+j*1.04,edge*.21,1.02,1.13,(j/4)%2?BLUE:REDTILE);
        }
        for(int i=-3;i<=3;i++){
            a.c(i*width/7,26,0,.64,22.12,MARBLE,8);
            a.link(i*width/7,26,16.2,i*width/7,15,21.64,.39,IRON);
        }
        if(segment!=7&&segment!=0)a.b(0,20,21.59,width,20,.83,IVORY);
        if(segment==1||segment==3||segment==6){
            a.mast(0,26,12,18.62);
            a.b(0,26,27,13.47,1.4,4.53,GLASS);
            for(int j=-3;j<=3;j++)a.pane(j*1.87,26.78,27.71,1.42,3.11,LIT);
        }
        if(segment==0)a.b(0,25,17,28,2.83,7.51,INK);
    }
    void pentagon(int part)const{
        View a=to(0,0,0,part);
        double turn=part==1?.28:part==2?.51:part==3?.12:.4;
        for(int j=0;j<3;j++){
            double y=-26+j*21;
            a.to(-19,y).blockhouse(39,11,3,3,7,4.37,MARBLE,false);
            a.to(16,y+7,0,turn).blockhouse(38,10.96,3,3,7,4.37,MARBLE,false);
        }
        a.b(-2,0,0,8.17,63.24,13.15,MARBLE);
        a.b(-2,0,13.1,8.39,63.42,.91,SLATES);
    }
