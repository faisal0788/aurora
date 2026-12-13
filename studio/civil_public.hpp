    void pillars(double width,double height,int count,double radius,int color=CREAM)const{
        for(int j=0;j<count;j++){
            double x=width*(double(j)/(count-1)-.5);
            c(x,0,0,radius*1.39,.59,MORTAR,8);
            c(x,0,.54,radius,height-1.17,color,10,radius*.86);
            b(x,0,height-.68,radius*2.51,radius*2.51,.73,color);
        }
    }
    void portico(double w,double h,bool pediment=true)const{
        stairs(0,0,0,w,6.27,2.14,7,MARBLE);
        pillars(w-2.21,h,clamp(int(w/4.53),4,10),.72);
        b(0,-1.51,h,w,5.83,1.63,MARBLE);
        if(pediment)to(0,-1.53,0,1).ridge(6.88,w+1.18,h+1.63,4.32,CREAM);
        else rails(0,1.3,h+1.77,w,1.51,CREAM,1.7);
    }
    void capitol(double w,double d,int form)const{
        // Executive mansion, neoclassical memorial, museum, state exchange.
        double x=w*.82,y=d*.58;
        double height=form==0?15.83:form==1?20.36:22.17;
        podium(x+5.41,y+11.91,1.56);
        if(form==1){
            View a=to(0,0,1.72);
            a.b(0,0,0,x*.69,y*.69,height,MARBLE);
            for(int j=0;j<4;j++)a.to(0,0,0,j).to(0,(j%2?x:y)*.5).pillars((j%2?y:x)-1.92,height,j%2?8:10,.92,MARBLE);
            a.b(0,0,height,x+2.73,y+2.53,2.81,CREAM);
            a.rim(0,0,height+2.81,x+1.58,y+1.63,x*.79,y*.79,3.74,MARBLE);
            a.b(0,0,height+6.51,x*.79,y*.79,1.13,MORTAR);
            a.stairs(0,y*.5+1.42,-1.71,x*.72,11.47,1.76,7,MARBLE);return;
        }
        View a=to(0,-d*.066,1.76);
        a.blockhouse(x,y,form==0?2:3,3,form==0?11:15,height/(form==0?2:3),MARBLE);
        a.rim(0,0,height+.9,x-.97,y-.94,x*.69,y*.54,3.12,SLATES);
        a.to(0,y*.5+3.57).portico(x*(form==0?.42:.39),height-.74);
        if(form==0){
            for(double s:sides){
                for(double dir:sides){
                    a.b(s*x*.311,dir*y*.273,height+1,1.68,3.11,5.7,MARBLE);
                    a.b(s*x*.311,dir*y*.273,height+6.66,2.12,3.56,.67,CREAM);
                }
                a.b(s*x*.5,0,-.12,x*.172,y*.72,7.37,MARBLE);
                a.b(s*x*.5,0,7.23,x*.176,y*.738,.54,SLATES);
                View wing=a.to(s*x*.586,0,0,-s);
                for(int i=0;i<7;i++)wing.sash((i-3)*y*.088,1.31,2.37,4.44,MARBLE);
                for(int j=-3;j<=3;j++)a.b(s*x*.265,j*3.17,height+4.11,4.21,1.7,.32,MORTAR);
            }
            a.b(0,0,height+4.07,16.38,9.23,.67,MORTAR);
            a.to(0,0,height+4.73).flag(0,13.5);
            for(double s:sides)for(double r:sides)a.b(s*x*.28,r*y*.414,height+2.98,5.16,3.86,1.73,MARBLE);
        }else if(form==2){
            a.c(0,0,height+.41,13.42,8.74,MARBLE,22);
            for(int j=0;j<20;j++){
                V dir=xy(j*TAU/20.);
                a.c(dir.x*13.51,dir.y*13.51,height+3.31,.55,6.14,CREAM,7);
            }
            a.c(0,0,height+9.19,14.53,1.72,CREAM,24);
            a.cap(0,0,height+10.83,13.91,12.27,COPPER,24);
            a.c(0,0,height+22.87,2.77,2.84,MARBLE);
            a.cap(0,0,height+25.66,3.01,2.03,COPPER);
        }else{
            for(double s:sides)a.rim(s*x*.31,0,height+1.3,14,15,9,12,7.7,SLATES);
        }
    }
    void rotunda(double width)const{
        double r=width*.337;
        c(0,0,0,r*1.22,.93,MORTAR,24);
        c(0,0,.89,r*1.19,1.33,CREAM,24);
        c(0,0,2.18,r*.7,13.28,MARBLE,24);
        for(int j=0;j<22;j++){
            V d=xy(j*TAU/22);
            c(d.x*r,d.y*r,2.17,.87,13.47,MARBLE,9,.78);
        }
        c(0,0,15.55,r*1.11,2.45,CREAM,24);
        c(0,0,17.93,r*1.17,.67,MARBLE,28);
        cap(0,0,18.44,r*1.04,7.86,SLATES,28);
        stairs(0,r+1.7,0,r*1.06,6.28,2.17,7);
    }
    void clock(double z,double radius,bool working)const{
        rod(at(0,0,z),at(0,.66,z),radius+.39,POST,20);
        rod(at(0,.62,z),at(0,.87,z),radius,IVORY,20);
        for(int j=0;j<12;j++)pane(.78*radius*sin(TAU*j/12),.94,z-.14+.78*radius*cos(TAU*j/12),.19,.34,INK);
        link(0,1,z,0-.46*radius,1,z+radius*.24,.13,INK,6);
        Pivot clockHand(working?84:0,at(0,1,z));
        link(0,1.04,z,.17*radius,1.04,z+.71*radius,.116,INK,6);
    }
    void turret(double w,double h,int form,int material=BRICK)const{
        bool time=form==1||form==2;
        b(0,0,0,w,w,h,material);
        for(double s:sides)for(double t:sides)
            b(s*w*.47,t*w*.47,0,w*.123,w*.123,h+1.4,form==2?TERRA:MORTAR);
        for(double z:{.14,.68,.96})b(0,0,z*h,w+1.16,w+1.16,.73,CREAM);
        for(int j=0;j<4;j++){
            View a=to(0,0,0,j).to(0,w*.5);
            if(time)a.clock(h*.824,w*.325,j==0||j==2);
            for(int k=0;k<3;k++) {
                double x=(k-1)*w*.21;
                a.pane(x,.14,h*.26,w*.097,h*.29,GLASS);
                a.pane(x,.19,h*.37,w*.116,.31,CREAM);
            }
        }
        if(form==3){
            b(0,0,h,w+1.77,w+1.77,1.67,MORTAR);
            for(int i=0;i<4;i++)for(int j=-2;j<=2;j++)to(0,0,0,i).b(w*j*.21,w*.48,h+1.61,w*.128,1.41,1.8,WALL);
            return;
        }
        double z=h;
        if(form==1||form==2){
            rim(0,0,z,w+1.71,w+1.72,w*.69,w*.69,w*.48,form==1?SLATES:COPPER);
            z+=w*.46;
            b(0,0,z,w*.7,w*.7,w*.44,form==1?CREAM:TERRA);
            for(int i=0;i<4;i++)to(0,0,0,i).pane(0,w*.36,z+.42,w*.51,w*.29,LOUVER);
            z+=w*.42;
        }
        spire(0,0,z,time?w*.84:w+1.5,w*(form==1?1.96:1.55),form==2?COPPER:SLATES);
        for(double s:sides)for(double t:sides)spire(w*s*.47,w*t*.47,h+1.32,w*.14,w*.28,MORTAR);
    }
    void stronghold(double w,double d,int style)const{
        double x=w*.78,y=d*.73;
        int stone=style==3?MORTAR:style==1?TERRA:BRICK;
        podium(x+8,y+9,.9);
        View a=to(0,0,1.1);
        double h=style==0?18.47:style==1?21.33:style==2?28.32:15.21;
        a.blockhouse(x*.9,y*.76,3,3,9,h/3,stone);
        a.ridge(x*.905,y*.771,h+1,6.22,style==1?SLATES:REDTILE);
        for(double s:sides){
            for(double t:sides) {
                double r=style==3?11.4:9.31;
                View tower=a.to(x*s*.426,y*t*.347);
                if(style==1||style==3)tower.turret(r,h*(t>0?1.21:1.43),style==3?3:0,stone);
                else {
                    double hh=h*(t>0?1.42:1.22);
                    tower.c(0,0,0,r*.68,hh,stone,10);
                    tower.c(0,0,hh-.95,r*.73,1.43,CREAM,10);
                    tower.c(0,0,hh+.48,r*.79,13.21,style==2?SLATES:REDTILE,10,.22);
                    for(int i=0;i<5;i++)tower.to(0,0,0,i*.8).pane(0,r*.674,hh-8.31,1.05,5.52,INK);
                }
            }
            if(style==1)for(int j=-3;j<4;j++)a.b(j*x*.081,s*y*.39,0,.97,1.22,h+2.44,MORTAR);
        }
        a.to(0,y*.336).turret(12.01,h+4.37,style==1?0:3,stone);
        a.to(0,y*.336+6.23).entrance(0,0,6.58,8.79,MORTAR,POST);
        if(style==2)a.to(-x*.161,-y*.06,h-1).turret(13.43,17.49,0,WALL);
    }
    void onion(double x,double y,double h,double r,int col)const{
        c(x,y,0,r*.74,h,TERRA,10);
        for(int j=0;j<8;j++){
            View a=to(x,y,0,j*.5);
            a.c(0,r*.72,h*.42,.58,h*.62,CREAM,7);
            a.pane(0,r*.77,h*.57,r*.41,h*.28,INK);
        }
        c(x,y,h-.23,r*.94,1.39,CREAM,14);
        c(x,y,h+1.1,r*.71,r*.59,col,14,r*1.04);
        c(x,y,h+1.1+r*.59,r*1.04,r*.61,col,14,r*.84);
        c(x,y,h+1.1+r*1.2,r*.84,r*.93,col,14,.26);
        for(int j=0;j<10;j++){
            View a=to(x,y,h+1.1,j*.4);
            a.link(0,r*.74,0,0,r*1.04,r*.59,.114,CREAM);
            a.link(0,r*1.04,r*.59,0,r*.84,r*1.2,.114,CREAM);
            a.link(0,r*.84,r*1.2,0,.21,r*2.13,.114,CREAM);
        }
        c(x,y,h+1+r*2.1,.21,2.94,BRONZE,7);
        b(x,y,h+2.93+r*2.1,1.87,.24,.28,BRONZE);
    }
    void cathedral(double w,double d,bool russian)const{
        if(russian){
            podium(w*.79,d*.81,1.71);
            b(0,0,1.71,w*.55,d*.55,13,BRICK);
            onion(0,0,38.47,8.41,BRONZE);
            for(int j=0;j<8;j++){
                V p=xy(j*TAU/8);
                onion(p.x*20,p.y*20,j%2?21.53:26.7,j%2?6.08:7.81,j%3==0?REDTILE:j%3==1?COPPER:BLUE);
            }
            for(int j=0;j<4;j++){
                View wall=to(0,0,0,j).to(0,d*.275);
                for(int k=-2;k<=2;k++){
                    double xpos=k*7.51;
                    wall.pane(xpos,.08,2.57,4.61,7.43,POST);
                    wall.arch(xpos,.17,9.71,4.76,2.33,.23,CREAM,6);
                    for(double s:sides)wall.b(xpos+s*2.56,.16,2.21,.63,.84,8.17,CREAM);
                }
                wall.b(0,.2,12.81,41.68,1.28,.74,CREAM);
            }
            stairs(0,26,0,13.2,10.32,8.41,12);return;
        }
        double x=w*.62,y=d*.81;
        podium(w*.9,d*.94);
        b(0,0,1.22,x,y,23.52,MARBLE);
        to(0,0,0,1).ridge(y+2,x+1.88,24.63,14.77,SLATES);
        for(double s:sides){
            to(x*s*.367,y*.422).turret(14.63,42.1,3,MARBLE);
            for(int j=0;j<7;j++){
                double cy=-y*.413+y*.114*j;
                rim(s*(x*.5+4.94),cy,0,4,2.3,2.56,1.23,15.22,MORTAR);
                link(s*(x*.5+4.94),cy,12.14,s*(x*.5-.53),cy,23,.91,CREAM,5);
                to(s*x*.5,cy+3.9,0,-s).sash(0,8.14,4.61,12.63,MORTAR);
            }
        }
        spire(0,0,35.77,8.02,27.69,SLATES);
        View front=to(0,y*.5+.08);
        rod(front.at(0,0,18.7),front.at(0,.6,18.7),5.28,BLUE,24);
        for(int j=0;j<12;j++)front.link(0,.73,18.7,5.27*cos(TAU*j/12),.73,18.7+5.27*sin(TAU*j/12),.14,CREAM);
        front.entrance(0,1.21,7.41,8.33,MORTAR,POST);
    }
    void kremlin(int piece)const{
        if(piece==0){turret(12.45,35.36,2,TERRA);return;}
        if(piece==1||piece==2){turret(piece==1?13.31:11.27,piece==1?28.71:20.26,0,TERRA);return;}
        View a=to(0,0,0,piece-3);
        a.rim(0,4.6,0,20,5.37,20,3.82,10.44,TERRA);
        a.b(0,4.6,10.43,20,4.32,.69,CREAM);
        a.b(0,2.32,8.76,20,4.56,1.12,MORTAR);
        for(int i=-2;i<=2;i++){
            a.b(i*4,5.82,11.08,2.49,1.49,2.69,TERRA);
            a.pane(i*4,6.93,5.56,1.39,3.78,INK);
        }
    }
    void hall(double w,double d,int style)const{
        if(style==0){
            for(int j=0;j<13;j++){
                double x=(j-6)*w*.067;
                for(double s:sides){
                    V a=at(x-3,s*d*.41),p=at(x+3,s*d*.41),q=at(x+4.91,0,39.74);
                    face(a,p,q,ZINC);face(a,q,at(x,0,3.26),SLATES);
                    link(x-3,s*d*.41,0,x+4.91,0,39.74,.35,CREAM);
                }
            }
            b(0,0,0,w*.81,d*.67,6.2,GLASS);
            return;
        }
        if(style==1){
            podium(w*.91,d*.91,1.2);
            to(0,-d*.31,1.42).blockhouse(w*.89,d*.24,2,3,15,7.43);
            for(double s:sides)to(s*w*.337,0,1.4).blockhouse(w*.21,d*.82,2,3,4,7.43);
            rim(0,7,1.4,30,30,.26,.26,19.82,GLASS);
            for(double s:sides)for(double t:sides)link(s*15,7+t*15,1.4,0,7,21.33,.28,ZINC);
            return;
        }
        if(style==2){
            podium(w*.94,d*.83,1.42);
            for(int i=0;i<5;i++){
                double x=(i-2)*w*.141,h=(i==1||i==2?36:23)-abs(i-2)*1.73;
                double yd=(i%2?1.:-1.)*d*.128;
                View shell=to(x,yd,2.03,i%2?.17:-.13);
                for(double s:sides)for(int j=0;j<9;j++){
                    auto edge=[&](double t){
                        return shell.at(s*11.86*cos(t*1.54),-21.+t*31.22,h*sin(t*1.54));
                    };
                    V p=shell.at(0,19.,0),a=edge(j/9.),q=edge((j+1)/9.);
                    face(a,p,q,MARBLE);
                    beam(a,p,.17,CREAM,5);
                }
                shell.rim(0,-1.8,0,15.51,26.31,10.46,21.73,6.74,GLASS);
                for(int j=-2;j<=2;j++)shell.b(j*2.52,7.54,0,.27,1.91,6.51,ZINC);
                for(double t:sides){
                    shell.link(0,19,0,t*7.44,4.31,5.81,.48,CREAM);
                    shell.link(0,19,0,t*3.17,7.46,7.73,.52,CREAM);
                }
            }
            return;
        }
        // The open concourse in the LA airport pavilion.
        c(0,0,0,16.71,3.88,GLASS,22);
        for(int j=0;j<2;j++)to(0,0,0,j).arch(0,0,1.86,w*.68,24.66,1.27,IVORY,18);
        c(0,0,11.1,9.54,3.97,GLASS,20,14.42);
        c(0,0,15.07,15.11,1.26,CREAM,22);
        cap(0,0,16.33,12.27,2.01,ZINC);
    }
    void chicago()const{
        podium(35,31);
        blockhouse(29,22,2,3,5,6.42,MARBLE);
        to(0,0,12.99).turret(12.83,35.11,0,WALL);
        for(double x:sides)for(double y:sides)to(x*12,y*9).turret(5.73,15.18,3,WALL);
    }
    void crypt(int style)const{
        podium(31,30,1);
        View a=to(0,-2,1.17,style?.5:0);
        a.b(0,0,0,22,20,12.44,WALL);
        a.ridge(24.1,22.65,12.41,style?6.41:4.79,SLATES,style);
        a.to(0,10.11).entrance(0,0,7.31,8.34,MORTAR,IRON);
        a.arch(0,10.94,8.34,8.9,3.04,.62,MORTAR);
        for(double s:sides)a.to(s*9.98,8.72).turret(4.62,12.45,style?3:0,MORTAR);
        a.stairs(0,10.68,-1.17,13,3.84,1.21,4);
        a.b(0,0,16.47,.69,.6,6.39,MORTAR);a.b(0,0,21.08,3.31,.71,.61,MORTAR);
    }
    void roundel()const{
        c(0,0,0,8.42,1.37,MORTAR,16);
        c(0,0,1.32,7.18,1.58,TERRA,16);
        c(0,0,2.88,7.41,.42,CREAM,16);
        c(0,0,3.25,5.93,.11,POST,16);
    }
    void service(int shed)const{
        double w=shed?7.7:13.27,d=shed?8.2:12.72;
        b(0,0,0,w,d,8.36,WALL);
        for(int i=-3;i<=3;i++)b(i*w*.14,d*.5,0,.13,.22,8.24,POST);
        to(0,d*.5).entrance(0,0,shed?4.61:5.77,6.91,POST);
        ridge(w+1.38,d+1.62,8.31,3.45,SLATES);
        if(!shed){
            for(double s:sides)to(s*w*.5,0,0,-s).sash(0,3.52,6.36,3.31,CREAM);
            b(-w*.38,0,7,1.51,1.51,6.63,TERRA);
            b(0,7.66,0,11.37,1.61,.67,POST);
        }
    }
