// Cross sections follow the limb, with an inclined cuff and folds beside
// each joint. All measurements use the same local space as the walk rig.
static Ring cloth(V center, double x,double y,double tilt=0,double skew=0){
    Ring r;
    for(int n=0;n<12;n++){
        double a=TAU*n/12, u=cos(a),v=sin(a);
        r.push_back(center+V{u*x,v*y,tilt*u+skew*v});
    }
    return r;
}
static void trousers(double k,int pants,bool plain){
    m.part=k>0?2:3;
    V hip={0,1.24*k,11.4},knee={.83+.7*k,k*1.43,6.13},heel={-.32+1.51*k,k*1.8,1.54};
    auto thigh=[&](double d,double x,double y,double slope=0.){
        return cloth(knee+(hip-knee)*d,x,y,slope,k*.13*sin(d*19));
    };
    shape({thigh(-.12,1.04,1.02),thigh(.04,1.26,1.15,.16),thigh(.12,1.19,1.11,.08),
        thigh(.17,1.32,1.25,-.05),thigh(.29,1.33,1.21,.11),thigh(.67,1.64,1.38),
        thigh(.87,1.65,1.46,.13),thigh(1.08,1.48,1.41)},pants,true);
    if(!plain){
        V pocket=hip*.57+knee*.43+Y*(k*1.31);
        box(pocket,1.78,.58,1.83,SHADE,.29,.19);
        box(pocket+V{0,.14*k,.61},1.82,.48,.59,CANVAS,.19,.13);
        box(pocket+V{0,.36*k,.44},.34,.11,.28,LINK);
    }
    m.part=k>0?4:5;
    auto calf=[&](double d,double x,double y,double slope=0.){
        return cloth(heel+(knee-heel)*d,x,y,slope,.12*k*cos(d*21));
    };
    shape({calf(.2,.81,.77),calf(.285,1.,.91,-.16),calf(.33,1.18,1.04,-.13),
        calf(.41,1.07,.94,.04),calf(.48,1.23,1.13,.08),calf(.56,1.12,1.04,-.06),
        calf(.68,1.19,1.09),calf(.86,1.11,1.02,.14),calf(.96,1.19,1.1,.13),
        calf(1.1,1.03,1.02)},pants,true);
    if(!plain){
        oval(knee+X*.81,{.65,1.04,1.05},LINK,10);
        oval(knee+X*1.03,{.47,.89,.83},SHADE,9);
    }
    // Rounded toe, instep and heel instead of a single cuboid.
    V toe={cos(.125),sin(.125)*k,0}, across=Z.cross(toe);
    auto sole=[&](double z,double cx,double l,double w){
        Ring ring;
        for(int i=0;i<14;i++){
            double a=TAU*i/14.;
            double u=cos(a),v=sin(a),r=pow(pow(abs(u),2.7)+pow(abs(v),2.7),-1./2.7);
            V p=heel+toe*(cx+l*r*u)+across*(w*r*v*(.943+.078*u));
            p.z=z; ring.push_back(p);
        }
        return ring;
    };
    shape({sole(.015,.64,1.61,.87),sole(.185,.66,1.73,.96),sole(.38,.66,1.72,.97)},RUBBER,true);
    shape({sole(.37,.65,1.68,.945),sole(.74,.59,1.66,.938),sole(.98,.46,1.48,.93),
        sole(1.27,.15,1.06,.9),sole(1.81,-.04,.91,.86),sole(2.41,-.03,.96,.89),
        sole(2.64,-.03,.99,.9)},BOOTS,true);
    for(int i=0;i<3;i++){
        V lace=heel+toe*(1.336-i*.157)+Z*(-.404+i*.191);
        rod(lace-across*.47,lace+across*.47,.062,LINK,6);
    }
    shape({sole(2.49,-.03,1.02,.92),sole(2.73,-.03,1.04,.96)},LINK,true);
}
