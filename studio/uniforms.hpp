// Uniform pieces use the same rest pose as the body underneath. In particular,
// sleeves and gauntlets belong to the moving arm and hand, not the chest.
#pragma once
using accent::ArcGlass;
using accent::Serum;
using accent::Lens;
using accent::Velvet;
using accent::Gilt;
static void mantle(int id,int fabric,int piping,double size){
    for(double k:sides){
        bind(sidePart(AU_LARM,k));
        V a={.51,k*2.919*auWidth(id),17.66};
        pip(a+Z*.19,{size,size*.91,size*.86},fabric,10);
        cord(a-Z*.56,a-Z*.19,size*.923,piping);
    }
}
static void roll(double h,int cloth,int bands){
    bind(AU_CHEST);
    V p={-3.23,0.,h};
    cord(p-Y*3.21,p+Y*3.21,1.16,cloth);
    for(double k:sides){
        cord(p+Y*(k*1.81),p+Y*(k*2.26),1.246,bands);
        cord(p+Y*(k*3.18),p+Y*(k*3.29),.79,bands);
    }
}
static void flaredCoat(int cloth,int edge,double width){
    bind(AU_HIPS);
    jacket({{9.46,2.71,width,-.41,.29},{10.15,2.55,width-.12,-.27,.2},
            {12.67,2.1,2.91,.03,.08}},cloth);
    jacket({{9.45,2.77,width+.04,-.41,.29},{9.86,2.73,width+.01,-.33,.25}},edge);
    jacket({{11.91,2.34,3.16,-.1},{12.74,2.3,3.09,-.02}},COFFEE);
    pip({2.28,0.,12.37},{.23,.62,.43},Gilt);
}
static void faceplate(int lens){
    bind(AU_HEAD);
    pip({1.47,0.,21.37},{1.,1.99,1.09},COAL,12);
    pip({1.71,0.,21.45},{.89,1.88,.71},lens,12);
    cord({2.51,-.49,21.78},{2.51,.77,21.78},.083,ICE);
}
static void hardhat(int crown,int brim){
    bind(AU_HEAD);
    jacket({{21.92,2.38,2.08,.34},{22.19,2.63,2.16,.36}},brim);
    jacket({{22.16,2.08,1.99,.22},{23.04,1.95,1.9,.17},{23.71,1.26,1.35,.08},
            {23.81,.65,.83,.06}},crown);
    strip({-1.36,0.,23.57},{1.66,0.,23.57},.56,.65,crown);
}
static void highCollar(int fabric,int edge,double h){
    bind(AU_CHEST);
    for(double k:sides){
        V base={2.42,k*.17,15.58},peak={-.99,k*3.4,h};
        strip(base,peak,1.69,1.1,fabric);
        cord(base+X*.52,peak+X*.78,.23,edge,.37);
        cord({-2.,k*1.24,17.},{-1.01,k*3.67,h+.24},1.38,fabric,.27);
    }
    pip({2.89,0.,16.02},{.43,.74,.92},Lens);
}
static double uniform(int id){
    switch(id){
    case AU_P_E1:
        bind(AU_HEAD);
        jacket({{21.76,2.36,2.05,.28},{21.98,2.42,2.14,.29},{22.24,2.08,2.,.13}},TEAM);
        jacket({{22.2,2.15,2.08,.16},{22.49,2.07,2.01,.16}},IVORY);
        pip({2.25,0.,22.65},{.21,.55,.52},TEAM);
        roll(18.96,KHAKI,COFFEE);
        mantle(id,FOG,TEAM,1.56);
        bind(AU_CHEST);
        for(double k:sides)strip({2.27,k*1.56,13.24},{1.58,k*2.16,18.86},.73,.59,KHAKI);
        return 1.22;
    case AU_P_GGI:
        mantle(id,NAVY,IVORY,2.06);
        faceplate(SIGNAL);
        jacket({{21.93,2.27,2.11,.26},{22.77,2.15,1.93,.22},{23.49,1.53,1.48,.04}},TEAM);
        jacket({{22.29,2.27,2.17,.21},{22.61,2.23,2.11,.22}},NAVY);
        for(double k:sides)pip({.26,k*2.03,21.55},{1.15,.53,1.13},ICE);
        bind(AU_CHEST);
        jacket({{17.87,2.31,3.12},{19.67,2.39,2.82}},NAVY);
        jacket({{19.32,2.48,2.91},{19.77,2.45,2.89}},ICE);
        break;
    case AU_P_JUMPJET:
        faceplate(WINDOW);
        mantle(id,ICE,TEAM,1.68);
        bind(AU_CHEST);
        for(double k:sides){
            V tip={-6.,k*6.11,22.16};
            strip({-2.53,k*2.41,15.71},tip,2.14,.79,TEAM);
            strip({-3.31,k*2.62,18.97},tip,1.24,.92,IVORY);
            cord({-3.87,k*2.49,12.34},{-3.87,k*2.49,11.67},1.27,ArcGlass,.74);
        }
        break;
    case AU_P_CLEG:
        faceplate(ArcGlass);
        mantle(id,TEAM,ICE,1.94);
        bind(AU_CHEST);
        jacket({{17.7,2.8,3.44},{19.45,2.6,2.82}},ICE);
        for(double k:sides){
            V a={-3.83,k*2.14,15.};
            cord(a-Z*1.8,a+Z*5.64,1.25,TEAM);
            cord(a+Z*1.12,a+Z*4.42,1.33,ArcGlass);
            pip(a+Z*5.47,{1.2,1.2,1.22},ICE);
        }
        break;
    case AU_P_ENGINEER:
        hardhat(Gilt,MUSTARD);
        bind(AU_CHEST);
        for(double k:sides){
            strip({2.31,k*1.09,12.67},{1.67,k*2.11,18.81},1.06,.64,TEAM);
            pip({2.45,k*1.34,14.68},{.36,.37,.38},Gilt);
        }
        break;
    case AU_P_GHOST:
        faceplate(WINDOW);
        bind(AU_CHEST);
        for(double k:sides){
            V a={-3.1,k*1.33,13.};
            cord(a,a+Z*5.2,1.14,COAL);
            cord(a+Z*4.01,a+Z*4.67,1.17,TEAM);
            cord(a+Z*4.56,{.17,k*2.3,19.26},.29,COAL);
        }
        break;

    case AU_P_E2:
        bind(AU_HEAD);
        jacket({{21.93,2.13,2.01,.16,.09},{23.26,2.24,2.11,.06,.12},
                {23.69,1.97,1.88,-.1,.11}},COFFEE);
        for(double k:sides)pip({-.41,k*1.83,21.04},{1.18,.51,1.64},COFFEE);
        pip({2.19,0.,22.5},{.37,1.24,.93},TEAM);
        pip({2.51,0.,22.57},{.26,.45,.49},Gilt);
        bind(AU_CHEST);
        jacket({{17.63,2.52,2.89,.29,.21},{18.64,2.17,2.88,.28,.15},{19.32,1.89,2.15,.18,.11}},TEAM);
        flaredCoat(KHAKI,BROWN,3.68);
        roll(18.44,OLIVE,COFFEE);
        return 1.22;
    case AU_P_SHK:
        mantle(id,TEAM,STEEL,2.29);
        faceplate(ArcGlass);
        for(double k:sides){
            pip({.05,k*2.09,21.38},{1.02,.54,1.34},Gilt);
            pip({.05,k*2.51,21.38},{.65,.28,.82},COAL);
        }
        jacket({{22.11,2.35,2.21,.02},{22.61,2.26,2.11,.03}},TEAM);
        bind(AU_CHEST);
        for(double k:sides){
            V a={-3.64,k*2.54,18.2};
            cord(a,a+Z*3.52,1.34,COAL);
            for(int i=0;i<3;i++)cord(a+Z*(i*1.11),a+Z*(i*1.11+.55),1.59,STEEL);
            pip(a+Z*3.63,{1.34,1.34,1.37},ArcGlass);
            cord({1.45,k*2.11,18.21},{2.68,k*1.55,14.22},.39,AMBER);
        }
        return 1.22;
    case AU_P_DESO:
        faceplate(Serum);
        mantle(id,FOREST,VIRID,2.23);
        bind(AU_CHEST);
        jacket({{17.13,2.62,3.27},{19.21,2.84,3.04},{19.81,2.63,2.87}},FOREST);
        for(double k:sides){
            V a={-3.54,k*2.11,13.54};
            cord(a,a+Z*7.55,1.51,FOREST);
            cord(a+Z*1.63,a+Z*6.22,1.57,Serum);
            cord(a+Z*5.98,a+Z*7.,1.66,COAL);
        }
        break;
    case AU_P_FLAKT:
        roll(18.91,KHAKI,COFFEE);
        mantle(id,COFFEE,TEAM,1.84);
        bind(AU_HEAD);
        jacket({{21.96,2.21,2.21,.19},{22.88,2.08,1.97,.12},{23.79,1.51,1.58,.08}},FIELD);
        for(double k:sides)pip({.02,k*1.92,21.1},{1.01,.66,1.31},TEAM);
        break;
    case AU_P_SENGINEER:
        hardhat(TEAM,COFFEE);
        flaredCoat(KHAKI,TEAM,3.31);
        bind(AU_HEAD);
        for(double k:sides)pip({-.21,k*1.74,21.12},{1.21,.59,1.55},COFFEE);
        break;
    case AU_P_IVAN:
        bind(AU_HEAD);
        jacket({{21.86,1.98,1.93,.19,.19},{22.67,2.09,1.89,.14,.12}},TEAM);
        cord({-1.49,1.,22.25},{-3.78,1.62,21.27},.66,TEAM,.29);
        bind(AU_CHEST);
        strip({1.85,2.27,18.79},{2.59,-2.13,12.9},1.34,.63,COFFEE);
        for(int j=0;j<5;j++)pip({2.29+j*.16,1.81-j*.83,18.24-j*1.13},{.44,.56,.58},AMBER);
        break;

    case AU_P_INIT:
        bind(AU_HEAD);
        jacket({{21.84,2.26,2.13,-.11,.06},{23.37,2.14,2.1,-.39,.21},
                {24.87,1.24,1.36,-.92,.14},{25.81,.37,.33,-1.35}},Velvet);
        pip({1.63,0.,21.1},{.94,1.71,1.87},COAL,12);
        for(double k:sides){
            pip({2.56,k*.59,21.26},{.16,.44,.18},Lens);
            cord({1.98,k*1.43,19.61},{2.07,k*1.48,22.11},.17,Gilt);
            cord({2.07,k*1.48,22.11},{1.34,0.,23.61},.17,Gilt);
            V elbow={1.1+k*.45,k*3.56,13.58+.25*k};
            bind(sidePart(AU_LARM,k));
            cord({.51,k*2.919,17.66},elbow,1.16,Velvet,1.74);
            cord(elbow,elbow-Z*.39,1.79,Gilt);
            bind(AU_HEAD);
        }
        highCollar(Velvet,Gilt,19.94);
        flaredCoat(INDIGO,Velvet,3.51);
        return 1.19;
    case AU_P_BRUTE:
        bind(AU_CHEST);
        pip({-1.96,0.,17.92},{2.38,4.87,2.76},BRUTE,12);
        for(double k:sides){
            bind(AU_CHEST);
            pip({2.06,k*1.77,16.92},{1.51,2.11,1.82},BRUTE,10);
            bind(sidePart(AU_LARM,k));
            V a={.36,k*4.29,17.7};
            pip(a,{2.61,2.49,2.36},BRUTE,12);
            cord(a-Z*1.64,a-Z*1.01,2.26,TEAM);
            bind(sidePart(AU_LHAND,k));
            V fist={3.671,k*3.361*auWidth(id),12.434+k*.854};
            pip(fist,{1.89,1.77,1.94},BRUTE,10);
            for(int j=-1;j<=1;j++)pip(fist+V{1.48,k*j*.73,.24},{.72,.54,.91},BRUTE);
        }
        return 1.18;
    case AU_P_YURI:
        highCollar(Velvet,Gilt,21.64);
        flaredCoat(INDIGO,Gilt,3.62);
        bind(AU_HEAD);
        for(double k:sides){
            pip({.44,k*1.61,21.78},{.97,.32,1.08},COAL);
            pip({.46,k*1.84,21.79},{.67,.29,.63},Gilt);
        }
        return 1.24;
    case AU_P_VIRUS:
        bind(AU_HEAD);
        pip({2.02,-.72,21.42},{.38,.85,.72},COAL);
        pip({2.32,-.72,21.44},{.19,.65,.47},Lens);
        bind(sidePart(AU_LARM,-1.));
        pip({.31,-2.81,17.98},{1.97,1.48,1.52},Velvet);
        bind(AU_CHEST);
        strip({-1.71,-2.18,18.67},{-3.03,-3.61,13.44},2.35,1.13,Velvet);
        break;
    case AU_P_YENGINEER:
        bind(AU_HEAD);
        jacket({{21.83,2.34,2.15,.22,.18},{22.49,2.43,2.29,.13,.16},
                {23.89,2.,2.06,-.1,.23},{24.42,1.26,1.12,-.47}},Velvet);
        jacket({{22.18,2.49,2.31,.18,.12},{22.56,2.52,2.33,.13,.16}},Gilt);
        pip({2.48,0.,22.41},{.42,.64,.74},Lens);
        highCollar(INDIGO,TEAM,18.87);
        break;
    case AU_P_SLAV:
        bind(AU_CHEST);
        jacket({{16.74,2.38,2.95,.13,.39},{17.92,2.04,3.38,.03,.51},
                {18.92,1.78,1.99,.02,.22}},DUN);
        for(double k:sides){
            bind(sidePart(AU_LARM,k));
            V a={.51,k*2.919*auWidth(id),17.66};
            cord(a-Z*.51,a-Z*1.46,1.27,COFFEE);
            cord(a-Z*.76,a-Z*1.17,1.32,AMBER);
        }
        break;
    default:return 1.;
    }
    return 1.16;
}
