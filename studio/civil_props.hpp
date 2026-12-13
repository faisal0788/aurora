    void flag(int pattern,double h=26.7)const{
        c(0,0,0,.98,.64,MORTAR);
        c(0,0,.57,.29,h-.54,STEEL,9,.19);
        c(0,0,h,.43,.77,BRONZE,9);
        Pivot cloth(80,at(0,0,h));
        double w=h*.535,ht=w*.577;
        auto panel=[&](double x,double z,double len,double height,int col,double dy=0.){
            int count=max(1,int(ceil(14*len)));
            for(int j=0;j<count;j++){
                double x0=x+len*j/count,x1=x+len*(j+1)/count;
                auto point=[&](double a,double b){return at(w*a,sin(a*6)*w*.041+dy,h-.46-ht*b-w*a*.039);};
                quad(point(x0,z),point(x1,z),point(x1,z+height),point(x0,z+height),col);
                if(dy>0.){
                    V delta=v*(2*dy);
                    quad(point(x0,z)-delta,point(x0,z+height)-delta,point(x1,z+height)-delta,point(x1,z)-delta,col);
                }
            }
        };
        switch(pattern){
        case 0: case 8:
            for(int j=0;j<13;j++)panel(0,j/13.,1,1./13,j%2?IVORY:RED);
            panel(0,0,.43,.54,BLUE,.075);
            for(int j=0;j<4;j++)for(int i=0;i<5;i++)panel(.04+i*.078,.054+j*.118,.029,.043,IVORY,.17);
            break;
        case 1:
            for(int j=0;j<5;j++)panel(0,j/5.,1,.2,j%2?IVORY:BLUE);
            for(int j=0;j<10;j++)panel(0,j/10.,.41-abs(.45-j/10.)*.78,.1,RED,.08);
            break;
        case 2:panel(0,0,.333,1,BLUE);panel(.333,0,.334,1,IVORY);panel(.667,0,.333,1,RED);break;
        case 3:panel(0,0,1,.333,INK);panel(0,.333,1,.334,RED);panel(0,.667,1,.333,BRONZE);break;
        case 4:panel(0,0,1,1,VINE);break;
        case 5:panel(0,0,1,.5,IVORY);panel(0,.5,1,.5,RED);break;
        case 6:panel(0,0,1,.333,IVORY);panel(0,.333,1,.334,BLUE);panel(0,.667,1,.333,RED);break;
        case 7:
            panel(0,0,1,1,IVORY);panel(.397,.317,.204,.18,RED,.063);panel(.397,.497,.204,.18,BLUE,.063);
            for(double s:sides)for(double t:sides)for(int j=0;j<3;j++)panel(.44+.29*s,.47+.23*t+j*.057-.06,.119,.033,INK,.062);
            break;
        case 9:
            panel(0,0,1,1,BLUE);
            for(int j=0;j<14;j++)for(int s:{-1,1}){
                double z=.47+s*(j-6.5)/15;
                panel(j/14.,z,.071,.12,IVORY,.06);
                panel(j/14.,z+.044,.071,.053,RED,.12);
            }
            panel(0,.36,1,.28,IVORY,.16);panel(.414,0,.172,1,IVORY,.16);
            panel(0,.43,1,.14,RED,.21);panel(.451,0,.098,1,RED,.21);
            break;
        }
    }
    void light(int kind,int turn)const{
        View a=to(0,0,0,turn);
        double h=kind==0?14.33:kind==1?19.78:kind==2?18.3:kind==3?18.76:kind==4?21.7:13.67;
        a.c(0,0,0,.89,1.47,IRON,8);
        a.c(0,0,1.41,.45,h-1.41,kind==4?POST:STEEL,9,.22);
        if(kind==0){
            a.c(0,0,h-.29,1.45,2.68,LIT,8,1.93);
            a.c(0,0,h+2.33,2.31,1.52,IRON,8,.16);return;
        }
        if(kind==4){
            for(double z:{h-3,h-1}){
                a.b(0,.63,z,9.61,.51,.61,POST);
                for(double x:{-4.,-2.6,2.6,4.})a.c(x,.63,z+.6,.29,.68,COPPER,7);
            }
            a.link(-3,.63,h-3,0,.27,h-5.87,.14,IRON);return;
        }
        if(kind==5){
            a.b(3.53,0,h,7.67,.43,.52,IRON);
            for(double x:{.0,6.6}){
                a.b(x,0,h-6.41,2.37,2.21,6.46,INK);
                for(int j=0;j<3;j++)rod(a.at(x,.91,h-1.25-j*1.91),a.at(x,1.34,h-1.25-j*1.91),.71,j==0?RED:j==1?AMBER:VINE,9);
            }
            return;
        }
        double len=kind==1?8.1:kind==2?5.74:4.23;
        a.link(0,0,h-3,0,len*.68,h,.33,STEEL);
        a.link(0,len*.68,h,0,len,h,.37,STEEL);
        a.chamfer(0,len,h-.57,2.39,4.47,.96,.64,IRON);
        a.b(0,len,h-.83,1.89,3.63,.45,LIT);
        if(kind==3)a.b(0,1.61,h-2,.47,3.61,.29,STEEL);
    }
    void sign(int kind,int turn)const{
        View a=to(0,0,0,turn);
        a.b(0,0,0,.43,.43,9,STEEL);
        if(kind==0){
            rod(a.at(0,0,8.4),a.at(0,.51,8.4),2.63,IVORY,8);
            rod(a.at(0,.49,8.4),a.at(0,.64,8.4),2.31,RED,8);
            a.mark(0,.71,7.91,3.39,.93,IVORY,4);
        }else{
            a.b(0,.29,6.72,8.71,.63,3.27,IVORY);
            for(int i=-2;i<3;i++)a.pane(i*1.57,.68,7.03,.88,2.71,SAFETY);
        }
    }
    void bench(int dir)const{
        View a=to(0,0,0,dir);
        for(double x:sides){
            a.b(x*4.22,0,0,.54,3.42,2.71,IRON);
            a.b(x*4.22,-1.32,2.41,.52,.39,3.41,IRON);
        }
        for(int i=-1;i<=1;i++){
            a.b(0,i*1.1,2.69,12,.87,.28,POST);
            a.b(0,-1.13,4.47+i*.91,12,.27,.73,POST);
        }
    }
    void park(int style)const{
        if(style==0){
            for(double s:sides)for(double t:sides)link(s*14,t*4.3,0,s*14,0,14,.36,IRON);
            b(0,0,14,30,.8,.63,REDTILE);
            for(double x:{-8.,0.,8.}){
                Pivot swing(86,at(x,0,14));
                for(double d:sides)b(x+d*2.29,0,2.57,.17,.17,11.61,STEEL);
                b(x,0,2.46,4.91,2.87,.49,BLUE);
            }
        }else{
            c(0,0,0,1.21,5.34,IRON);
            Pivot disk(82,at());
            c(0,0,.91,11.72,1.07,WALL,24);
            for(int j=0;j<6;j++){
                View a=to(0,0,0,j*4./6);
                a.b(0,8.11,1.97,.42,.42,3.78,IRON);
                a.b(0,4.21,5.63,.38,8.4,.33,j%2?RED:IVORY);
                a.b(0,9.38,3.01,5.33,1.84,.48,BLUE);
            }
        }
    }
    void fenceLine(int style)const{
        if(style==4||style==5){
            View a=to(0,0,0,style==4?.5:-.5);
            for(double x:sides){
                a.b(x*4.81,0,0,1.31,4.07,.81,IRON);
                a.b(x*4.81,0,0,.72,.72,6.41,POST);
            }
            for(double z:{2.77,5.01}){
                a.b(0,.42,z,14,1.02,1.42,IVORY);
                for(int i=-3;i<=3;i++)a.pane(i*1.88,.98,z+.09,1.01,1.23,SAFETY);
            }
            return;
        }
        if(style==3){b(0,0,0,20,5,9,TERRA);for(int i=-2;i<=2;i++)b(i*4,0,9,2.54,5.11,2,TERRA);return;}
        int col=style==2?CREAM:IRON;
        for(double x:sides)b(x*9.39,0,0,.89,.91,8.74,col);
        for(double z:{1.73,6.1})b(0,0,z,20,.32,.47,col);
        if(style==1) {
            for(int k=0;k<9;k++)for(double s:sides)link(k*2.21-8.8,0,1.71,k*2.21-8.8+s*.97,0,6.5,.086,IRON,4);
            b(0,0,8.21,19.9,.21,.22,IRON);
        }else for(int i=-5;i<=5;i++)b(i*1.66,.34,0,style==2?1.08:.51,.47,7.31,col);
    }
    void booth(int style)const{
        double w=style==0?10.72:6.31,h=style==0?9.71:11.44;
        b(0,0,0,w,w,h,WALL);
        for(int j=0;j<4;j++){
            View a=to(0,0,0,j).to(0,w*.5);
            if(!j)a.entrance(0,0,w*.63,h*.77,WALL);
            else a.sash(0,h*.39,w*.81,h*.5,WALL);
        }
        if(style==1)cap(0,0,h,w*.67,1.86,REDTILE,12);
        else b(0,0,h,w+1.3,w+1.34,.92,SLATES);
        if(style==0)link(w*.82,0,0,w*.82,0,8,.44,INK);
    }
    void barrel(double x,double y,double r,double h,int base=WALL)const{
        c(x,y,0,r,h,base,12);
        for(double z:{.17,.79,.971})c(x,y,h*z,r+.08,.23,IRON,12);
        c(x+r*.53,y,h,.38,.21,POST,8);
    }
    void miscellaneous(int n)const{
        if(n==0){
            for(int j=0;j<3;j++){
                View a=to(0,(j-1)*4.31);
                a.b(0,0,0,9.34,4.17,4.11,WALL);
                for(double s:sides)a.b(s*3.13,0,0,.47,4.38,4.27,IRON);
                a.pane(0,2.16,.81,3.41,1.4,CREAM);
            }
        }else if(n<=2){
            barrel(0,n==2?0.:3.,2.22,5.17);
            if(n==1)for(double s:sides)barrel(2.91*s,-2.38,2.19,5.31,s>0?POST:WALL);
        }else if(n==3){
            rim(0,0,.82,10,6,12,7,5.21,WALL);b(0,0,5.99,12.47,7.33,.67,INK);
            for(int j=-3;j<=3;j++)b(j*1.52,3.41,1.91,.48,.51,3.41,IRON);
            for(double s:sides)for(double t:sides)c(s*4.42,t*2.61,0,.61,1.18,IRON,7);
        }else if(n==4){
            b(0,0,0,4.71,3.82,5.39,WALL);c(0,0,5.32,2.34,1.12,BLUE,12);
            pane(0,1.97,3.91,3.12,.66,INK);
        }else if(n==5){
            for(double x:sides)b(x*4.31,0,0,1.31,12.4,1.17,POST);
            for(int j=0;j<3;j++){
                double y=j==2?0.:j?2.6:-2.6,h=j==2?7.48:3.39;
                link(-8,y,h,8,y,h,2.57,IRON,14);
                for(double s:sides)link(s*7.97,y,h,s*8.17,y,h,2.03,INK,12);
            }
        }else if(n==6){
            for(double s:sides)for(double t:sides)b(s*11,t*5.4,0,1.24,1.25,10,WALL);
            for(double z:{1.21,5.67}){
                b(0,0,z,28,12,.7,IRON);
                for(double y:{-3.61,0.,3.61})link(-12,y,z+2,12,y,z+2,1.43,STEEL,10);
            }
        }else if(n==7){
            for(int j=0;j<4;j++){
                c(1,j%2*3.86-2,j/2*1.83,2.35,1.81,RUBBER,12);
                c(1,j%2*3.86-2,j/2*1.83+1.81,1.4,.1,LINK,12);
            }
        }else if(n==8){
            for(double s:sides)link(s*3,0,0,0,0,9,.38,POST);
            for(int j=0;j<5;j++)rod(at(0,j*.19,8),at(0,j*.19+.21,8),4.51-j*.91,j%2?RED:IVORY,20);
        }else if(n==9){
            to(0,0,0,.81).wreck();
        }else if(n==10){
            b(0,-2.2,0,17,1.03,11,GLASS);
            for(double s:sides)b(s*8.17,0,0,.57,5.43,11,WALL);
            to(0,1).bench(0);b(0,0,10.93,19,8.31,.71,BLUE);
        }else if(n==11){
            c(0,0,0,1.74,4.36,WALL);c(0,0,3.62,2.08,.41,IRON);cap(0,0,4,1.92,1.27,WALL);
            link(-2.71,0,2.33,2.71,0,2.33,.92,REDTILE,10);
        }else{
            for(double x:sides)link(x*3.7,0,0,0,0,5.81,.29,IRON);
            Pivot pan(87,at());
            link(0,-2,5.29,0,2.7,8.66,2.71,SLATES,14);
            link(0,2.67,8.65,0,3.07,8.93,2.41,LIT,14);
        }
    }
    void wreck()const{
        for(double s:sides)chamfer(0,s*6.34,0,27,4.61,4.91,2.26,IRON);
        rim(0,0,2.73,26,15,19.31,13.6,5.21,WALL,3.03);
        c(0,0,7.88,6.81,4.77,POST,10,4.52);
        c(0,0,12.63,3,.21,RECESS);
        for(int j=-2;j<=2;j++)b(j*3.41,4.23,7.66,1.91,3,.47,OXIDE);
    }
    void beach(int n)const{
        if(n==0){
            b(0,0,1.24,10.61,5.6,4.42,REDTILE);
            for(double s:sides)rod(at(s*3.4,2.7,1.57),at(s*3.4,3.44,1.57),1.52,IRON,10);
            b(0,0,5.61,12,6.39,.51,IVORY);c(0,0,5.98,.21,5.51,STEEL);
            c(0,0,11.46,7.88,2.41,AMBER,12,.19);return;
        }
        if(n==1||n==2){
            int count=n==1?2:1;
            for(int j=0;j<count;j++){
                View a=to(count==1?0:j*9.-4,count==1?0:j*5.-2);
                a.c(0,0,0,.18,8.92,POST);
                for(int k=0;k<12;k++){
                    double t=k*TAU/12;
                    face(a.at(0,0,9.1),a.at(5*cos(t),5*sin(t),6.5),a.at(5*cos(t+TAU/12),5*sin(t+TAU/12),6.5),k%2?IVORY:n==2?BLUE:RED);
                }
            }
        }else if(n==3||n==4){
            for(int j=0;j<n-1;j++){
                View a=to((j-1.)*5.4,0,0,j*.07);
                a.b(0,0,0,4.49,13.1,.21,j%2?SAFETY:BLUE);
                for(double s:sides)a.tile(0,s*5.16,.26,4.44,.73,IVORY);
            }
        }else if(n==5){
            for(int j=0;j<9;j++)to(0,0,0,j*4./9).c(0,4.1,0,1.36,1.43,MORTAR,7,.87);
            for(int j=0;j<3;j++)to(0,0,0,j*.59).link(-3,0,.71,3,0,1.17,.54,POST);
            Pivot flame(88,at());
            for(int j=0;j<5;j++)to(0,0,0,j*.8).c(0,1.09,.54,1.34,3+j*.43,j%2?RED:AMBER,7,.11);
        }else{
            double r=n==6?12:n==7?7:5.9,height=n==6?11:n==7?7:8.6;
            c(0,0,0,r,height,WALL,n==8?6:12);
            c(0,0,height,r+1.83,r*.95,SAND,16,.42);
            for(int i=0;i<21;i++)to(0,0,0,i*4./21).link(0,.42,height+r*.95,0,r+1.8,height,.13,POST);
            to(0,r).entrance(0,0,r*.59,height*.78,POST);
        }
    }
