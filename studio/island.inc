// Small deterministic renderer fixture. Coordinates are isometric, in the
// host's logical viewport. No scenario, save, or play state is modified.
static unsigned seed=6723;
static double rnd01(void){seed=seed*1664525u+1013904223u;return (seed>>8)*(1./16777216.);}
static unsigned channel(double c){return (unsigned)(255*fmax(0,fmin(1,c)));}
static double shore(double x,double y){
    return 291.-x*.49+y+10*cos(x*.014)+3*sin(x*.059)+1.5*sin((x+y)*.143)+2*cos(y*.076);
}
static void putModel(int id,double x,double y,double s,double z,double yaw){
    Actor *a=live+live_count++;
    *a=(Actor){.model=id,.role=id>=80?4:id>=50?2:id>=30?1:0,
        .x=x,.sx=x,.sy=y,.y=y,.color=21,.id=(int)(3000+rnd01()*70000),
        .scale=s,.vertical=z,.a=yaw,.b=yaw+.033,.build=1,.health=1};
}
static void island(uint32_t *p,int w,int h,int k){
    sceneX=386;sceneY=1125;
    for(int j=0;j<h*k;j++)for(int i=0;i<w*k;i++){
        double x=i*1./k,y=j*1./k,s=shore(x,y)+2.3*(rnd01()-.5),a=x+2*y,b=x-2*y;
        double t=sin(.017*a)+.68*cos(.022*b)+.58*sin(.041*x-.018*y)+.37*cos(.11*b)+.21*sin(.44*b);
        double brightness=t*.038+.063*(rnd01()-.5);
        double r=.37+brightness,g=.477+brightness,blue=.228+brightness;
        if(s<60+9*t+5*rnd01() || x>.001&& a>2016+15*t) {
            double u=fmax(0,fmin(1.,(74+9*t-s)/38)); if(x+2*y>2016+15*t)u=1.;r+=u*(.761+brightness-r);g+=u*(.656+brightness-g);blue+=u*(.504+brightness-blue);
            if(s<15)r-=.094,g-=.056;
        }else if((a>575&&a<1520&&b>-726&&b<209) && (fabs(a-938)<104||fabs(b+40)<96||fabs(a-1356)<131||fabs(b+397)<69)){
            r=.58+.3*brightness;g=.56+.3*brightness;blue=.523+.3*brightness;
        }
        if(s<0){
            double l=exp(s*.022),foam=.57*exp(s*.19);
            r=.104+.17*l+foam;g=.234+.36*l+foam;blue=.33+.362*l+foam;
        }
        p[i+j*w*k]=(channel(r)<<16)|(channel(g)<<8)|channel(blue);
    }
    live_count=0;
    putModel(50,389,360,2.165,2.165,0);
    putModel(57,369,162,1.94,1.91,0);
    putModel(56,585,275,2.07,2.,0);
    putModel(58,190,239,1.46,1.52,0);
    putModel(53,264,438,1.14,1.19,0);
    putModel(53,438,531,1.16,1.3,0);
    putModel(63,774,229,.84,.73,0);
    putModel(63,48,337,.84,.73,0);
    putModel(63,820,369,.85,.72,0);
    putModel(63,286,510,.81,.73,0);
    for(int j=0;j<5;j++){
        double a=1.495+j*.024;
        putModel(j==1||j==3?7:0,735-j*63,344+j*31,j%2?.74:.884,j%2?.743:.835,a);
    }
    for(int j=0;j<3;j++)putModel(30,735-j*46,401+23*j,.932,1.044,1.37+j*.19);
    putModel(30,115,297,.932,1.044,1.64);putModel(30,92,277,.932,1.044,2.03);putModel(30,134,280,.932,1.044,1.29);
    putModel(30,526,402,.932,1.044,1.85);
    for(int i=0;i<241;i++){
        double x=1100*rnd01(),y=685*rnd01(),a=x+2*y,b=x-2*y;
        double t=shore(x,y);
        if(t<28||x+2*y>2060)continue;
        if(a>422&&a<1630&&b>-781&&b<397)continue;
        if(b>382&&y<260&&rnd01()<.677)continue;
        int palm=t<130||x>765||rnd01()>.57;
        double s=1.05+1.04*rnd01();
        if(!palm)s*=.88;
        putModel(palm?82+i%2:81,x,y,s,s*(1.13+.45*rnd01()),0);
    }
    putModel(82,683,155,1.63,2.21,0);putModel(83,750,139,1.51,1.94,0);
    putModel(82,596,122,1.22,1.68,0);putModel(83,520,214,1.23,1.39,0);
    putModel(83,880,303,1.82,2.35,0);putModel(82,204,405,.98,1.64,0);
    putModel(81,253,134,1.07,1.57,0);putModel(81,123,159,.74,1.16,0);
}
