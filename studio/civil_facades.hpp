    // Local +Y is the street front. A window uses two recessed layers
    // and a projecting frame, allowing a view from all four streets.
    void sash(double x,double z,double a,double h,int trim=CREAM,int glass=GLASS,bool crossbar=true)const{
        pane(x,.094,z,a,h,trim);
        pane(x,.156,z+.24,a-.46,h-.42,glass);
        if(crossbar){
            pane(x,.203,z+h*.60,a-.29,.16,trim);
            pane(x,.221,z+.14,.15,h-.28,trim);
        }
        b(x,.26,z-.21,a+.41,.6,.26,trim);
    }
    void entrance(double x,double z,double width,double h,int trim=CREAM,int door=INK)const{
        b(x,.27,z,width+.68,.61,h+.37,trim);
        pane(x,.62,z,width,h,door);
        for(double s:sides){
            pane(x+s*width*.243,.66,z+h*.28,width*.37,h*.57,GLASS);
            pane(x+s*width*.094,.71,z+h*.27,.115,h*.24,BRONZE);
        }
        b(x,.35,z+h+.34,width+1.42,1.58,.38,trim);
        b(x,.76,z,width+1.33,1.54,.28,MORTAR);
    }
    void awning(double x,double z,double w,double depth,int trim=REDTILE,int stripe=IVORY)const{
        int n=max(5,int(w/.97)|1);
        for(int i=0;i<n;i++){
            double left=x+w*(double(i)/n-.5),r=left+w/n;
            int col=i%2?stripe:trim;
            quad(at(r,0,z),at(left,0,z),at(left,depth,z-.85),at(r,depth,z-.85),col);
            pane((r+left)*.5,depth,z-1.38,w/n,.54,col);
        }
    }
    void lift(double x,double y,double z,double w,double d,double h,int mat=WALL)const{
        b(x,y,z,w,d,h,mat);
        b(x,y,z+h,w+.45,d+.42,.42,LOUVER);
        shutter(x,y+d*.5+.07,z+.28,w*.61,h*.72,IRON);
    }
    void ridge(double width,double depth,double z,double rise,int mat=SLATES,bool hip=false)const{
        double dx=width*.5,dy=depth*.5;
        if(hip){
            rim(0,0,z,width,depth,width>depth?width-depth+.22:.32,width>depth?.32:depth-width+.22,rise,mat);
            return;
        }
        auto side=[&](double x){
            return Ring{at(x,-dy,z),at(x,dy,z),at(x,0,z+rise)};
        };
        shape({side(-dx),side(dx)},mat);
        b(0,0,z+rise-.14,width+.18,.41,.31,mat);
        b(0,0,z-.31,width,depth,.39,CREAM);
        for(double s:sides) {
            link(s*dx,-dy,z,s*dx,0,z+rise,.22,CREAM);
            link(s*dx,dy,z,s*dx,0,z+rise,.22,CREAM);
        }
    }
    void wall(double span,double h,int floors,int bays,int style,bool main=false,int sequence=0)const{
        double pitch=span/bays,storey=h/floors;
        bool modern=style==1||style==4||style==6;
        int trim=style==0||style==7?MORTAR:modern?ZINC:CREAM;
        for(int level=0;level<floors;level++){
            double floor=level*storey;
            if(style==4||style==6||style==1){
                pane(0,.088,floor+storey*.14,span-.64,storey*(style==6?.56:.74),GLASS);
                for(int j=1;j<bays;j++)pane(pitch*(j-bays*.5),.154,floor+storey*.14,style==1?.51:.2,storey*.75,trim);
            }else for(int j=0;j<bays;j++){
                if(!level&&main&&abs(j-(bays-1)*.5)<.65)continue;
                double x=pitch*(j+.5-bays*.5),bottom=floor+storey*.216;
                double wide=pitch*(style==2?.44:style==3?.53:style==0?.57:.65),tall=storey*.594;
                int glass=((j+3*level+sequence*3)%17==1)?LIT:GLASS;
                pane(x,.08,bottom-.17,wide+.35,tall+.42,trim);
                pane(x,.129,bottom,wide,tall,glass);
                pane(x,.168,bottom+tall*.63,wide,.17,INK);
                if(style!=2)pane(x,.19,bottom,.17,tall,trim);
                if(style==5||style==7||style==3||!level){
                    if(level==0||style==7)b(x,.27,bottom-.31,wide+.54,.6,.27,trim);
                    else pane(x,.29,bottom-.28,wide+.54,.27,trim);
                    if(style==5&&level==1&&main){
                        auto voussoir=[&](double angle,double r){
                            return at(x+((wide+.36)*.5+r)*cos(angle),.23,bottom+tall+.23+(.63+r)*sin(angle));
                        };
                        for(int l=0;l<6;l++){
                            double a=TAU*l/12,b=TAU*(l+1)/12;
                            quad(voussoir(a,0),voussoir(b,0),voussoir(b,.23),voussoir(a,.23),trim);
                        }
                    }
                    if(style==7&&level>0){
                        pane(x-wide*.5-.36,.21,bottom,.55,tall,POST);
                        pane(x+wide*.5+.36,.21,bottom,.55,tall,POST);
                    }
                }
            }
            if(level&&style!=2&&style!=4)b(0,.21,floor-.29,span+.32,.62,.35,trim);
            if((style==6&&level)||(style==5&&(level==1||level==floors-1))){
                b(0,1.1,floor-.24,span-.18,2.25,.31,trim);
                int railing=style==6?CREAM:IRON;
                b(0,2.13,floor+1.69,span-.32,.23,.19,railing);
                int n=max(4,int(span/1.44));
                for(int k=0;k<n;k++)pane((span-.61)*(double(k)/(n-1)-.5),2.16,floor,.19,1.74,railing);
            }
        }
        if(style==2||style==3||style==4)for(int j=0;j<=bays;j++) {
            double x=(span-.78)*(double(j)/bays-.5);
            b(x,.24,0,style==4?.27:.77,.79,h+.44,style==2?WALL:trim);
            if(style!=4)b(x,.38,h-1.57,1.07,1.02,1.38,trim);
        }
        if(main){
            double width=clamp(pitch*1.21,3.51,9.3);
            entrance(0,0,width,storey*.74,trim);
            if(style==5||style==7)awning(0,storey*.93,width+2.37,2.57,style==7?TERRA:VINE);
            if(style==4||style==6||style==2){
                b(0,1.77,storey*.88,width+4.84,4.21,.31,trim);
                for(double s:sides)c(s*(width*.5+1.72),3.27,0,.18,storey*.88,POST,8);
            }
        }
    }
    void blockhouse(double w,double d,int floors,int style,int bays,double step=6.5,int material=-1,bool doors=true)const{
        double h=floors*step;
        int mat=material>=0?material:style==0?BRICK:WALL;
        int trim=style==1||style==4?IRON:CREAM;
        b(0,0,0,w,d,h,mat);
        int opposite=max(2,int(round(bays*d/w)));
        for(int k=0;k<4;k++){
            double len=k%2?d:w;
            to(0,0,0,k).to(0,(k%2?w:d)*.5).wall(len,h,floors,k%2?opposite:bays,style,!k&&doors,k);
        }
        b(0,0,h,w+.87,d+.87,.57,trim);
        b(0,0,h+.57,w,d,.19,TAR);
        parapet(w,d,h+.71,.92,mat,.64);
        if(style==2||style==3||style==5){
            b(0,0,h-1.12,w+1.02,d+1.02,.47,trim);
            for(double s:sides)for(double r:sides)b(s*(w*.5-.36),r*(d*.5-.36),.04,1.32,1.32,h,trim);
        }
    }
    void office(double w,double d,int floors,int style,int bays,int plan,int roof,double turn=0)const{
        if(turn!=0){
            to(0,0,0,turn).office(d,w,floors,style,bays,plan,roof);
            return;
        }
        double pitch=style==0?6.22:style==5?7.19:style==6?6.38:6.61;
        double x=w*.864,y=d*.823,z=1.19;
        podium(w*.975,d*.966,1);
        View top=to(0,0,z);
        if(plan==1||plan==4){
            int podiumLevels=plan==1?1:2;
            top.blockhouse(x,y,podiumLevels,style,bays,pitch);
            z+=podiumLevels*pitch+.75;
            x*=plan==1?.837:.718;y*=plan==1?.86:.738;
            top=to(0,plan==4?-d*.065:0,z);
            top.blockhouse(x,y,floors-podiumLevels,style,bays-1,pitch,-1,false);
        }else if(plan==2||plan==3){
            double s=plan==2?1.:-1.;
            int wingLevels=max(1,floors-2);
            top.to(-s*x*.301,-y*.16).blockhouse(x*.386,y*.65,wingLevels,style,max(2,bays*2/5),pitch);
            top=top.to(s*x*.198,0);
            x*=.603;
            top.blockhouse(x,y,floors,style,max(3,bays*3/5),pitch);
        }else top.blockhouse(x,y,floors,style,bays,pitch);
        double upper=(floors-(plan==1?1:plan==4?2:0))*pitch+.74;
        top=top.to(0,0,upper);
        if(roof==1||roof==2){
            double height=roof==1?5.93:8.12;
            top.rim(0,0,.21,x,y,x*.74,y*.68,height,roof==1?SLATES:COPPER);
            top.b(0,0,height+.22,x*.74,y*.68,.33,TAR);
            for(int j=0;j<bays;j++){
                double xp=(j+.5-bays*.5)*x*.76/bays;
                top.b(xp,y*.445,.6,2.89,y*.104,3.88,CREAM);
                top.pane(xp,y*.498,1.2,1.96,2.77,GLASS);
                top.b(xp,y*.444,4.35,3.51,y*.126,.33,SLATES);
            }
            top.lift(-x*.21,-y*.22,height+.53,5.4,4.81,3.31,MORTAR);
        }else if(roof==3){
            top.rim(0,0,.18,x*.71,y*.72,x*.53,y*.54,3.62,MORTAR);
            top.lift(0,0,3.71,x*.43,y*.44,5.4);
            top.mast(0,0,9.1,8.88);
        }else if(roof==4){
            top.lift(-x*.26,y*.22,.18,x*.31,y*.26,3.26);
            top.c(x*.23,-y*.21,0,3.49,6.73,POST,14);
            top.c(x*.23,-y*.21,6.69,3.79,2.61,SLATES,14,.17);
            for(double z:{1.1,5.6})top.c(x*.23,-y*.21,z,3.61,.31,IRON,14);
            top.vent(0,0,.21,5,4);
        }else if(roof==5) {
            top.cap(0,0,.3,min(x,y)*.337,5.46,GLASS,16);
            top.ring(0,0,.59,min(x,y)*.338,.36,MORTAR,16);
        }else{
            top.lift(-x*.23,-y*.21,.18,x*.34,y*.34,3.64,MORTAR);
            for(int j=-1;j<=1;j++)top.vent(x*.245,j*y*.226,.18,x*.19,y*.156);
            if(style==1||style==4)top.mast(-x*.21,-y*.21,4.16,8.72);
        }
    }
    void villa(double w,double d,int floors,int style,int gable,int trim=CREAM,double turn=0)const{
        if(turn){
            to(0,0,0,turn).villa(d,w,floors,style,gable,trim);return;
        }
        double x=w*.772,y=d*.664,h=floors*7.11;
        int roof=style==1?REDTILE:style==2?COPPER:SLATES;
        int color=style==0?BRICK:WALL;
        podium(x+2.17,y+4.43,.83);
        View a=to(0,-1.71,1.01);
        a.b(0,0,0,x,y,h,color);
        for(int j=0;j<4;j++){
            double len=j%2?y:x;
            View f=a.to(0,0,0,j).to(0,(j%2?x:y)*.5);
            int n=max(3,int(len/7.67)|1);
            for(int row=0;row<floors;row++){
                for(int k=0;k<n;k++){
                    double t=(k+.5-n*.5)*len/n;
                    if(j==0&&k==n/2&&row==0)continue;
                    f.sash(t,row*7.11+1.65,len*.51/n,3.96,trim,((row+k+j)%9==0)?LIT:GLASS);
                }
                if(row>0)f.b(0,.07,row*7.11-.14,len+.51,.48,.32,trim);
            }
            if(j==0){
                f.entrance(0,0,3.61,5.57,trim,POST);
                f.b(0,2.27,0,x*.58,4.71,.67,POST);
                f.b(0,2.31,5.67,x*.61,4.77,.68,roof);
                for(double s:sides){
                    f.b(x*s*.269,4.34,.6,.46,.46,5.1,trim);
                    f.rails(x*s*.193,4.21,.61,x*.16,1.8,trim,1.24);
                }
                f.stairs(0,4.4,-1,5.91,3.61,1.77,4);
            }
        }
        if(gable==1||gable==3)a.to(0,0,0,1).ridge(y+2,x+1.81,h,5.84,roof,gable==3);
        else a.ridge(x+1.93,y+2.03,h,6.24,roof,gable==2);
        if(style==1||style==3||style==4){
            double rr=min(x,y)*.183;
            double t=(gable==1||gable==2?-1.:1.)*(x*.5-rr*.8);
            a.c(t,y*.39,0,rr,h+2,color,8);
            for(int k=0;k<5;k++){
                View tower=a.to(t,y*.39,0,(k-2)*.5+.25).to(0,rr*.923);
                for(int j=0;j<floors;j++)tower.sash(0,j*7.11+1.62,rr*.52,4.31,trim);
            }
            a.c(t,y*.39,h+2,rr+.52,style==4?9.64:6.22,roof,8,.19);
        }
        if(style==2||style==4){
            double offset=style==2?-.20:.12;
            View bay=a.to(x*offset,y*.37,h,1);
            bay.ridge(y*.47,x*.27,0,5.01,roof);
            a.b(x*offset,y*.52,h-.21,x*.17,3.21,1.84,trim);
            a.pane(x*offset,y*.52+1.73,h,2.17,1.53,GLASS);
        }
        if(gable==0){
            for(double s:sides)for(double t:sides){
                double yy=s*y*.24,xx=t*x*.225;
                box(a.at(xx,yy,h+3.66),5.3,3.54,.21,SLATES,.14,.11,X,{0,.91,-s*.414});
                box(a.at(xx,yy,h+3.86),4.73,2.83,.18,GLASS,.11,.07,X,{0,.91,-s*.414});
            }
        }
        a.b(-x*.31,-y*.21,h-1.18,2.16,2.59,8.27,TERRA);
        a.b(-x*.31,-y*.21,h+7.08,2.67,2.97,.63,MORTAR);
        for(double s:sides){
            a.b(s*x*.5,y*.5,0,.47,.49,h,trim);
            a.b(s*x*.5,-y*.5,0,.47,.49,h,trim);
        }
    }
    void trailer(double w,double d,int direction)const{
        if(direction){to(0,0,0,1).trailer(d,w,0);return;}
        double x=w*.877,y=d*.733;
        b(0,0,0,x-.77,y-1.2,1.82,IRON);
        b(0,0,1.74,x,y,7.31,WALL);
        b(0,0,4.73,x+.17,y+.17,1.33,BLUE);
        rim(0,0,9,x+.74,y+.57,x-.81,y-.4,.97,ZINC);
        for(int i=0;i<2;i++){
            auto f=to(0,0,0,i*2).to(0,y*.5);
            for(double s:sides)f.sash(x*.27*s,4.54,6.07,2.97,ZINC);
            if(!i){f.entrance(0,1.74,3.32,5.98);f.stairs(0,.67,0,4.1,2.68,1.73,4);}
        }
        vent(-x*.29,0,10,5.7,4.41);
        mast(x*.35,0,9.97,5.8);
    }
    void medina(double w,double d,int floors,int doors,int canopy,int turn)const{
        View a=to(0,0,0,turn);
        double x=w*.693,y=d*.611,h=floors*6.34;
        a.blockhouse(x,y,floors,7,doors,6.34);
        a.parapet(x,y,h+.8,1.26,WALL);
        double dx=turn%2?-x*.24:x*.24;
        a.lift(dx,-y*.19,h+1,x*.33,y*.37,4.12);
        if(canopy==1||canopy==3){
            a.cap(dx,-y*.19,h+5.16,min(x,y)*.141,5.31,canopy==1?COPPER:CREAM);
            a.awning(x*.28,h*.27,7,3.32,TERRA);
        }else a.vent(-dx,-y*.19,h+1.07,6.21,3.51);
        if(canopy>=2){
            View wing=a.to(-dx,y*.46);
            wing.b(0,0,0,x*.42,y*.45,6.27,WALL);
            wing.b(0,0,6.27,x*.45,y*.49,.64,CREAM);
            wing.to(0,y*.226).entrance(0,0,4.39,5.29,SLATES);
            wing.to(0,y*.226).awning(0,5.61,x*.4,3.31,VINE);
            wing.rails(0,y*.21,7.03,x*.41,2.13,IRON);
        }
        if(canopy==4){
            a.c(dx,y*.26,h-1.14,3.76,12.51,WALL,10);
            a.c(dx,y*.26,h+11.33,4.34,.63,CREAM,10);
            a.cap(dx,y*.26,h+11.96,3.55,3.26,COPPER);
        }
    }
