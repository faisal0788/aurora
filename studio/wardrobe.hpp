// Additional costumes for the specialist and civilian rigs. Each item follows
// the same joint as the surface beneath it. Bind space uses Z up and X forward.
#pragma once
static void sash(double s,int fabric,int edge,double width=.57){
    bind(AU_CHEST);
    V a={1.66,1.66*s,12.28},b={2.43,0,16.18},d={1.39,-1.94*s,18.88};
    strip(a,b,width,.38,fabric);
    strip(b,d,width,.4,fabric);
    strip(interpolate(a,b,.52)+X*.14,interpolate(a,b,.69)+X*.14,width+.12,.24,edge);
    strip(d,{-1.66,-1.81*s,17.5},width,.34,fabric);
}
static void neckerchief(int cloth,int edge,double width=2.43){
    bind(AU_CHEST);
    jacket({{17.91,1.88,width-.36,.31,.3},{18.57,2.13,width,.25,.34},
            {19.37,1.8,width-.21,.16,.35},{19.64,1.22,1.65,.14,.3}},cloth);
    for(double s:sides)cord({2.36,0,17.6},{1.55,1.67*s,18.71},.155,edge);
    pip({2.16,0,18.13},{.51,.53,.671},cloth);
    bind(AU_TAIL);
    strip({-1.28,.87,18.84},{-2.31,1.54,15.61},1.27,.4,cloth);
    strip({-2.24,1.49,15.93},{-2.37,1.54,15.46},1.3,.44,edge);
}
static void satchel(double s,int fabric,int edge){
    bind(AU_HIPS);
    V p={-.15,2.57*s,11.32};
    tab(p,2.94,1.36,2.78,fabric,.36);
    tab(p+V{0,.16*s,.72},3.07,1.53,1.34,edge,.23);
    tab(p+Y*(.76*s),.44,.48,1.67,COFFEE);
    tab(p+Y*(.98*s),.59,.17,.54,BRONZE);
}
static void cuffs(int id,int color,int edge){
    for(double s:sides){
        double w=auWidth(id);
        V knee={.83+.70*s,s*1.418*w,6.13},heel={-.32+1.51*s,s*1.868*w,1.54};
        bind(sidePart(AU_LSHIN,s));
        cord(interpolate(knee,heel,.24),interpolate(knee,heel,.63),1.04,color,.919);
        cord(interpolate(knee,heel,.24),interpolate(knee,heel,.33),1.11,edge,1.08);
        for(int n=0;n<3;n++){
            V a=interpolate(knee,heel,.378+n*.099)+X*.93;
            cord(a-Y*.31,a+Y*.31,.078,edge);
        }
    }
}
static void travelPack(int fabric,int strap,int piping){
    bind(AU_CHEST);
    tab({-2.61,0,15.41},2.65,4.81,5.43,fabric,.73);
    tab({-3.71,0,14.59},1.28,3.92,2.72,strap,.41);
    tab({-3.69,0,15.73},1.47,4.02,.56,piping);
    for(double s:sides){
        V a={-3.87,1.57*s,17.69},b={-1.12,1.76*s,18.77};
        strip(a,b,.56,.38,strap);
        strip(b,{1.63,1.73*s,18.51},.57,.43,strap);
        tab({-4.02,1.49*s,16.46},.41,.44,2.52,strap);
        tab({-4.2,1.49*s,16.65},.29,.63,.63,piping);
    }
}
static void feltHat(int crown,int band,double size){
    bind(AU_HEAD);
    jacket({{22.11,2.26*size,2.17*size,.17},{22.38,2.44*size,2.39*size,.19},
            {22.53,2.32*size,2.32*size,.19}},crown);
    jacket({{22.32,1.95,1.76,.07},{23.17,1.83,1.72,.04},
            {23.92,1.53,1.44,-.17},{24.08,1.33,1.21,-.21}},crown);
    jacket({{22.49,2.01,1.81,.06},{22.98,1.94,1.8,.05}},band);
}
static void tailoring(int coat,int piping,int pin){
    bind(AU_CHEST);
    for(double s:sides){
        V a={2.05,.59*s,14.24},b={1.79,1.87*s,18.56};
        strip(a,b,.97,.53,coat);
        cord(a+X*.25,b+X*.21,.115,piping);
        strip({1.75,1.47*s,18.76},{2.2,1.86*s,17.37},.88,.39,piping);
    }
    tab({2.12,1.38,16.77},.36,1.08,.31,pin);
    for(int i=0;i<3;i++)pip({2.34,0,14.15+i*.83},{.178,.169,.16},pin);
}
static void brushedHair(int dye,int edge,bool bob){
    bind(AU_HEAD);
    for(int i=0;i<7;i++){
        double t=(i-3)/3.;
        curve({{{1.38,t*1.04,22.12-.37*abs(t)},.31},
               {{.93,t*1.23+.27,22.91-.74*t*t},.486},
               {{-.36,t*1.25+.1,23.02-.74*t*t},.55},
               {{-1.63,t*1.13,22.51-.41*t*t},.37},
               {{-1.83,t*.88,bob?19.48:21.37},.12}},i==1?edge:dye,.89,9);
    }
    if(bob)for(double s:sides)
        curve({{{.37,1.32*s,22.09},.61},{{-.34,1.38*s,20.72},.7},
               {{-.13,1.32*s,19.33},.391}},dye,.84);
}
static void snowGear(int id,Costume c){
    double w=auWidth(id);
    bind(AU_CHEST);
    for(int i=0;i<4;i++){
        double h=12.04+1.41*i,b=2.24+.039*i;
        jacket({{h,b-.36,2.68,.12},{h+.61,b,2.93,.16},{h+1.26,b-.12,2.76,.16},
                {h+1.46,b-.38,2.62,.14}},c.coat,w);
    }
    strip({2.28,0,12.25},{2.53,0,17.87},.27,.24,c.trim);
    neckerchief(c.trim,c.coat);
    mantle(id,c.coat,c.trim,1.41);
    cuffs(id,c.pants,c.trim);
    bind(AU_HEAD);
    for(double s:sides)pip({-.19,1.69*s,21.34},{.95,.66,1.13},c.trim,10);
    if(c.hat==WINTER){
        pip({-.31,.04,23.85},{.71,.71,.72},c.trim,10);
        jacket({{21.96,2.06,1.91,.13},{22.5,2.04,1.84,.13}},c.trim);
    }
}
static void regalia(int id,Costume c){
    flaredCoat(c.coat,c.trim,3.28);
    tailoring(c.coat,c.trim,Gilt);
    for(double s:sides){
        bind(sidePart(AU_LARM,s));
        tab({.16,3.01*s,18.61},2.57,1.98,.67,c.trim,.38);
        for(int n=-2;n<=2;n++)cord({n*.43,s*3.82,18.59},{n*.43,s*4.12,17.69},.148,Gilt);
    }
    bind(AU_HEAD);
    jacket({{22.63,2.31,2.12,.22},{23.34,2.58,2.29,.33},{23.68,2.29,2.06,.27}},c.coat);
    pip({2.56,0,22.92},{.265,.44,.487},Gilt);
    if(id==AU_P_RMNV)neckerchief(WINE,Gilt);
}
static void fieldSuit(int id,Costume c){
    bool space=id==AU_P_LUNR,haz=id==AU_P_WEEDGUY;
    int edge=space?int(FOG):haz?int(COAL):int(INDIGO);
    int glass=space?int(ArcGlass):haz?int(Serum):int(Lens);
    mantle(id,c.coat,TEAM,1.67);
    cuffs(id,edge,c.coat);
    bind(AU_CHEST);
    tab({2.43,0,16.13},1.51,3.42,2.31,edge,.35);
    tab({3.18,0,16.32},.21,2.84,1.31,COAL);
    for(int i=-1;i<=1;i++)tab({3.32,i*.71,16.39},.19,.46,.68,i?glass:int(ICE));
    for(double s:sides){
        V a={1.91,1.35*s,15.2},b={1.39,2.71*s,13.44},q={-2.63,2.36*s,14.72};
        curve({{a,.27},{{2.67,1.89*s,14.28},.29},{b,.34},{{-.41,2.93*s,13.37},.32},{q,.28}},edge);
        cord(a,a+V{.52,.56*s,-.55},.411,STEEL);
        cord(q-Z*1.3,q+Z*3.7,1.02,edge);
        cord(q+Z*2.85,q+Z*3.54,1.1,c.coat);
        pip(q+Z*3.73,{1.,1.,.78},STEEL);
    }
    if(space){
        bind(AU_HEAD);
        pip({.31,0,21.59},{2.39,2.3,2.51},CHALK,16);
        pip({1.52,0,21.44},{1.69,2.32,1.987},BRONZE,16);
        pip({1.78,0,21.48},{1.57,2.18,1.81},ArcGlass,18);
        for(double s:sides){
            cord({.2,1.68*s,21.46},{.2,2.49*s,21.46},1.03,FOG);
            cord({.2,2.41*s,21.46},{.2,2.65*s,21.46},.68,TEAM);
        }
        tab({1.38,0,23.69},1.22,1.42,.73,FIELD);
        tab({2.04,0,23.68},.26,.89,.39,LIGHT);
    }else if(!haz)faceplate(glass);
}
static void specialist(int id,Costume c){
    if(id==AU_P_SNIPE){
        // Layered leaf cape with a broken outline, bound to the existing cloak.
        bind(AU_TAIL);
        for(int j=0;j<21;j++){
            double a=1.31+3.66*j/20.,u=cos(a),v=sin(a),r=3.7+.57*cos(j*2.);
            V root={1.43*u,2.23*v,19.19};
            curve({{root,.39},{{2.68*u,3.32*v,18.46},.916},
                {{r*u,4.21*v,17.21-.89*sin(j*2.7)},.79},
                {{(r+.34)*u,4.58*v,14.61+1.38*cos(4*j)},.078}},j%3==0?OLIVE:j%3==1?MOSS:FOREST,.7,8);
        }
        bind(AU_HEAD);
        jacket({{21.69,2.42,2.18,.27},{22.02,2.53,2.25,.16},
                {23.29,1.83,1.77,-.12},{23.76,1.19,1.4,-.21}},FOREST);
        for(int j=0;j<12;j++){
            double a=TAU*j/12.;
            cord({1.25*cos(a),1.43*sin(a),23.25},{2.36*cos(a)+.22,2.21*sin(a),21.89+.44*cos(j*4)},.43,j%2?MOSS:KHAKI,.072);
        }
        cuffs(id,FOREST,KHAKI);
    }else if(id==AU_P_PTROOP||id==AU_P_YURIPR){
        bool throne=id==AU_P_YURIPR;
        highCollar(Velvet,Gilt,throne?21.2:20.56);
        mantle(id,INDIGO,VIOLET,1.55);
        if(!throne)flaredCoat(INDIGO,VIOLET,3.62);
        bind(AU_CHEST);
        for(double s:sides){
            V p={-1.92,3.17*s,18.55},q={-2.64,(throne?4.48:3.52)*s,throne?25.67:21.58};
            cord(p,q,.56,Velvet,.24);
            cord(q-Z*.73,q,.41,Gilt);
            pip(q,{.43,.46,.83},Lens,10);
        }
        if(throne){
            bind(AU_HIPS);
            for(int j=0;j<10;j++){
                double a=TAU*j/10.;
                V p={4.99*cos(a),4.99*sin(a),3.29};
                pip(p,{.63,.63,.85},Gilt);
                pip(p+Z*.33,{.51,.51,.83},Lens);
            }
        }
    }else if(id==AU_P_CTECH){
        flaredCoat(CHALK,TEAL,3.18);
        tailoring(CHALK,ICE,BLUE);
        satchel(1,TEAL,CHALK);
        bind(AU_HEAD);
        hardhat(ICE,TEAL);
    }else if(id==AU_P_TANY){
        brushedHair(BROWN,COPPER,false);
        sash(1,COFFEE,BRONZE,.73);
        satchel(-1,DUN,COFFEE);
        cuffs(id,FIELD,COFFEE);
        bind(AU_HEAD);
        jacket({{21.91,1.87,1.68,.15},{22.41,1.91,1.71,.18}},TEAM);
    }else if(id==AU_P_BORIS){
        roll(18.37,OLIVE,COFFEE);
        neckerchief(BERRY,COFFEE);
        mantle(id,FOREST,KHAKI,1.41);
        cuffs(id,FIELD,COFFEE);
        bind(AU_HEAD);
        pip({.17,-.46,22.98},{2.31,2.27,1.04},WINE,14);
        pip({2.22,.48,22.87},{.24,.34,.38},Gilt);
        for(double s:sides)cord({1.89,s*.71,20.57},{1.9,s*.23,19.51},.31,COFFEE,.42);
    }else if(id==AU_P_TERROR){
        neckerchief(CHALK,BLUE);
        satchel(-1,COFFEE,BROWN);
        travelPack(DUN,COFFEE,AMBER);
    }else fieldSuit(id,c);
}
static void beachwear(int id,Costume c){
    bool life=id==AU_P_CIVBBP||id==AU_P_CIVBTM;
    if(id==AU_P_CIVBF){
        bind(AU_HIPS);
        jacket({{8.17,2.36,3.51,-.13,.29},{10.14,1.87,2.66,.01,.16},{12.38,1.71,2.23}},TEAL);
        jacket({{8.15,2.43,3.59,-.13,.29},{8.61,2.31,3.47,-.13,.29}},CHALK);
        feltHat(FLAX,BERRY,1.44);
    }else{
        sash(1,life?int(CHALK):int(FOG),c.pants,.91);
        if(life){
            // Rolled towel with two contrasting woven bands.
            bind(AU_CHEST);
            V a={-.2,2.54,18.71},b={2.31,1.94,13.57};
            curve({{{-2.37,1.59,14.77},.77},{a,.97},{{1.74,2.04,17.96},.93},{b,.79}},c.trim,.75);
            cord(b,b+Z*.42,.83,c.pants);
        }else travelPack(TEAL,BLUE,CHALK);
    }
    if(id!=AU_P_CIVBFM){bind(AU_HEAD);eyewear(WINDOW);}
}
static void creatureSuit(int id,Costume c){
    bool wolf=id==AU_P_WWLF;
    for(double s:sides){
        bind(sidePart(AU_LARM,s));
        pip({.23,3.42*s,17.64},{1.93,1.64,1.71},c.hair);
        bind(AU_HEAD);
        for(int j=0;j<4;j++){
            V a={.22-.53*j,s*1.31,21.31-.23*j};
            cord(a,a+V{-1.,s*1.11,-1.67},.85,j%2?BROWN:COFFEE,.11);
        }
        pip({2.41,.77*s,21.47},{.43,.41,.301},wolf?int(AMBER):int(COAL));
    }
    bind(AU_CHEST);
    pip({1.22,0,16.38},{1.93,3.41,3.05},wolf?BROWN:DUN,12);
}
static double wardrobe(int id,Costume c){
    switch(id){
    case AU_P_SNIPE:case AU_P_PTROOP:case AU_P_YURIPR:case AU_P_LUNR:
    case AU_P_CTECH:case AU_P_CCOMAND:case AU_P_CIVAN:case AU_P_WEEDGUY:
    case AU_P_TANY:case AU_P_BORIS:case AU_P_TERROR:
        specialist(id,c);break;
    case AU_P_SPY:
        flaredCoat(NAVY,COAL,3.06);
        tailoring(NAVY,FIELD,BERRY);
        feltHat(NAVY,COAL,1.11);
        break;
    case AU_P_SSRV:case AU_P_PRES:
        tailoring(c.coat,FIELD,id==AU_P_PRES?int(BERRY):int(IVORY));
        brushedHair(c.hair,id==AU_P_PRES?FOG:COFFEE,false);
        if(id==AU_P_SSRV){
            bind(AU_HEAD);
            cord({.32,1.38,21.19},{1.79,1.26,20.29},.12,COAL);
            pip({.16,1.51,21.08},{.5,.34,.64},COAL);
        }else flaredCoat(NAVY,NAVY,2.96);
        break;
    case AU_P_VLADIMIR:case AU_P_PENTGEN:case AU_P_RMNV:regalia(id,c);break;
    case AU_P_CIV1:case AU_P_CIV2:
        brushedHair(c.hair,id==AU_P_CIV1?COFFEE:RUST,id==AU_P_CIV2);
        if(id==AU_P_CIV1)travelPack(KHAKI,COFFEE,BRONZE);
        else{sash(-1,BROWN,FLAX);satchel(-1,BROWN,COFFEE);}
        break;
    case AU_P_CIV3:
        hardhat(MUSTARD,MUSTARD);satchel(1,DUN,COFFEE);
        for(double s:sides){
            bind(AU_CHEST);
            strip({1.53,s*1.84,18.91},{1.94,s*1.48,12.42},.73,.52,AMBER);
            tab({1.92,s*1.68,16.54},.61,.93,.69,CHALK);
        }
        break;
    case AU_P_CIVA:feltHat(FLAX,FOREST,1.36);neckerchief(FOREST,KHAKI);break;
    case AU_P_CIVC:neckerchief(PINK,CHALK);sash(1,COFFEE,BROWN);satchel(1,DUN,BROWN);break;
    case AU_P_CIVB:case AU_P_CIVSF:case AU_P_CIVSTM:case AU_P_CIVSFM:snowGear(id,c);break;
    case AU_P_CIVBBP:case AU_P_CIVBF:case AU_P_CIVBTM:case AU_P_CIVBFM:beachwear(id,c);break;
    case AU_P_EINS:
        tailoring(IVORY,FOG,TEAL);flaredCoat(CHALK,FOG,3.21);
        bind(AU_HEAD);
        for(double s:sides)for(int i=0;i<6;i++){
            V a={1.-.437*i,1.19*s,22.19};
            cord(a,a+V{-.43,(1.19+.39*sin(i*3.31))*s,.37+.66*cos(i*2.)},.64,CHALK,.19);
        }break;
    case AU_P_MUMY:
        sash(-1,FLAX,CHALK,1.32);
        neckerchief(KHAKI,CHALK);
        bind(AU_HEAD);
        for(double s:sides)pip({1.97,.55*s,21.15},{.22,.33,.16},Serum);
        break;
    case AU_P_WWLF:case AU_P_JOSH:creatureSuit(id,c);break;
    case AU_P_ARND:mantle(id,COAL,FIELD,1.46);brushedHair(COAL,FIELD,false);sash(-1,FIELD,STEEL);break;
    case AU_P_CLNT:feltHat(DUN,COFFEE,1.32);neckerchief(RUST,COFFEE);sash(1,BROWN,BRONZE);break;
    case AU_P_STLN:neckerchief(FOREST,KHAKI);sash(-1,OLIVE,DUN);travelPack(FOREST,BROWN,KHAKI);break;
    default:return 1.;
    }
    // Lids share the existing facial controller. Goggles and braid rigs
    // keep their own attachments and never receive the blinking joint.
    if(auFacialRig(id)){
        for(double s:sides){
            bind(AU_HEAD);
            pip({1.84,.547*s,21.204},{.096,.216,.105},FLAX);
            pip({1.923,.526*s,21.202},{.086,.133,.124},COFFEE);
            cord({1.971,.27*s,21.433},{1.68,.967*s,21.531},.098,c.hair,.064);
            bind(AU_ACCENT);
            pip({1.562,.543*s,21.487},{.179,.348,.198},c.skin);
        }
    }
    return c.hat==PILOT?1.06:c.hat==APE||c.hat==WOLF?1.115:1.137;
}
