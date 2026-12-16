// Canine rigs use the quadruped skeleton, with two independent ear pivots.
// X points down the muzzle. Dimensions are in the same units as the paw solver.
static void canine(int id,AUBeast b){
    const bool north=id==AU_P_DOG||id==AU_P_YDOG;
    const bool harness=id==AU_P_YDOG||id==AU_P_YADOG;
    const int base=north?(harness?FIELD:GREY):(harness?KHAKI:DUN);
    const int cape=north?(harness?INDIGO:NAVY):COAL;
    const int pale=north?CHALK:(harness?FOG:FLAX);
    const double l=b.length,z=b.hip,w=b.girth;
    bind(AU_CHEST);
    // High loin, swept abdomen, deep brisket and a sloping croup.
    size_t start=m.v.size();
    body({{-l-.27,z-.32,.39,.84},{-l,z-.17,.59*w,1.81},
          {-.86*l,z-.06,.86*w,2.48},{-.70*l,z+.31,.96*w,2.78},
          {-.49*l,z+.61,.85*w,2.58},{-.30*l,z+.69,.76*w,2.24},
          {-.12*l,z+.51,.79*w,2.51},{.14*l,z+.23,.93*w,3.04},
          {.32*l,z+.21,w,3.42},{.49*l,z+.19,1.007*w,3.61},
          {.65*l,z+.22,.96*w,3.68},{.82*l,z+.30,.88*w,3.44},
          {.95*l,z+.57,.66*w,2.67},{1.04*l,z+.9,.37*w,1.59},
          {1.075*l,z+1.12,.36,.55}},base,24);
    coat(start,pale,[&](V p){return z-p.z-1.92+.35*cos(p.x*.7);});
    coat(start,cape,[&](V p){
        double u=p.x/l;
        return p.z-z+(north?-.54:1.03)-3.6*pow(u+.15,2)+.18*sin(3*p.x+p.y);
    });
    // The ruff overlaps the shoulder and jaw throughout head tracking.
    start=m.v.size();
    curve({{{l*.45,0,z+.82},w*.94},{{l*.68,0,z+1.48},w*1.046},
           {{l*.83,0,z+2.7},w*.885},{{l*.98,0,z+3.75},w*.706},
           {{l+1.21,0,z+4.37},w*.54}},base,1.19,18);
    coat(start,pale,[&](V p){return p.x-l+.66-.45*(p.z-z-2.32);});
    coat(start,cape,[&](V p){return p.z-z-2.5-(p.x-l*.51)*.87;});
    for(double s:sides){
        for(int n=0;n<4;n++){
            V a={l*.79-.63*n,s*w*(.61+.058*n),z+3.52-.51*n};
            curve({{a,.61},{a+V{-.52,s*.26,-.49},.55},
                    {a+V{-1.42,s*.44,-1.06-.13*(n%2)},.054}},n<2?cape:base,.79,8);
        }
    }
    V axis=V{.75,0,.68}.unit(),at={l*.85,0,z+2.86};
    double band=.86*w+.214;
    rod(at-axis*.64,at+axis*.67,band+.042,COFFEE,22,band-.08);
    rod(at-axis*.53,at+axis*.54,band+.07,TEAM,22,band-.046);
    for(double s:sides){
        V buckle=at+Y*(s*(band+.012));
        box(buckle,.78,.17,.82,BRONZE,.09,.05);
        box(buckle+Y*(s*.086),.47,.12,.51,COFFEE,.08,.04);
        if(harness){
            // Two contoured saddle packs, each secured above the running joints.
            V pad={.18,s*w*.94,z+.83};
            box(pad,4.43,.74,2.27,INDIGO,.36,.16);
            box(pad+Y*(s*.38),3.66,.36,1.59,NAVY,.17,.107);
            box(pad+Y*(s*.577),2.73,.09,.59,TEAM,.04,.021);
            for(double x:{-1.23,1.39}){
                strip({x,s*w*.84,z+1.42},{x,s*.66,z+3.6},.49,.28,COAL);
                box(pad+V{x,s*.619,-.18},.38,.173,1.26,STEEL,.08,.04);
            }
        }
    }
    if(harness){
        box({.36,0,z+3.41},3.67,2.62,.68,INDIGO,.32,.17);
        for(int i=0;i<(north?1:2);i++){
            V p={north?.41:1.07-i*1.46,0,z+3.83};
            pip(p,{north?1.52:.61,1.068,.52},TEAM,12);
            pip(p+Z*.29,{north?.89:.37,.61,.29},VIOLET);
        }
    }
    const double x=l+1.41,h=z+4.16,snout=north?3.72:4.32;
    bind(AU_HEAD);
    start=m.v.size();
    body({{x-2.46,h-.34,.91,1.06},{x-1.86,h-.15,1.58,1.71},
          {x-1.14,h,1.91,2.11},{x-.36,h+.04,2.01,2.157},
          {x+.34,h,1.943,1.966},{x+1.04,h-.12,1.724,1.656},
          {x+1.61,h-.22,1.421,1.278},{x+2.09,h-.39,1.059,.87},
          {x+2.46,h-.46,.81,.608}},base,22);
    coat(start,north?pale:COFFEE,[&](V p){
        double u=p.x-x;
        return h-p.z+.12+1.42*exp(-1.64*pow(u-.91,2))+.23*u-.28*abs(p.y);
    });
    if(north)coat(start,cape,[&](V p){
        return p.z-h-1.18-1.21*(p.x-x)+1.57*exp(-2.1*p.y*p.y);
    });
    for(double s:sides){
        for(int j=0;j<3;j++){
            V cheek={x+.1-.31*j,s*(1.36+.078*j),h-.49+.39*j};
            curve({{cheek,.67},{cheek+V{-.8,.235*s,-.31},.63},
                   {cheek+V{-1.87-.14*j,.51*s,-1.21},.06}},j<2?pale:base,.77,8);
        }
        // Almond eyes set under the brow, with one small reflected highlight.
        V eye={x+1.29,1.44*s,h+.365};
        pip(eye,{.42,.274,.285},COAL,10);
        pip(eye+V{.125,s*.128,.012},{.229,.171,.195},north?ICE:MUSTARD);
        pip(eye+V{.193,s*.189,0},{.154,.119,.157},COAL);
        pip(eye+V{.282,s*.267,.068},{.054,.055,.057},CHALK,6);
        curve({{{x+.73,s*1.582,h+.972},.116},{{x+1.14,s*1.484,h+.793},.154},
               {{x+1.62,s*1.20,h+.638},.08}},north?FOG:base,.65,8);
        // Concave triangular pinna with an inset warm lining.
        bind(s>0?AU_FRONT:AU_SIDES);
        double rise=north?2.36:3.12;
        V ear={x-.54,s*1.14,h+1.42};
        vector<Ring> rings;
        for(double t:{0.,.22,.48,.72,.92,1.}){
            Ring ring;
            for(int j=0;j<14;j++){
                double a=TAU*j/14.,r=1.-.943*pow(t,1.46);
                double hollow=max(0.,cos(a))*(1.-abs(sin(a)))*.277;
                ring.push_back(ear+V{-.47*t+r*(.721*cos(a)-hollow),s*t*(north?.76:.55)+r*.91*sin(a),rise*t});
            }
            rings.push_back(ring);
        }
        loft(rings,north?cape:COFFEE);
        curve({{ear+V{.436,0,.21},.64},{ear+V{.344,s*.24,.39*rise},.52},
               {ear+V{-.237,s*.48,.86*rise},.054}},north?KHAKI:BROWN,.32,10);
        bind(AU_HEAD);
    }
    body({{x+1.07,h-.27,1.19,.93},{x+1.97,h-.4,1.215,.873},
          {x+snout-.71,h-.55,.974,.688},{x+snout,h-.585,.803,.536}},north?pale:COFFEE,16);
    pip({x+snout,0,h-.34},{.54,.862,.482},COAL,12);
    for(double s:sides){
        pip({x+snout+.417,.412*s,h-.324},{.122,.181,.118},RUBBER,7);
        cord({x+1.49,1.113*s,h-.879},{x+snout-.14,s*.736,h-1.043},.103,COAL,.074);
    }
    bind(AU_ACCENT);
    body({{x+.37,h-1.024,.96,.65},{x+1.19,h-1.202,1.128,.614},
          {x+2.3,h-1.383,.993,.386},{x+snout-.64,h-1.372,.751,.295},
          {x+snout-.23,h-1.278,.48,.154}},north?pale:COFFEE);
    pip({x+2.46,0,h-1.073},{1.34,.914,.21},COAL,10);
    if(!north)pip({x+3.02,0,h-1.077},{.758,.484,.16},PINK,10);
    for(int i=0;i<4;i++){
        double s=i%2?-1.:1.,f=i<2?1.:-1.;
        V hip={f*b.span,.55*s*w,z},knee=hip+V{-.12*z*f,.195*s*w,-.47*z};
        V foot=hip+V{.03*z*f,.229*s*w,-.91*z};
        bind(i);
        // Broad haunch, forward stifle, narrow hock. Keep both ends buried
        // in their adjacent volumes when the lower leg folds underneath.
        start=m.v.size();
        curve({{hip+V{-.28*f,-.05*s,2.09},.38},{hip+V{-.41*f,.07*s,1.51},.89},{hip+V{-.29*f,.18*s,.58},1.14},
               {hip+V{-.44*f,.22*s,-.92},1.13},{interpolate(hip,knee,.698),.947},
               {knee,.72},{knee-Z*.31,.53}},base,i<2?1.29:1.76,14);
        if(north)coat(start,pale,[&](V p){return z-p.z-2.114+.317*sin(p.x*2);});
        bind(10+i);
        V mid=interpolate(knee,foot,.52)+V{i<2?.32:-.81,0,.114};
        curve({{knee+Z*.32,.54},{knee,.692},{mid,.526},
               {interpolate(mid,foot,.7),.414},{foot,.465},{foot-Z*.22,.34}},north?pale:base,1.04,12);
        bind(auPaw(i));
        V pad={foot.x+.17,foot.y,.544};
        pip(pad,{.951,.727,.524},north?pale:base,12);
        for(int k=-1;k<=1;k++){
            V toe={foot.x+1.-.115*abs(k),foot.y+.399*k,.31};
            pip(toe,{.574,.309,.289},north?pale:base,9);
            cord(toe+X*.387,toe+V{.644,0,-.168},.109,COAL,.031);
        }
    }
    bind(AU_TAIL);
    if(north){
        curve({{{-l+.77,0,z+1.32},.855},{{-l-.83,.09,z+1.416},1.082},
               {{-l-2.07,.18,z+2.58},1.239},{{-l-2.366,.253,z+3.666},1.179}},base,1.17,14);
        bind(AU_FAN);
        curve({{{-l-2.37,.25,z+3.22},1.10},{{-l-2.16,.36,z+4.48},1.196},
               {{-l-1.34,.39,z+5.44},1.121},{{-l+.13,.43,z+5.823},.992},
               {{-l+1.574,.42,z+5.54},.667},{{-l+2.737,.32,z+4.883},.113}},pale,1.07,14);
    }else{
        curve({{{-l+1.071,0,z+1.46},.734},{{-l-.86,.146,z+.68},.815},
               {{-l-1.972,.314,z-.946},1.127},{{-l-2.86,.46,z-2.58},1.108}},base,1.25,14);
        bind(AU_FAN);
        curve({{{-l-2.52,.44,z-2.09},.975},{{-l-2.94,.47,z-2.76},1.101},{{-l-3.58,.652,z-3.947},1.006},
               {{-l-4.99,.779,z-4.725},.833},{{-l-6.57,.762,z-4.98},.18}},base,1.238,14);
        coat(m.solids[m.solids.size()-2],cape,[&](V p){return -l-4.183-p.x+.132*cos(4*p.z);});
    }
}
