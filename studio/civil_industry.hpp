    void warehouse(double w,double d,int style)const{
        if(style==2){to(0,0,0,1).warehouse(d,w,1);return;}
        int bays=style==0?3:style==3?1:2;
        double length=d*.76,width=w*.88/bays,h=style==0?19.3:style==3?11.82:13.77;
        podium(w*.94,d*.94,.73);
        for(int j=0;j<bays;j++){
            View a=to((j+.5-.5*bays)*width,-d*.048,.89);
            a.b(0,0,0,width,length,h,style==3?BRICK:WALL);
            a.to(0,0,0,1).ridge(length+1.29,width,h,width*.254,style==3?REDTILE:SLATES);
            a.shutter(0,length*.5+.13,.01,width*.48,h*.72,style==3?POST:LOUVER);
            a.b(0,length*.5+1.41,h*.74,width*.58,3.57,.41,MORTAR);
            for(double s:sides){
                a.b(s*width*.438,length*.5+.49,0,.69,1.41,h,MORTAR);
                View side=a.to(s*width*.5,0,0,-s);
                for(int i=0;i<5;i++)side.sash(length*((i+.5)/5-.5),h*.56,length*.146,h*.28,IRON);
            }
        }
        if(style==0){
            for(double s:sides){
                c(17*s,-d*.416,.87,4.18,43.43,TERRA,14,2.62);
                for(int i=0;i<3;i++)c(17*s,-d*.416,32+i*4.6,3.21-i*.15,1.86,CREAM,14);
                c(17*s,-d*.416,44.31,2.42,.24,INK,14);
            }
            for(double x:{-23.47,0.,23.47}){
                for(double s:sides)for(int j=-2;j<=2;j++){
                    double y=j*9.36;
                    box(at(x+s*4.7,y,23.72),6.18,7.86,.29,GLASS,.088,.07,u*.892-Z*(s*.451),v);
                }
                for(int j=-5;j<=5;j++)for(double s:sides)link(x,j*5.16,25.98,x+s*11.77,j*5.16,20.16,.125,IRON,5);
            }
        }
    }
    void tower(int style)const{
        if(style==0||style==1){
            double r=style==0?6.2:5.36;
            for(int j=0;j<6;j++){
                View a=to(0,0,0,j*4./6);
                a.link(0,r,0,0,r*.71,17,.33,IRON);
                a.link(0,r,1.3,r*.63,r*.42,15.7,.13,POST);
            }
            c(0,0,16.68,r,2.46,IRON,14,r*1.28);
            c(0,0,19.14,r*1.28,8.26,WALL,16);
            for(double z:{20.,26.37})c(0,0,z,r*1.31,.53,IRON,16);
            c(0,0,27.41,r*1.41,3.4,SLATES,16,.31);
            for(double x:sides)b(x*.74,r*1.33,0,.18,.24,28.47,IRON);
            for(int j=0;j<21;j++)b(0,r*1.33,.5+j*1.33,1.56,.3,.16,STEEL);
            return;
        }
        if(style==2||style==3){
            double r=style==2?7.41:5.29,h=style==2?31.44:42.31;
            c(0,0,0,r,h,WALL,16,r*.56);
            for(int j=0;j<3;j++)c(0,0,h*(.16+j*.27),r*(.95-j*.12),h*.08,style==2?REDTILE:IRON,16,r*(.914-j*.12));
            c(0,0,h,r*.88,1.41,IRON,18);c(0,0,h+1.41,r*.55,5.67,GLASS,12);
            for(int j=0;j<8;j++)to(0,0,0,j*.5).c(0,r*.55,h+1.41,.19,5.69,IRON,6);
            c(0,0,h+7,r*.71,3.12,REDTILE,12,.74);
            Pivot head(81,at(0,0,h+3.2));
            b(0,r*.51,h+2.01,3.63,.91,2.47,LIT);
            return;
        }
        int count=style==4?1:2;
        for(int j=0;j<count;j++){
            View a=to(count==2?j*16.18-8.09:0,0);
            a.c(0,0,0,6.78,17.91,WALL,16);
            for(int i=0;i<5;i++)a.c(0,0,1.08+i*3.84,6.88,.27,IRON,16);
            a.cap(0,0,17.9,6.78,4.68,SLATES);
            a.c(0,0,22.45,1.13,1.14,IRON);
            a.b(0,6.74,0,1.98,.36,18.54,ZINC);
        }
        if(count==2)b(0,0,17.39,18.77,1.62,1.54,IRON);
    }
    void bunker(int style)const{
        View a=to(0,0,0,style);
        a.rim(0,0,0,33,29,27,23,7.26,WALL,4.43);
        a.chamfer(0,0,7.26,24.1,21.74,2.7,3.41,INK);
        a.rim(0,0,9.96,30,25,27,22,3.47,MORTAR,3.71);
        for(double s:sides){
            a.b(s*7.14,9.88,7.25,2.77,2.52,2.81,WALL);
            a.b(s*11.17,0,7.25,2.09,4.31,2.79,WALL);
            for(int j=0;j<6;j++)a.b(j*3.89-9.74,s*13.76,0,3.76,2.73,3.6,MORTAR);
        }
        a.c(-6,0,13.41,3.66,.61,IRON,14);
        a.vent(5.46,-2.51,13.41,6.41,5.18,.96);
        a.to(0,-12,0,2).entrance(0,0,4.77,6.26,MORTAR,IRON);
        if(style>=2){a.mast(8.26,5.54,13.36,style==3?15.7:9.21);a.b(2.62,0,13.28,7.84,6.21,3.47,WALL);}
    }
    void tent(int style)const{
        View a=to(0,0,0,style==0?0:style-1);
        double w=style==0?33:style==3?13:15.4,d=style==0?28:14.8;
        a.b(0,0,0,w,d,5.11,WALL);a.ridge(w+1,d+1.31,5.07,4.87,CANVAS,style==3);
        a.pane(0,d*.5+.14,0,4.32,4.87,INK);
        for(double s:sides)for(double t:sides){
            a.link(s*w*.42,t*d*.52,5.18,s*w*.594,t*d*.61,0,.12,POST);
            a.b(s*w*.41,t*d*.5,0,.41,.61,5.62,POST);
        }
        if(style==0)for(int i=-2;i<=2;i++)a.pane(i*5.11,d*.505,2.31,2.44,1.92,GLASS);
    }
    void fuel()const{
        podium(58,56,.74,APRON);
        to(-5,-14,.92).blockhouse(43,18,1,4,7,9.78);
        for(double x:sides){
            b(11*x,8,.89,5.11,15.2,.71,MORTAR);
            c(11*x,8,1.57,.79,10.62,IVORY);
            for(double k:sides){
                b(11*x,8+k*5,1.54,3.23,3.21,5.27,REDTILE);
                pane(11*x,8+k*5+1.67,4.27,2.14,1.48,INK);
                b(11*x,8+k*5,6.72,3.41,3.36,.38,CREAM);
            }
        }
        b(0,8,12.14,42.2,22.76,1.87,BLUE);
        b(0,8,13.97,42.47,22.89,.69,IVORY);
        b(0,8,14.64,42.61,22.98,.5,REDTILE);
        for(double x:sides)b(x*18.77,8,15.14,.39,22.23,.18,IVORY);
        for(int j=-3;j<=3;j++)b(j*4.69,8,15.16,.21,22.03,.11,OXIDE);
        vent(-15,-16,11.41,8,5);
        vent(-5,-16,11.41,8,5);
        for(double x:sides)for(double t:sides)tile(x*11+t*5.44,8,1.01,.26,14.17,IVORY);
        b(22,20,.91,.78,1,17.67,IRON);
        b(22,20,14.21,9.72,1.63,6.12,BLUE);
        mark(22,20.91,15.31,7.02,3.77,IVORY,3);
    }
    void retail(double w,double d,int style)const{
        double x=w*.79,y=d*.61,h=style==2?16.3:10.6;
        podium(w*.95,d*.89,.62,APRON);
        View a=to(0,-d*.117,.8);
        a.blockhouse(x,y,1,4,max(4,int(x/6)),h);
        a.b(0,y*.5+2,h-2.16,x+1.8,5.37,2.48,style%2?REDTILE:BLUE);
        a.mark(0,y*.5+4.73,h-1.74,x*.59,1.55,CREAM,7);
        a.vent(-x*.21,-y*.21,h+1,7,5);
        if(style==2){
            a.b(0,y*.5,h-3.73,9.16,5.28,22.12,TERRA);
            for(int j=0;j<6;j++)a.pane(0,y*.5+2.77,h-1.12+j*2.78,4.37,1.76,LIT);
            a.b(0,y*.5+3,7.63,x*.44,9.92,3.98,IVORY);
        }else if(style==3){
            for(double s:sides)a.b(s*x*.33,y*.5+3,.16,.87,.87,h,IRON);
            a.b(0,y*.5+4,h-1.59,x,13.62,.81,SLATES);
        }else if(style==0||style==5||style==7){
            a.to(0,y*.51).awning(0,h-2.61,x*.92,4.26,style==0?VINE:style==5?TERRA:BLUE);
            if(style==5){
                a.lift(-x*.25,y*.23,h+.94,11.97,7.49,5.81);
                a.to(-x*.31,y*.5).entrance(0,0,5.81,6.76,BLUE);
                a.to(x*.31,y*.5).entrance(0,0,5.81,6.76,REDTILE);
                for(double s:sides)a.c(s*x*.22,y*.5+3.82,.1,.29,h-1.1,CREAM,8);
            }
            if(style==7)a.ridge(x*.44,y*.86,h+1.1,5.72,REDTILE);
        }else if(style==8||style==9){
            a.c(0,0,h+1,x*.21,3.17,BRONZE,18);
            a.c(0,0,h+4.1,x*.23,2.31,POST,18);
            a.cap(0,0,h+6.4,x*.22,6.71,SAND,18);
            if(style==9)for(double s:sides)a.c(s*4.61,0,h+11.73,1.36,6.41,POST,8,.33);
        }else{
            a.lift(x*.21,-y*.17,h+1.41,11.8,9.21,5.83);
            if(style==4)a.c(-x*.33,0,h+1.2,4.91,3.77,CREAM,12);
        }
        for(int j=-2;j<=2;j++)tile(j*w*.13,d*.339,.82,.3,d*.14,IVORY);
    }
    void movie(int kind)const{
        if(kind==2||kind==3){
            // The two adjoining panels in the hillside lettering.
            const char* word=kind==2?"HOLLY":"WOOD";
            int n=strlen(word);
            View f=to(0,0,0,-.13);
            for(int j=0;j<n;j++){
                View a=f.to((j+.5-n*.5)*10,0,j*.76);
                a.b(0,-.6,-j*.76,1.06,.71,16+j*.76,IRON);
                a.link(0,-.63,10.32,0,-5.1,-j*.76,.34,IRON);
                char k=word[j];
                if(k=='Y'||k=='W'){
                    for(double s:sides)a.link(s*4,0,16,k=='W'?s*2:0,0,k=='W'?2:8,1,IVORY);
                    if(k=='Y')a.b(0,0,1,1.8,1.29,7.9,IVORY);
                    else for(double s:sides)a.link(s*2,0,2,0,0,10,1,IVORY);
                }else{
                    a.b(-3.3,0,1,1.81,1.61,15,IVORY);
                    if(k!='L')a.b(3.3,0,k=='D'?3:1,1.81,1.61,k=='D'?11:15,IVORY);
                    if(k=='H')a.b(0,0,7,6,1.61,1.82,IVORY);
                    else a.b(0,0,1,6.99,1.61,1.82,IVORY);
                    if(k=='O'||k=='D')a.b(0,0,14,7,1.61,1.82,IVORY);
                }
            }
        }else if(kind==4){
            for(int j=0;j<6;j++){
                View a=to(0,-j*4.37,0);
                a.arch(0,0,0,66.-j*4,28.-j*1.73,1.39,CREAM,20);
                for(int k=0;k<20;k++){
                    auto p=[&](int t,double shift){return a.at((33-j*2-shift*2)*cos(TAU*t/40),-4.37*shift,(28-j*1.73-shift*1.73)*sin(TAU*t/40));};
                    quad(p(k,0),p(k+1,0),p(k+1,1),p(k,1),MORTAR);
                }
            }
            b(0,-15.21,0,67,33,.81,POST);
        }else if(kind==5||kind==6){
            View a=to(0,0,0,kind==5?.11:-.11);
            for(int i=0;i<14;i++){
                a.b(0,i*4.67-31,0,48,4.67,1+i*.68,MORTAR);
                for(int j=-1;j<=1;j++)a.b(j*15.48,i*4.67-31,1+i*.68,14,2.35,1.71,POST);
            }
        }else{
            View a=to(0,0,0,1);
            double w=kind==0?71.2:46.,h=kind==0?23.:16.;
            for(double s:sides)a.b(s*w*.31,0,0,1.37,1.43,13.47,IRON);
            a.b(0,0,11.29,w,1.84,h,SLATES);
            a.pane(0,.98,12.14,w-2.51,h-1.86,kind==0?IVORY:WALL);
            if(kind==1)a.mark(0,1.14,14.21,w*.82,h*.64,CREAM,8);
        }
    }
    void cosmic(int style)const{
        if(style==0){
            for(int k=0;k<4;k++){
                View a=to(0,0,0,k);
                a.link(0,6,7.46,0,14,1.26,.46,STEEL);
                a.c(0,14,0,3.41,1.19,BRONZE,9);
            }
            c(0,0,6,10,8.36,BRONZE,8);c(0,0,14.3,8.73,8.45,ZINC,8,5.91);
            pane(0,8.17,16,3.54,3.11,GLASS);mast(-3,1,22.7,8.92);
        }else if(style==1){
            podium(56,69);
            c(0,0,1,18,3.61,IRON,20);
            c(0,0,4.61,9.31,55,WALL,16);
            c(0,0,59.61,9.31,17.24,IVORY,16,.32);
            for(double s:sides)c(s*13.31,0,4.41,4.19,37.53,CREAM,12,2.7);
            for(double s:sides)for(double t:sides)b(-19+3*s,t*3.,0,.89,.93,68,POST);
            for(int j=0;j<12;j++)b(-19,0,j*6.,7.81,7.81,.72,IRON);
        }else{
            podium(68,52,.93,APRON);c(0,0,1.06,19,3.14,IRON,22);
            c(0,0,4.16,16.8,.81,GLASS,24);
            for(int k=0;k<4;k++){
                View a=to(0,0,0,k);
                a.c(0,19.46,1,3.82,9.36,STEEL,12);
                a.c(0,19.46,10.33,3.44,1.68,style==2?SIGNAL:INK);
            }
            if(style==2){
                c(0,0,4.97,7.94,7.61,WALL);
                cap(0,0,12.54,7.28,6.54,GLASS);
                Pivot spin(81,at());
                for(int i=0;i<5;i++)to(0,0,0,i*.8).arch(0,0,6.2,24.58,17.73,.56,COPPER,14);
            }
        }
    }
    void fountain()const{
        c(0,0,0,14.7,1.87,MARBLE,24);
        c(0,0,1.86,13.51,.11,WATER,24);
        c(0,0,1.87,2.41,4.57,MORTAR,12);
        c(0,0,6.41,2.54,2.21,MARBLE,16,6.83);
        c(0,0,8.57,6.21,.19,WATER,20);
        Pivot water(85,at());
        for(int k=0;k<10;k++){
            View a=to(0,0,0,k*.4);
            for(int j=0;j<6;j++)a.link(0,5.7+j,8.72-.19*j*j,0,6.7+j,8.72-.19*(j+1)*(j+1),.137,WATER,5);
        }
        c(0,0,8.59,.84,5.26,WATER,8,.27);
    }
    void extras(int n)const{
        if(n==0){
            for(double x:sides)for(double y:sides)c(x*4.21,y*4.16,0,.39,6.43,POST,8);
            b(0,0,6.33,13,12,.71,POST);
            b(0,-1,7,9,7.78,5.86,WALL);
            pane(0,2.96,8.64,7.45,3.61,GLASS);
            ridge(12.41,11.21,12.81,3.61,REDTILE);
            stairs(0,4,0,4.31,6,6.61,9,POST);
        }else if(n==1){
            chamfer(0,0,0,22.1,19.47,5.73,1.17,MORTAR);
            rim(0,0,5.6,18.2,16.43,9.64,8.21,26.1,WALL,2.7);
            rim(0,0,31.68,13.7,10.4,24.31,18.52,3.94,IRON,2.19);
            rim(0,0,35.6,24.31,18.52,28.22,21.12,7.22,GLASS,3.16);
            chamfer(0,0,42.81,29.16,22,1.62,3.11,CREAM);
            mast(-6,3,44.4,7.66);
            c(3,0,44.36,.62,3.39,IRON);
            Pivot spin(81,at(3,0,47.79));
            b(3,0,47.41,11.31,1.43,2.32,LOUVER);
        }else if(n==2){
            b(0,0,0,52,12,7.61,MARBLE);
            for(int j=-4;j<=4;j++)pane(j*5.49,6.05,2.31,4.09,3.31,INK);
            for(double s:sides)rim(s*20,0,7.61,11,12,7.46,12,3.28,MARBLE);
        }else if(n==3){
            podium(113,76);
            to(0,-10,1.4).blockhouse(77,33,3,1,13,6.36,MORTAR);
            for(double s:sides) {
                to(s*43,4,1.4).blockhouse(15,58,2,3,3,6.8,WALL);
                to(s*44,23,1.4).turret(8.71,23.6,3,MORTAR);
            }
            to(0,24,1.4).rails(0,0,0,76,6.47,IRON,1.72);
            c(-34,-18,17,2.87,22.8,POST,12,2.2);
        }else if(n==4){
            b(0,0,0,55,34,12.4,WALL);
            for(int j=-2;j<=2;j++)b(j*10.,17,10.6,9.91,1.68,4.76-abs(j)*1.3,WALL);
            to(0,17.2).entrance(0,0,7.28,7.64,CREAM,POST);
            arch(0,17.71,13.4,12.37,4.43,1.71,WALL);
            for(double s:sides)for(double t:{9.,17.})c(s*t,18,0,.61,11.3,CREAM,8);
        }else{
            to(0,0,0,1).tower(0);
            for(int i=0;i<4;i++)to(0,0,0,i).turret(8.44,18.12,0,MARBLE);
        }
    }
