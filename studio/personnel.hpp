// One entry per loaded infantry type, plus both naval animals.
// Include after world.hpp. Forward is +X. The palette is shared with offline checks.
#pragma once
#include "personnel_pose.h"
#include <stdexcept>

namespace personnel {
enum Dye {
    DYE_BASE=63,
#define AU_DYE(name,rgb) name,
#include "personal_dyes.inc"
#undef AU_DYE
};
constexpr unsigned dyes[]={
#define AU_DYE(name,rgb) rgb,
#include "personal_dyes.inc"
#undef AU_DYE
};
enum Head {POT,FUR,BUILDER,PILOT,BALD,PLAIT,BERET,HOOD,RESPIRATOR,
           COMMAND,WINTER,PEAK,FORMAL,BOB,SHORT,LONG,STRAW,TEACHER,SHADES,
           GOGGLE,CREST,BAND,WRAPS,HALO,CROWN,APE,WOLF};
enum Kit {NONE,WEB,CARGO,HAZMAT,HARNESS,SUIT,OVERALL,SNOW,SPHERE,CLOAK,
          JET,BULK,WAISTCOAT,LAB,UNIFORM,ROBES,SWIM,OPEN,BARE,PARKA,RAGS};
struct Costume{
    int coat,pants,hat,hair,skin,kit,trim;
};
static Costume profile(int id){
    switch(id){
        case AU_P_E1:return {FOG,NAVY,POT,COFFEE,TAN,WEB,TEAM};
        case AU_P_E2:return {KHAKI,OLIVE,FUR,COFFEE,FAIR,HARNESS,TEAM};
        case AU_P_SHK:return {FOG,FIELD,RESPIRATOR,BROWN,FAIR,BULK,TEAM};
        case AU_P_ENGINEER:return {CHALK,BLUE,BUILDER,BROWN,FAIR,OVERALL,MUSTARD};
        case AU_P_JUMPJET:return {ICE,NAVY,PILOT,COFFEE,TAN,JET,TEAM};
        case AU_P_GHOST:return {COAL,NAVY,GOGGLE,COFFEE,TAN,WEB,TEAM};
        case AU_P_YURI:return {INDIGO,COAL,BALD,COFFEE,FAIR,ROBES,TEAM};
        case AU_P_IVAN:return {BROWN,FIELD,BAND,COPPER,FAIR,HARNESS,TEAM};
        case AU_P_DESO:return {MOSS,FOREST,RESPIRATOR,COAL,UMBER,HAZMAT,VIRID};
        case AU_P_CIV1:return {BLUE,NAVY,SHORT,BROWN,FAIR,OPEN,ICE};
        case AU_P_CIV2:return {BERRY,COAL,BOB,COPPER,TAN,OPEN,CHALK};
        case AU_P_CIV3:return {CHALK,KHAKI,PEAK,COAL,UMBER,OVERALL,BLUE};
        case AU_P_CTECH:return {CHALK,FOG,GOGGLE,GREY,FAIR,LAB,TEAL};
        case AU_P_WEEDGUY:return {MUSTARD,OLIVE,RESPIRATOR,COAL,TAN,HAZMAT,AMBER};
        case AU_P_CLEG:return {ICE,NAVY,PILOT,COFFEE,TAN,SPHERE,SIGNAL};
        case AU_P_SPY:return {NAVY,NAVY,SHADES,COFFEE,FAIR,SUIT,WINE};
        case AU_P_CCOMAND:return {INDIGO,FIELD,GOGGLE,COFFEE,UMBER,SPHERE,TEAM};
        case AU_P_PTROOP:return {INDIGO,COAL,HALO,COAL,FAIR,CLOAK,VIOLET};
        case AU_P_CIVAN:return {FOG,FIELD,BAND,COPPER,FAIR,SPHERE,TEAM};
        case AU_P_YURIPR:return {PLUM,INDIGO,CROWN,COFFEE,FAIR,ROBES,TEAM};
        case AU_P_SNIPE:return {FOREST,OLIVE,HOOD,FLAX,FAIR,CLOAK,TEAM};
        case AU_P_TANY:return {COAL,OLIVE,PLAIT,BROWN,FAIR,WAISTCOAT,TEAM};
        case AU_P_FLAKT:return {OLIVE,FIELD,POT,BROWN,TAN,CARGO,TEAM};
        case AU_P_TERROR:return {BLUE,OLIVE,BAND,COAL,TAN,HARNESS,TEAM};
        case AU_P_SENGINEER:return {KHAKI,FIELD,BUILDER,COFFEE,TAN,HARNESS,MUSTARD};
        case AU_P_VLADIMIR:return {NAVY,NAVY,COMMAND,GREY,FAIR,UNIFORM,CHALK};
        case AU_P_PENTGEN:return {OLIVE,FIELD,COMMAND,GREY,TAN,UNIFORM,MUSTARD};
        case AU_P_PRES:return {NAVY,COAL,FORMAL,GREY,FAIR,SUIT,BLUE};
        case AU_P_SSRV:return {COAL,COAL,SHADES,COAL,TAN,SUIT,COAL};
        case AU_P_CIVA:return {MUSTARD,KHAKI,STRAW,COFFEE,TAN,OPEN,FOREST};
        case AU_P_CIVB:return {OLIVE,BROWN,FUR,COAL,FAIR,PARKA,CHALK};
        case AU_P_CIVC:return {TEAL,INDIGO,LONG,FLAX,FAIR,WAISTCOAT,PINK};
        case AU_P_CIVBBP:return {TAN,RED,BAND,COFFEE,TAN,SWIM,ICE};
        case AU_P_CIVBFM:return {TEAL,BLUE,PEAK,COFFEE,TAN,SWIM,IVORY};
        case AU_P_CIVBF:return {BERRY,INDIGO,STRAW,FLAX,FAIR,SWIM,IVORY};
        case AU_P_CIVBTM:return {MUSTARD,TEAL,SHORT,BROWN,FAIR,SWIM,CHALK};
        case AU_P_CIVSFM:return {RUST,FIELD,FUR,COFFEE,TAN,SNOW,CHALK};
        case AU_P_CIVSF:return {BERRY,INDIGO,WINTER,FLAX,FAIR,SNOW,ICE};
        case AU_P_CIVSTM:return {BLUE,NAVY,WINTER,COAL,FAIR,SNOW,MUSTARD};
        case AU_P_YENGINEER:return {INDIGO,COAL,BUILDER,COAL,TAN,OVERALL,VIOLET};
        case AU_P_GGI:return {FIELD,OLIVE,POT,COAL,TAN,BULK,TEAM};
        case AU_P_INIT:return {INDIGO,COAL,HOOD,COAL,FAIR,ROBES,TEAM};
        case AU_P_BORIS:return {OLIVE,FOREST,BERET,BROWN,TAN,CARGO,TEAM};
        case AU_P_BRUTE:return {BRUTE,INDIGO,CREST,COAL,BRUTE,BARE,TEAM};
        case AU_P_VIRUS:return {PLUM,COAL,PLAIT,BERRY,FAIR,WEB,TEAM};
        case AU_P_CLNT:return {DUN,BROWN,STRAW,COFFEE,TAN,CLOAK,COFFEE};
        case AU_P_ARND:return {COAL,NAVY,SHADES,COAL,TAN,WAISTCOAT,TEAM};
        case AU_P_STLN:return {OLIVE,FOREST,BAND,COAL,TAN,WAISTCOAT,TEAM};
        case AU_P_EINS:return {IVORY,BROWN,TEACHER,CHALK,FAIR,LAB,NAVY};
        case AU_P_MUMY:return {DUN,KHAKI,WRAPS,COFFEE,DUN,RAGS,CHALK};
        case AU_P_RMNV:return {WINE,COAL,COMMAND,GREY,FAIR,UNIFORM,MUSTARD};
        case AU_P_LUNR:return {CHALK,FOG,PILOT,BROWN,TAN,JET,TEAM};
        case AU_P_SLAV:return {DUN,COFFEE,SHORT,COFFEE,TAN,RAGS,PLUM};
        case AU_P_WWLF:return {COFFEE,BROWN,WOLF,COFFEE,BROWN,BARE,GREY};
        case AU_P_JOSH:return {COFFEE,COFFEE,APE,COFFEE,TAN,BARE,DUN};
        default:throw std::runtime_error("No personnel costume for this unit");
    }
}
static void bind(int index){m.part=40+index;m.joint={};}
static int sidePart(int base,double s){return base+(s<0);}
static V interpolate(V a,V b,double t){return a*(1-t)+b*t;}
static void tab(V pos,double l,double w,double h,int c,double r=.085){
    box(pos,l,w,h,c,r,0);
}
// Smooth normals in both directions across a sculpted garment. The studio
// hard-surface helper smooths only around each ring, which leaves visible bands.
static void loft(const vector<Ring> &rings,int dye,bool smooth=true){
    if(!smooth){shape(rings,dye);return;}
    int count=int(rings.size()),n=int(rings[0].size());
    vector<Ring> normals(count,Ring(n));
    for(int j=0;j<count;j++)for(int i=0;i<n;i++){
        V tangent=rings[j][(i+1)%n]-rings[j][(i+n-1)%n];
        V rise={0,0,0};
        if(j>0)rise=rise+(rings[j][i]-rings[j-1][i]).unit();
        if(j+1<count)rise=rise+(rings[j+1][i]-rings[j][i]).unit();
        normals[j][i]=tangent.cross(rise).unit();
    }
    for(int j:{0,count-1})for(int i=1;i<n-1;i++){
        const auto &r=rings[j];
        if(j==0)face(r[0],r[i+1],r[i],dye);else face(r[0],r[i],r[i+1],dye);
    }
    auto point=[&](int i,int j){put(rings[j][i],normals[j][i],dye,0);};
    for(int j=1;j<count;j++)for(int i=0;i<n;i++){
        int k=(i+1)%n;
        point(i,j-1);point(k,j-1);point(k,j);
        point(k,j);point(i,j);point(i,j-1);
    }
    m.finish();
}

static void pip(V p,V r,int c,int n=8){
    vector<Ring> rings;
    for(double a:{-1.39,-.71,0.,.71,1.39}){
        Ring ring;
        for(int i=0;i<n;i++){
            double b=TAU*i/n;
            ring.push_back(p+V{r.x*cos(a)*cos(b),r.y*cos(a)*sin(b),r.z*sin(a)});
        }
        rings.push_back(ring);
    }
    loft(rings,c,true);
}
static void strip(V a,V b,double w,double d,int col){
    V u=(b-a).unit(),v=u.cross(fabs(u.z)<.9?Z:X).unit();
    box((a+b)*.5,(b-a).len(),w,d,col,min(d,w)*.28,0,u,v);
}
static void cord(V a,V b,double r,int col,double end=-1){
    rod(a,b,r,col,7,end,0);
}
// Profiles are garment cross-sections, never stretched spheres. Small offsets
// in the seam and neck lines keep cloth from reading as machined surfaces.
struct Level {double h,x,y,shift=0,fold=0;};
static void jacket(initializer_list<Level> steps,int c,double width=1,double depth=1){
    vector<Ring> rings;
    for(auto l:steps){
        Ring q;
        for(int i=0;i<16;i++){
            double a=TAU*i/16,u=cos(a),v=sin(a);
            double round=pow(pow(abs(u),2.62)+pow(abs(v),2.62),-1./2.62);
            double ripple=1+.024*sin(5*a+l.h*1.7)+.011*cos(3*a-l.h*2.3);
            q.push_back({l.shift+u*round*l.x*ripple*depth,v*round*l.y*ripple*width,l.h+l.fold*(cos(2*a+.7)+.31*sin(3*a))});
        }
        rings.push_back(q);
    }
    loft(rings,c,true);
}
static void sleeve(V a,V b,double r0,double r1,int dye,double wrinkle=.085){
    V v=(b-a).unit(),across=v.cross(abs(v.z)<.82?Z:X).unit(),up=v.cross(across);
    vector<Ring> rings;
    for(double t:{-.055,.058,.25,.61,.72,.785,.88,.912,1.04}){
        double width=(r0*(1-t)+r1*t)*(1+wrinkle*sin(23*t));
        V ctr=interpolate(a,b,t);
        Ring ring;
        for(int i=0;i<10;i++){
            double p=TAU*i/10,u=cos(p),w=sin(p),s=width*(1+wrinkle*.57*cos(3*p+9*t));
            ring.push_back(ctr+across*(u*s)+up*(w*s*.945)+v*(wrinkle*sin(p+3*t)));
        }
        rings.push_back(ring);
    }
    loft(rings,dye,true);
}
static void legs(int id,Costume c,double s){
    double w=auWidth(id),bulk=(id==AU_P_BRUTE?1.28:id==AU_P_WWLF?1.1:1);
    bool bare=(c.kit==SWIM),dress=c.kit==SUIT||c.kit==UNIFORM||c.kit==LAB;
    bool muscle=c.kit==BARE||c.kit==RAGS;
    int shoe=muscle&&id!=AU_P_BRUTE?c.coat:(dress?COFFEE:int(BOOTS));
    V hip={0,1.18*s*w,11.4},knee={.83+.70*s,s*1.418*w,6.13},heel={-.32+1.51*s,s*1.868*w,1.54};
    bind(sidePart(AU_LTHIGH,s));
    sleeve(hip,knee,1.28*bulk,.89*bulk,c.pants,dress?.019:.061);
    if(!dress&&!bare&&!muscle&&c.kit!=OPEN&&c.kit!=ROBES){
        V pocket=interpolate(hip,knee,.53)+Y*(s*1.06*bulk);
        box(pocket,1.76,.54,1.55,c.pants,.23,.13);
        tab(pocket+V{0,.18*s,.42},1.75,.36,.56,c.coat,.19);
        tab(pocket+V{0,.36*s,.34},.23,.085,.23,COFFEE);
    }
    if(bare)cord(interpolate(hip,knee,.84),knee,.9*bulk,c.skin);
    if(c.kit==RAGS||c.kit==SWIM)cord(interpolate(hip,knee,.72),interpolate(hip,knee,.8),1.03*bulk,c.trim);
    bind(sidePart(AU_LSHIN,s));
    int pants=bare?c.skin:c.pants;
    sleeve(knee,heel,.94*bulk,.67*bulk,pants,bare||dress?.017:.095);
    if(c.kit==WEB||c.kit==BULK||c.kit==CARGO||c.kit==SPHERE){
        pip(knee+X*.75,{.48,.89,.91},COAL);
        pip(knee+X*.95,{.38,.78,.75},FIELD);
    }
    if(c.kit==RAGS||id==AU_P_SHK)for(int n=1;n<5;n++){
        double a=.13*n;
        cord(interpolate(knee,heel,a),interpolate(knee,heel,a+.067),1.-.089*n,c.trim);
    }
    bind(sidePart(AU_LBOOT,s));
    V toe={cos(.10),sin(.10)*s,0},lateral=Z.cross(toe);
    auto foot=[&](double z,double shift,double length,double radius){
        Ring ring;
        for(int i=0;i<12;i++){
            double a=TAU*i/12,u=cos(a),v=sin(a),p=pow(pow(abs(u),2.44)+pow(abs(v),2.44),-1./2.44);
            V q=heel+toe*(shift+u*length*p*bulk)+lateral*(v*radius*bulk*p*(.96+.08*u));
            q.z=z;ring.push_back(q);
        }
        return ring;
    };
    loft({foot(.015,.59,1.52,.72),foot(.18,.62,1.6,.79),foot(.32,.62,1.6,.8)},bare?c.trim:int(RUBBER),true);
    loft({foot(.31,.61,1.55,.765),foot(.58,.61,1.55,.77),foot(.83,.5,1.33,.75),
        foot(1.16,.22,1.02,.71),foot(1.64,0,.72,.7),foot(2.24,0,.78,.725)},bare?c.skin:shoe,true);
    if(!bare){
        for(int i=0;i<3;i++){
            V p=heel+toe*(1.21-.153*i)+Z*(-.48+.147*i);
            cord(p-lateral*.39,p+lateral*.39,.047,dress?COAL:int(LINK));
        }
        loft({foot(2.11,0,.79,.76),foot(2.36,0,.84,.81)},dress?c.pants:shoe,true);
    }else cord(heel+toe*1.11-lateral*.73-Z*.54,heel+toe*1.11+lateral*.73-Z*.54,.14,c.trim);
}

static void eyewear(int material,bool full=false){
    for(double s:sides){
        V lens={1.967,s*.66,21.34};
        pip(lens,{.187,.598,full?.4:.297},COAL,10);
        pip(lens+X*.095,{.153,.523,full?.342:.242},material,10);
        cord({1.78,s*1.02,21.39},{.52,s*1.435,21.11},.062,COAL);
    }
    cord({2.01,-.19,21.39},{2.01,.19,21.39},.08,COAL);
}
static void head(int id,Costume c){
    bind(AU_HEAD);
    bool female=id==AU_P_TANY||id==AU_P_VIRUS||id==AU_P_CIV2||id==AU_P_CIVC||id==AU_P_CIVBF||id==AU_P_CIVSF;
    int faceColor=c.skin;
    if(c.hat==RESPIRATOR||c.hat==PILOT)faceColor=COAL;
    if(c.hat==APE||c.hat==WOLF){
        bool wolf=c.hat==WOLF;
        oval({.86,0,20.87},{2.03,1.77,1.94},c.hair);
        for(double s:sides){
            if(wolf)cord({.14,s*1.12,21.81},{-.59,s*1.56,23.88},.82,BROWN,.087);
            else pip({1.39,s*1.53,20.84},{.41,.54,.63},DUN);
            pip({2.4,s*.642,21.03},{.23,.23,.19},AMBER);
            cord({2.65,s*.23,21.22},{1.94,s*1.56,21.48},.24,COFFEE);
        }
        pip({2.49,0,20.14},{wolf?1.61:.98,1.21,.81},wolf?BROWN:DUN);
        pip({wolf?3.94:3.21,0,20.39},{.312,.612,.34},COAL);
        pip({2.64,0,19.45},{1.22,.89,.31},COFFEE);
        if(wolf)for(double s:sides)cord({3.12,s*.77,19.89},{3.16,s*.82,19.31},.18,IVORY,.04);
        return;
    }
    // Cheek plane, brow, jaw taper and neck are separate profiles.
    jacket({{19.43,.48,.66,1.03},{19.63,.964,.91,.85},{20.04,1.28,1.13,.62},
        {20.52,1.39,1.26,.54},{20.89,1.47,1.31,.46},{21.26,1.39,1.31,.46},
        {21.56,1.51,1.32,.41},{22.1,1.47,1.31,.35},{22.54,1.25,1.17,.27},
        {22.82,.839,.812,.25},{22.94,.43,.39,.24}},faceColor,female?.937:1);
    bool mask=c.hat==PILOT||c.hat==RESPIRATOR||c.hat==WRAPS;
    if(!mask){
        pip({1.963,0,20.923},{.29,.229,.426},faceColor,9);
        for(double s:sides){
            pip({.34,s*1.312,20.91},{.254,.255,.395},faceColor);
            pip({1.837,s*.539,21.223},{.094,.22,.099},COFFEE);
            cord({1.96,s*.29,21.449},{1.72,s*.895,21.495},.082,c.hair,.063);
        }
        cord({1.94,-.352,20.319},{1.94,.352,20.319},.051,female?WINE:BROWN);
    }
    if(c.hat==POT||c.hat==RESPIRATOR||c.hat==PILOT){
        int base=c.hat==PILOT?c.coat:id==AU_P_E1?int(TEAM):id==AU_P_E2?int(FIELD):c.coat;
        jacket({{21.54,2.05,1.847,.22,.17},{21.78,2.01,1.83,.19,.13},{22.53,1.87,1.77,.10},
            {23.24,1.48,1.39,.04},{23.56,1.04,.95,.03},{23.74,.39,.35,.01}},base);
        jacket({{21.48,2.19,1.91,.26,.22},{21.66,2.23,1.93,.26,.21}},COAL);
        jacket({{22.04,2.03,1.851,.17,.06},{22.36,1.99,1.843,.17,.046}},c.hat==POT?TEAM:c.trim);
        for(double s:sides){
            pip({.04,s*1.61,21.14},{.86,.474,1.062},c.hat==PILOT?ICE:FIELD);
            pip({.04,s*1.937,21.12},{.57,.252,.63},COAL);
            cord({.41,s*1.46,20.84},{1.21,s*.81,19.41},.115,COFFEE);
        }
        if(c.hat==PILOT||c.hat==RESPIRATOR){
            pip({1.41,0,21.06},{1.18,1.65,1.08},COAL,12);
            pip({1.62,0,21.19},{1.11,1.57,.95},GLAZE,12);
            if(c.hat==RESPIRATOR){
                for(double s:sides){
                    V a={2.01,s*.83,20.05};cord(a,a+V{.64,s*.35,-.32},.537,FIELD);
                    cord(a+V{.67,s*.357,-.327},a+V{.77,s*.405,-.364},.432,COAL);
                }
                cord({2.46,-.93,21.34},{2.46,.93,21.34},.094,c.trim);
            }
            if(id==AU_P_LUNR){
                oval({.56,0,21.83},{2.38,2.074,2.23},ICE);
                oval({1.69,0,21.73},{1.637,1.931,1.621},GLAZE);
                cord({-.874,-1.51,22.05},{-1.31,-1.51,25.57},.078,STEEL);
            }
        }else if(id==AU_P_GGI||id==AU_P_FLAKT)eyewear(WINDOW,true);
        return;
    }
    if(c.hat==HOOD){
        pip({-.71,0,21.27},{1.61,1.91,2.56},c.coat,12);
        for(double s:sides){
            sleeve({.76,s*1.397,19.136},{.53,s*1.013,23.372},.88,.71,c.coat,.13);
            cord({1.369,s*1.348,19.07},{1.331,s*1.459,21.912},.155,c.trim);
        }
        pip({.291,0,22.92},{1.89,1.91,1.05},c.coat,12);
        if(id==AU_P_INIT)pip({1.787,0,20.03},{.577,1.336,.763},COAL);
        else for(int i=0;i<10;i++){
            double a=TAU*i/10;
            cord({.14+1.74*cos(a),1.64*sin(a),22.11},{.26+2.09*cos(a),1.98*sin(a),20.67+.67*sin(4*a)},.168,i%2?OLIVE:MOSS,.067);
        }
    }else if(c.hat==WRAPS){
        for(int i=0;i<7;i++){
            double z=19.83+i*.473;
            if(i==3)continue;
            double r=1.5+.18*sin(.68*i);
            jacket({{z-.19,r,r*.91,.45,.12},{z+.36,r+.04,r*.925,.45,.15}},i%2?DUN:CHALK);
        }
        for(double s:sides)pip({1.93,s*.51,21.27},{.145,.23,.11},COAL);
    }else if(c.hat==BALD||c.hat==CROWN||c.hat==HALO||c.hat==CREST){
        if(c.hat==CREST){
            for(int i=0;i<7;i++)cord({-1.17+i*.374,0,22.26},{-1.39+i*.382,0,23.39+.59*sin(.63*i)},.404,INDIGO,.14);
            for(double s:sides)cord({1.82,s*.19,21.437},{1.49,s*1.26,21.627},.233,BRUTE);
        }else{
            for(double s:sides){
                pip({.016,s*1.415,21.23},{.716,.328,.691},STEEL);
                pip({.02,s*1.68,21.31},{.409,.18,.422},VIOLET);
                cord({-.07,s*1.663,21.1},{-1.34,s*1.38,22.32},.106,BOLT);
                if(c.hat!=BALD){
                    cord({-1.04,s*1.22,21.29},{-1.78,s*1.79,23.95},.289,STEEL,.186);
                    pip({-1.78,s*1.79,23.95},{.336,.336,.44},VIOLET);
                }
            }
            if(id==AU_P_YURI||id==AU_P_YURIPR)cord({1.7,0,19.78},{1.76,0,18.974},.392,COFFEE,.03);
            if(c.hat==HALO)eyewear(VIOLET);
        }
    }else{
        // Hairlines follow the temples. Hat styles retain a visible brim at RTS distance.
        pip({-.426,0,21.77},{1.48,1.49,1.34},c.hair,12);
        pip({.217,0,22.463},{1.623,1.43,.883},c.hair,12);
        if(c.hat==FORMAL||c.hat==SHADES||c.hat==SHORT||c.hat==BOB||c.hat==LONG||c.hat==PLAIT){
            for(double s:sides){
                cord({-.279,s*1.173,22.38},{.14,s*1.221,c.hat==BOB?19.531:21.159},.463,c.hair,.36);
                if(c.hat==LONG)cord({-.73,s*1.04,21.941},{-1.12,s*1.226,17.519},.887,c.hair,.695);
            }
            if(c.hat==PLAIT){
                pip({-1.49,0,21.759},{.675,.65,.631},c.trim);
                bind(AU_ACCENT);
                for(int i=0;i<8;i++)pip({-1.85-.16*i,.17*sin(2*i),21.44-.54*i},{.696-.039*i,.594-.031*i,.758},c.hair);
                bind(AU_HEAD);
            }
            if(c.hat==SHADES||id==AU_P_VIRUS)eyewear(id==AU_P_VIRUS?VIOLET:int(WINDOW));
        }else if(c.hat==TEACHER){
            for(int i=0;i<9;i++){
                double a=TAU*(.184+.079*i);
                pip({.16+1.4*cos(a),1.336*sin(a),21.719+.27*sin(4*a)},{.803,.728,.897},c.hair);
            }
            eyewear(FOG);
            for(double s:sides)cord({2.05,0,20.607},{1.89,s*.59,20.31},.154,CHALK);
        }else if(c.hat==BAND){
            jacket({{21.71,1.688,1.537,.325,.079},{22.16,1.684,1.54,.31,.083}},c.trim);
            for(double s:sides)cord({-1.32,0,21.89},{-2.03,s*.687,19.737},.257,c.trim,.135);
        }else if(c.hat==BERET){
            pip({.03,.356,22.726},{2.117,1.928,.848},WINE,14);
            jacket({{21.93,1.733,1.621,.19},{22.21,1.78,1.667,.22}},COAL);
            pip({1.944,-.451,22.412},{.181,.271,.302},MUSTARD);
        }else if(c.hat==STRAW){
            disk(.26,0,21.997,2.804,.163,DUN,18);
            jacket({{22.022,1.998,1.758,.23},{22.45,1.927,1.68,.21},{23.592,1.453,1.246,.19}},FLAX);
            disk(.21,0,22.361,1.912,.361,c.trim,16);
        }else if(c.hat==GOGGLE){
            eyewear(GLAZE,true);
            jacket({{21.99,1.851,1.674,.21},{22.34,1.888,1.681,.21},{23.577,.631,.559,.16}},id==AU_P_CTECH?ICE:COAL);
        }else if(c.hat==WINTER||c.hat==FUR){
            jacket({{21.676,1.987,1.776,.142,.095},{22.694,1.935,1.721,.177,.081},{23.393,1.565,1.491,.142},
                    {23.58,.935,1.108,.141}},c.hat==FUR?COFFEE:c.coat);
            for(double s:sides)pip({.162,s*1.618,21.172},{1.151,.509,1.338},c.hat==FUR?BROWN:c.coat);
            if(c.hat==WINTER)pip({.165,0,23.814},{.579,.594,.645},c.trim);
            else tab({2.049,0,22.344},.19,.993,.581,c.trim);
        }else if(c.hat==COMMAND||c.hat==PEAK){
            disk(.14,0,22.21,1.711,.846,c.coat,16);
            pip({1.847,0,21.831},{1.12,1.594,.166},c.hat==COMMAND?COAL:c.trim);
            if(c.hat==COMMAND){
                jacket({{22.276,1.779,1.736,.14},{22.814,2.326,2.011,.32,.129},{23.157,2.182,1.983,.295}},c.coat);
                disk(.14,0,22.148,1.799,.166,c.trim,16);
                pip({2.284,0,22.677},{.156,.282,.29},MUSTARD);
            }
        }else if(c.hat==BUILDER){
            jacket({{21.619,2.032,1.802,.153,.058},{22.415,1.957,1.727,.154},{23.295,1.275,1.229,.117},
                    {23.487,.871,.798,.111}},c.trim);
            pip({.45,0,21.765},{2.537,2.067,.182},c.trim,14);
            for(double s:sides)cord({-1.096,s*.664,23.064},{1.329,s*.664,23.167},.139,c.trim);
            tab({2.11,0,22.249},.181,1.27,.41,TEAM);
            if(id==AU_P_YENGINEER)eyewear(VIOLET);
        }
    }
    if(id==AU_P_IVAN||id==AU_P_CIVAN){
        // Patch, diagonal strap and a swept red hairline.
        pip({1.935,-.517,21.247},{.213,.413,.346},COAL);
        cord({2.053,-.377,21.298},{1.037,1.284,22.111},.083,COAL);
        for(int i=-3;i<=3;i++)
            cord({.751,.349*i,22.602},{-.283,.401*i,23.87-.093*abs(i)},.325,COPPER,.096);
    }
    if(id==AU_P_TERROR){
        jacket({{18.269,1.78,2.209,.384,.169},{19.016,1.663,1.677,.237,.14},
               {19.733,1.394,1.527,.466,.122}},TEAM);
        cord({1.64,-1.285,18.615},{2.571,-.615,15.352},.332,BERRY,.498);
    }
    if(id==AU_P_BORIS||id==AU_P_RMNV||id==AU_P_VLADIMIR||id==AU_P_SENGINEER){
        for(double s:sides)cord({2.017,0,20.582},{1.867,s*.553,20.362},.139,c.hair);
        if(id==AU_P_BORIS||id==AU_P_RMNV)pip({1.586,0,19.737},{.56,.764,.498},c.hair);
    }
}

static void carryPack(int id,Costume c){
    double width=auWidth(id);
    bool frame=c.kit==JET||c.kit==BULK||c.kit==HAZMAT||c.kit==SPHERE;
    if(!(frame||c.kit==WEB||c.kit==CARGO||c.kit==CLOAK||id==AU_P_ENGINEER||id==AU_P_SENGINEER||id==AU_P_YENGINEER))return;
    bind(AU_CHEST);
    int backing=frame?FIELD:id==AU_P_SNIPE?FOREST:c.pants;
    V ctr={-2.554,0,15.98};
    box(ctr,2.24,4.173*width,5.681,backing,.701,.381);
    if(!frame){
        box(ctr-X*1.149,.942,3.84*width,3.591,c.coat,.327,.213);
        box(ctr+V{-1.379,0,1.997},.946,4.14*width,1.492,c.coat,.362,.243);
        for(double s:sides){
            V strap=ctr+V{-1.818,s*1.269*width,.151};
            tab(strap,.162,.327,3.431,COFFEE);
            tab(strap+V{-.119,0,.634},.1,.495,.493,STEEL);
            V canteen=ctr+V{-.112,s*2.138*width,-.213};
            cord(canteen-Z*1.181,canteen+Z*.855,.657,c.pants,.562);
            cord(canteen+Z*.887,canteen+Z*1.251,.419,COAL);
        }
        tab(ctr+V{-1.87,0,1.749},.089,1.435,.412,TEAM);
        if(id==AU_P_E1||id==AU_P_SNIPE||id==AU_P_BORIS){
            V roll=ctr+V{-.049,0,-2.649};
            rod(roll-Y*2.31,roll+Y*2.31,.731,id==AU_P_BORIS?OLIVE:KHAKI,10);
            for(double s:sides)cord(roll+Y*(1.265*s),roll+Y*(1.466*s),.783,COFFEE);
        }
        if(id==AU_P_BORIS)cord({-2.604,1.63,18.711},{-3.357,1.94,24.094},.061,COAL);
    }else if(c.kit==SPHERE){
        oval({-3.43,0,16.152},{1.98,2.18,2.68},STEEL,14);
        pip({-4.679,0,16.188},{1.06,1.84,2.102},SIGNAL,12);
        for(double s:sides){
            rod({-3.054,s*2.031,13.224},{-3.216,s*2.018,19.53},.718,c.trim,11,.61);
            rail({{-3.173,s*2.06,19.127},{-1.83,s*2.416,19.773},{1.068,s*2.596,18.632}},.212,COAL);
        }
    }else{
        for(double s:sides){
            V base=ctr+V{-1.061,s*1.564,-2.871};
            double ht=id==AU_P_SHK?7.438:c.kit==JET?7.156:5.92;
            rod(base,base+Z*ht,1.215,c.kit==HAZMAT?FIELD:FOG,14,1.129);
            for(double d:{.14,.58,.815}){
                V band=base+Z*(d*ht);
                rod(band,band+Z*.36,1.269,d==.58?c.trim:COAL,12);
            }
            pip(base+Z*ht,{1.091,1.084,.718},STEEL,12);
            if(c.kit==JET){
                rod(base-Z*1.021,base,1.356,COAL,14,.928);
                rod(base-Z*1.057,base-Z*.937,1.134,SIGNAL,14);
                if(id==AU_P_JUMPJET)strip(base+Z*3,base+V{-.85,s*2.125,6.638},.478,.236,TEAM);
            }
            if(id==AU_P_SHK)for(int ring=0;ring<4;ring++)
                rod(base+Z*(ht-.71+.364*ring),base+Z*(ht-.531+.364*ring),1.297,BRONZE,12);
            if(c.kit==HAZMAT){
                tab(base+V{-1.213,0,3.079},.089,.641,1.841,c.trim);
                rail({base+Z*ht,{-2.179,s*2.221,20.153},{-.123,s*2.536,20.451},{1.851,s*1.318,19.911}},.243,COAL);
            }
        }
    }
}
static void torso(int id,Costume c){
    double w=auWidth(id),thick=(id==AU_P_CIVSFM||id==AU_P_CIVBFM)?1.43:(id==AU_P_BRUTE?1.38:1.);
    bool civilian=(c.kit==SNOW||c.kit==SWIM||c.kit==OPEN||c.kit==PARKA),
         heavy=(c.kit==BULK||c.kit==HAZMAT||c.kit==JET||c.kit==SPHERE);
    bool plain=civilian||c.kit==BARE||c.kit==RAGS||c.kit==ROBES;
    bind(AU_HIPS);
    jacket({{10.354,1.386,2.003,.01,.089},{10.953,1.709,2.26,0,.067},
        {11.869,1.662,2.134,0,.083},{12.296,1.373,1.963,.024}},c.pants,w);
    bind(AU_CHEST);
    jacket({{11.348,1.561,2.041,.075},{12.46,1.611,2.106,.04,.074},{12.91,1.751,2.23,.041,.119},
        {13.156,1.686,2.161,.062,.099},{13.857,1.695,2.249,.099,.074},{14.769,1.74,2.426,.165,.073},
        {16.189,1.946,2.671,.307,.065},{17.261,1.928,2.872,.421,.049},{17.84,1.747,2.828,.379,.086},
        {18.357,1.449,2.541,.315,.084},{18.971,1.164,1.434,.272}},c.coat,w,thick);
    if(c.kit==BARE){
        bool ape=id==AU_P_JOSH;
        for(double s:sides){
            pip({1.724*thick,1.028*s*w,16.558},{.627*thick,1.427*w,1.442},ape?BROWN:c.coat);
            for(int n=0;n<3;n++)pip({1.568*thick,.628*s*w,13.461+n*.779},{.414*thick,.83*w,.771},ape?BROWN:c.coat);
            if(id==AU_P_WWLF)for(int n=0;n<4;n++){
                cord({.48,s*(2.05+n*.261),18.681},{-.217,s*(2.64+n*.591),17.21-n*.381},.676,BROWN,.076);
            }
        }
        if(id==AU_P_BRUTE){
            for(double s:sides)cord({.04,s*1.57,18.03},{.89,s*2.49,18.255},.876,BRUTE);
            jacket({{11.697,2.358,2.596,0},{12.417,2.324,2.684,0}},TEAM,w);
        }
    }else if(c.kit==RAGS){
        if(id==AU_P_MUMY)for(int n=0;n<8;n++){
            double z=12.264+.777*n;
            jacket({{z,1.726+.05*n,2.175+.117*n,.062*n,.143},{z+.428,1.743+.05*n,2.207+.117*n,.062*n,.159}},n%3?CHALK:KHAKI,w);
        }else{
            for(double s:sides)cord({1.692,s*1.429,12.142},{1.387,s*1.712,18.343},.211,BROWN);
            jacket({{18.59,1.54,1.526,.31},{19.24,1.42,1.444,.281}},FIELD,w);
        }
    }else if(c.kit==SWIM){
        for(double s:sides)cord({1.485*thick,s*1.699*w,13.118},{1.274*thick,s*1.831*w,18.68},.104,c.trim);
        if(id==AU_P_CIVBFM||id==AU_P_CIVBTM)
            for(int i=0;i<3;i++)jacket({{13.+i,1.779+.064*i,2.259+.116*i,.131,.074},
                  {13.223+i,1.779+.064*i,2.286+.116*i,.131,.073}},c.trim,w,thick);
    }else if(c.kit==SUIT||c.kit==LAB||c.kit==UNIFORM||c.kit==WAISTCOAT||c.kit==OPEN){
        if(c.kit==LAB||c.kit==UNIFORM||c.kit==SUIT){
            jacket({{9.282,1.817,2.543,.081,.128},{10.424,1.791,2.448,.029,.066},
                {12.597,1.701,2.248,.031,.041}},c.coat,w);
        }
        for(double s:sides){
            V collar={1.658,s*1.375,18.446},lapel={2.283,s*.11,15.391};
            cord(lapel,collar,.19,c.kit==SUIT?FOG:c.trim,.357);
            cord({2.282,s*.249,16.178},{1.661,s*.611,18.418},.253,c.kit==WAISTCOAT?c.coat:CHALK,.419);
            if(c.kit==UNIFORM){
                tab({.43,s*2.457,18.53},1.479,1.748,.288,c.trim);
                tab({1.795,s*1.617,15.574},.48,1.543,1.614,c.coat,.21);
                tab({2.113,s*1.66,16.197},.145,1.513,.343,c.trim);
            }
        }
        if(c.kit==SUIT||c.kit==UNIFORM||id==AU_P_EINS)cord({2.269,0,15.893},{1.729,0,18.355},.205,c.trim,.151);
        if(c.kit==SUIT||c.kit==UNIFORM){
            // A small rank ribbon or folded pocket square takes the player's remap.
            tab({2.235,1.352,17.552},.224,1.169,.351,TEAM,.048);
        }
        if(id==AU_P_EINS){
            for(double s:sides)pip({1.881,s*.451,18.089},{.231,.496,.301},NAVY);
            for(int n=0;n<3;n++)cord({2.079,1.239+n*.24,15.589},{2.194,1.239+n*.24,16.642},.083,n?COAL:int(RED));
        }
        if(id==AU_P_RMNV){
            for(int n=0;n<3;n++)cord({1.53,1.33,.16*n+18.204},{1.729,-1.54,.16*n+12.97},.178,MUSTARD);
            jacket({{18.511,1.671,1.504,.293},{19.449,1.493,1.467,.325}},WINE);
        }
        if(id==AU_P_VLADIMIR)for(double s:sides)
            jacket({{13.146+s*.357,1.759,2.363,.051},{13.311+s*.357,1.784,2.364,.058}},MUSTARD);
        if(id==AU_P_PRES||id==AU_P_PENTGEN||id==AU_P_VLADIMIR||id==AU_P_RMNV)
            for(int i=0;i<(id==AU_P_PRES?1:4);i++)tab({2.297,.683+i*.309,16.973},.093,.273,.729,i%2?BRONZE:RED);
        for(int n=0;n<4;n++)pip({1.893+.119*n,0,13.431+.62*n},{.117,.139,.139},c.kit==UNIFORM?MUSTARD:COAL,6);
    }else if(c.kit==ROBES||c.kit==CLOAK||c.kit==PARKA||c.kit==SNOW){
        bool robe=c.kit==ROBES;
        if(robe||c.kit==CLOAK){
            bind(AU_TAIL);
            double bottom=id==AU_P_YURIPR?7.37:robe?4.26:9.71;
            // Open-front drape, with free hem and side seams.
            for(int i=0;i<10;i++){
                double theta=1.292+i*.413;
                V u={cos(theta),sin(theta),0},t={-u.y,u.x,0};
                V a={.227,0,18.493},b={-.735,0,bottom+.35*sin(theta*4)};
                V lo=b+u*3.62,hi=a+u*1.88;
                loft({rect(lo,1.794,.387,.113,t,u*(-1)),rect(interpolate(lo,hi,.54)+u*.272,1.513,.358,.13,t,u*(-1)),
                         rect(hi,1.048,.331,.093,t,u*(-1))},c.coat,true);
                if(robe)cord(lo-t*.885,lo+t*.885,.165,c.trim);
            }
            bind(AU_CHEST);
        }
        if(c.kit==SNOW||c.kit==PARKA){
            jacket({{9.79,2.034,2.675,.056,.119},{12.318,1.932,2.508,.095,.18},
                 {16.59,2.17,2.933,.276,.131},{18.612,1.836,2.575,.326,.088}},c.coat,w,thick);
            for(int n=0;n<5;n++)jacket({{10.427+n*1.464,2.143,2.779,.071,.083},
                {10.635+n*1.464,2.15,2.79,.072,.095}},c.pants,w,thick);
            cord({1.786,1.066,18.976},{2.306*thick,1.942,14.661},.42,c.trim,.617);
        }
        jacket({{17.936,1.851,2.576,.366,.185},{18.768,1.717,1.854,.314,.119},
                {19.481,1.861,1.772,.218,.146}},c.trim);
        if(robe){
            for(double s:sides)cord({1.764,s*1.429,18.226},{1.82,s*.192,12.731},.133,c.trim);
            pip({2.124,0,16.725},{.327,.647,.789},VIOLET);
        }
    }else if(c.kit==OVERALL){
        box({1.876,0,14.681},.641,3.872,4.654,c.pants,.316,.092);
        for(double s:sides){
            cord({1.89,s*1.442,15.933},{1.23,s*1.727,18.713},.254,c.pants);
            pip({2.25,s*1.366,16.489},{.092,.171,.171},STEEL);
        }
        tab({2.233,0,15.583},.134,1.774,.872,TEAM);
    }else{
        if(heavy){
            jacket({{13.017,1.866,2.379,.131,.056},{14.428,2.06,2.65,.256},
                  {16.893,2.271,2.926,.312},{17.73,2.043,2.843,.39},{18.69,1.751,2.06,.317}},c.coat,w);
            for(double s:sides){
                V plate={2.27,s*1.219,16.721};
                box(plate,1.156,2.211,2.84,c.coat,.317,.274);
                tab(plate+X*.597,.148,1.674,.356,c.trim);
                cord({2.186,s*2.122,14.915},{1.411,s*2.522,17.929},.154,FIELD);
            }
        }else{
            for(double s:sides){
                cord({1.892,s*1.342,12.471},{1.613,s*1.796,18.715},.229,COFFEE,.327);
                cord({1.618,s*1.831,18.639},{-1.146,s*1.881,18.663},.324,COFFEE);
                box({2.091,s*1.221,15.457},.764,1.77,2.339,c.pants,.18,.148);
                tab({2.478,s*1.221,16.009},.15,1.72,.651,c.coat);
                tab({2.527,s*1.221,15.622},.128,.254,.291,COAL);
            }
            if(id==AU_P_IVAN||id==AU_P_TERROR)
                for(int n=0;n<6;n++)cord({1.534,-2.045+n*.752,17.829-.758*n},
                    {1.739,-1.824+n*.752,18.193-.758*n},.281,COFFEE);
        }
    }
    bind(AU_HIPS);
    if(!plain||id==AU_P_SLAV||id==AU_P_BRUTE){
        jacket({{11.651,1.873,2.384,.087,.06},{12.368,1.858,2.398,.089,.056}},COFFEE,w,thick);
        tab({1.909*thick,0,12.062},.271,.926,.611,STEEL);
        if(c.kit!=SUIT&&c.kit!=LAB)for(double s:sides){
            V a={.42,s*2.295*w,12.044};
            box(a,1.839,1.051,1.747,c.pants,.211,.144);
            tab(a+V{0,.475*s,.421},1.812,.213,.611,c.coat);
        }
    }
    bind(AU_CHEST);
    rod({.247,0,18.563},{.493,0,20.171},.996,c.skin,12,.868);
    carryPack(id,c);
}

static void arms(int id,Costume c,double s){
    int style=auStyle(id);
    double w=auWidth(id),bulk=id==AU_P_BRUTE?1.63:id==AU_P_WWLF?1.34:id==AU_P_JOSH?1.22:1;
    bool sleeveHeavy=c.kit==BULK||c.kit==JET||c.kit==HAZMAT||c.kit==SNOW||c.kit==SPHERE;
    bool exposed=c.kit==BARE||c.kit==WAISTCOAT||c.kit==SWIM||c.kit==RAGS;
    V shoulder={.51,s*2.919*w,17.66},elbow={1.1+s*.45,s*3.56*w,13.58+.25*s},hand={};
    switch(style){
        case AU_DUAL:elbow={3.078,s*3.293,16.368};hand={6.621,s*2.934,17.061};break;
        case AU_WALK:case AU_CASE:hand={1.937,s*3.391*w,10.162};break;
        case AU_THRONE:case AU_AURA:hand={3.973,s*3.689,15.557};break;
        case AU_FISTS:hand={3.671,s*3.361*w,12.434+s*.854};break;
        case AU_WRAPPED:hand={7.122,s*2.464,17.736};elbow={3.937,s*2.842,17.051};break;
        case AU_TOOL:hand={4.326,s*1.071,15.051+s*.698};break;
        default:
            elbow={1.938+s*.996,s*3.134*w,14.84+s*.168};
            hand=s>0?V{6.216,.224,16.213}:V{3.491,-1.389,16.428};
            if(id==AU_P_FLAKT||id==AU_P_GGI){
                hand.z+=s>0?2.698:2.128;
                hand.y-=s>0?.386:0.;
                elbow.z+=.83;
            }
            break;
    }
    int sleeveColor=exposed&&id!=AU_P_MUMY?c.skin:c.coat;
    bind(sidePart(AU_LARM,s));
    double cuff=(sleeveHeavy?1.231:1.)*bulk;
    sleeve(shoulder,elbow,1.09*cuff,.786*cuff,sleeveColor,exposed?.026:.063);
    pip(shoulder,{1.234*cuff,1.128*cuff,1.284*cuff},sleeveColor);
    V line=(elbow-shoulder).unit();
    if(c.kit!=SUIT&&c.kit!=OPEN&&c.kit!=SWIM&&c.kit!=UNIFORM&&c.kit!=SNOW&&id!=AU_P_WWLF&&id!=AU_P_JOSH&&id!=AU_P_MUMY){
        V band=interpolate(shoulder,elbow,.343);
        rod(band-line*.31,band+line*.31,1.089*cuff,TEAM,12,1.036*cuff);
        if(id==AU_P_E1||id==AU_P_BORIS||id==AU_P_GGI)
            tab(band+Y*(s*cuff),.536,.107,.392,IVORY,.122);
    }
    if(sleeveHeavy&&c.kit!=SNOW){
        box(shoulder+V{-.098,s*.374,.39},2.919,2.342,2.26,c.coat,.581,.419);
        tab(shoulder+V{0,s*1.517,.419},1.384,.188,.594,c.trim);
    }
    bind(sidePart(AU_LHAND,s));
    pip(elbow,{.869*cuff,.824*cuff,.876*cuff},sleeveColor);
    int fore=(c.kit==OPEN||id==AU_P_IVAN)?c.skin:sleeveColor;
    sleeve(elbow,hand,.862*cuff,.599*cuff,fore,exposed?.036:.065);
    V a=interpolate(elbow,hand,.854);
    if(c.kit==RAGS){
        for(double t:{.269,.536,.778})cord(interpolate(elbow,hand,t),interpolate(elbow,hand,t+.136),.903-.225*t,c.trim);
    }else if(c.kit!=SWIM&&id!=AU_P_JOSH&&id!=AU_P_WWLF){
        cord(a,interpolate(elbow,hand,.933),.737*cuff,c.kit==SUIT?CHALK:c.kit==BARE?int(TEAM):COFFEE);
    }
    int glove=c.kit==RAGS?c.trim:style==AU_WALK||style==AU_CASE||style==AU_FISTS||style==AU_AURA||style==AU_THRONE||c.kit==SWIM?c.skin:COAL;
    pip(hand,{.779*bulk,.657*bulk,.85*bulk},glove,9);
    pip(hand+V{.252*bulk,-s*.46*bulk,.309*bulk},{.352*bulk,.316*bulk,.446*bulk},glove);
    if(style==AU_FISTS||style==AU_AURA||style==AU_THRONE||style==AU_WRAPPED){
        for(int n=0;n<4;n++){
            V finger=hand+V{.513*bulk,(n-1.5)*.254*bulk,-.112*bulk};
            cord(finger,finger+V{style==AU_FISTS?.19:.936,0,style==AU_FISTS?-.568:.164},.177*bulk,glove,.129*bulk);
        }
    }
    if(style==AU_CASE&&s>0){
        V p=hand-Z*1.779;
        box(p,4.324,1.415,2.586,id==AU_P_SPY?COFFEE:FIELD,.273,.159);
        for(double side:sides)tab(p+X*(1.324*side),.269,1.561,2.687,id==AU_P_SPY?BROWN:c.trim);
        rail({p+V{-.79,0,1.291},hand-X*.663,hand+X*.663,p+V{.79,0,1.291}},.126,COAL);
        if(id!=AU_P_SPY){
            tab(p+Y*.719,1.269,.149,.421,TEAM);
            tab(p+Y*.749,.393,.118,1.198,TEAM);
        }
    }
    if(style==AU_DUAL){
        box(hand+V{.767,0,.693},2.365,.514,.727,FIELD,.119,.065);
        tab(hand+V{.347,0,.557},1.817,.56,.263,COAL);
    }
    if(id==AU_P_BRUTE){
        rod(interpolate(elbow,hand,.23),interpolate(elbow,hand,.48),1.581,FIELD,12,1.366);
        bind(sidePart(AU_LARM,s));
        pip(shoulder+V{.34,s*.72,0},{1.617,1.363,1.422},BRUTE);
    }
}
static void prop(int id,Costume c){
    bind(AU_PROP);
    int style=auStyle(id);
    if(style==AU_TOOL){
        cord({4.6,-3.64,12.58},{4.018,3.877,17.674},.217,BROWN);
        cord({2.811,3.638,18.887},{5.714,3.638,16.511},.311,STEEL,.093);
    }
    // These are graphic silhouettes only. The stock sequences own all effects.
    if(style==AU_CARRY||style==AU_FLOAT){
        bool heavy=id==AU_P_GGI||id==AU_P_FLAKT,odd=c.kit==SPHERE||c.kit==HAZMAT||id==AU_P_SHK;
        double len=id==AU_P_SNIPE||id==AU_P_VIRUS?11.11:heavy?9.57:id==AU_P_CLNT?5.69:8.281;
        V a={1.035,-2.281,heavy?19.44:17.117},u=V{1,.371,heavy?.143:.026}.unit(),across=Z.cross(u).unit();
        if(heavy){
            rod(a-u*3.491,a+u*len,1.047,FIELD,12,.956);
            for(double p:{-2.84,1.76,6.51,8.884})rod(a+u*p,a+u*(p+.333),1.126,p==1.76?c.trim:COAL,12);
            if(id==AU_P_GGI)box(a+u*3.363+Z*.751,6.819,1.776,.876,OLIVE,.189,.11,u,across);
        }else{
            box(a+u*3.267,6.487,.997,1.023,COAL,.147,.105,u,across);
            rod(a+u*5.791,a+u*len,odd?.411:.249,FIELD,10);
            if(odd){
                for(double i:{3.712,4.329,4.946,5.563,6.18})rod(a+u*i,a+u*(i+.32),.762,c.trim,10);
                pip(a+u*6.92,{.891,.681,.681},id==AU_P_SHK?SIGNAL:c.trim);
            }else if(id==AU_P_VIRUS||id==AU_P_SNIPE||id==AU_P_BORIS){
                rod(a+u*3.21+Z*.73,a+u*5.29+Z*.73,.353,FIELD,9);
                if(id==AU_P_SNIPE)for(int n=0;n<5;n++)
                    cord(a+u*(5.681+n*.351),a+u*(5.812+n*.351),.39,n%2?MOSS:OLIVE);
                if(id==AU_P_VIRUS)cord(a+u*7.8,a+u*9.13,.288,VIRID);
            }
        }
    }
    if(id==AU_P_YURIPR){
        bind(AU_HIPS);
        // Suspended platform, flared vanes, emitter band and twin armrests.
        for(int n=0;n<16;n++){
            double a=TAU*n/16.;
            V u={cos(a),sin(a),0},v=Z.cross(u);
            box(u*5.793+Z*2.673,.574,1.313,.652,n%4==0?int(TEAM):int(STEEL),.166,.077,u,v);
        }
        for(double s:sides){
            box({.728,3.851*s,7.132},2.217,1.25,7.628,FIELD,.31,.26);
            tab({.825,4.439*s,7.241},.693,.171,5.453,VIOLET);
        }
        disk(0,0,2.713,5.925,1.34,INDIGO,20);
        disk(0,0,2.028,5.134,.264,SIGNAL,20);
        disk(0,0,3.464,5.247,.286,STEEL,20);
        box({-2.194,0,8.19},2.976,7.332,9.649,COAL,.912,.401);
        box({-3.18,0,13.451},2.152,7.586,11.104,INDIGO,.812,.36);
        for(double s:sides){
            box({.551,s*4.071,11.985},6.378,1.153,4.631,PLUM,.516,.301);
            tab({.828,s*4.624,12.117},4.067,.182,.579,TEAM);
            rod({-3.134,s*3.218,15.163},{-4.841,s*5.343,23.713},.897,STEEL,11,.499);
            pip({-4.841,s*5.343,23.713},{.86,.81,1.139},VIOLET);
        }
    }
    if(id==AU_P_E1||id==AU_P_GGI){
        bind(AU_FRONT);
        if(id==AU_P_E1){
            for(int row=0;row<3;row++)for(int i=0;i<7;i++){
                double angle=(i-3)*.669+(row%2?.169:0.);
                V f={cos(angle),sin(angle),0},side=Z.cross(f);
                box(f*(7.96-row*.29)+Z*(.859+1.446*row),2.85,5.439,1.819,KHAKI,.695,.51,f,side);
            }
        }else{
            for(double s:sides){
                V a={.838,.546*s,0},b=Z.cross(a);
                box({5.834,3.778*s,4.296},1.381,8.946,8.198,FIELD,.393,.332,a,b);
                box({6.381,4.281*s,6.834},.18,7.16,.985,TEAM,.084,.04,a,b);
                rod({3.162,s*7.133,.391},{3.162,s*7.133,9.366},.36,STEEL,10);
            }
        }
    }
}

struct Spine { double x,z,yRadius,zRadius; };
static void body(initializer_list<Spine> path,int dye,int n=14){
    vector<Ring> rings;
    for(auto l:path){
        Ring ring;
        for(int i=0;i<n;i++){
            double a=TAU*i/n;
            ring.push_back({l.x,l.yRadius*cos(a),l.z+l.zRadius*sin(a)});
        }
        rings.push_back(ring);
    }
    loft(rings,dye);
}
// Smooth tapered sections follow the tangent of the curve.
struct Curve {V point;double radius;};
static void curve(vector<Curve> path,int dye,double aspect=1,int n=10){
    vector<Ring> rings;
    V axis=Y;
    for(size_t i=0;i<path.size();i++){
        V along=(path[i+1==path.size()?i:i+1].point-path[i==0?0:i-1].point).unit();
        if(abs(axis.dot(along))>.96)axis=abs(along.z)<.81?Z:X;
        V second=along.cross(axis).unit();
        axis=second.cross(along).unit();
        Ring r;
        for(int k=0;k<n;k++){
            double a=TAU*k/n;
            r.push_back(path[i].point+(axis*cos(a)+second*(aspect*sin(a)))*path[i].radius);
        }
        rings.push_back(r);
    }
    loft(rings,dye);
}
// Clip two coloured regions against one continuous profile. Interpolated
// boundary vertices share the original normals and occupy the same plane.
template<class T>static void coat(size_t start,int dye,T pattern){
    vector<Vertex> old(m.v.begin()+start,m.v.end());
    m.v.resize(start);
    auto point=[](const Vertex& a){return V{a.x,a.y,a.z};};
    auto normal=[](const Vertex& a){return V{a.nx,a.ny,a.nz};};
    for(size_t i=0;i<old.size();i+=3){
        double value[3]={};
        for(int j=0;j<3;j++)value[j]=pattern(point(old[i+j]));
        for(int side:{-1,1}){
            Vertex poly[4];int n=0;
            for(int j=0;j<3;j++){
                int k=(j+1)%3;
                bool ia=value[j]>0,ib=value[k]>0;
                if(ia==(side>0))poly[n++]=old[i+j];
                if(ia==ib)continue;
                // A canonical interpolation direction keeps both sides watertight.
                int a=ia?j:k,b=ia?k:j;
                double u=value[a]/(value[a]-value[b]);
                auto A=old[i+a],B=old[i+b];
                auto p=interpolate(point(A),point(B),u);
                auto v=interpolate(normal(A),normal(B),u).unit();
                A.x=p.x;A.y=p.y;A.z=p.z;A.nx=v.x;A.ny=v.y;A.nz=v.z;
                poly[n++]=A;
            }
            for(int j=2;j<n;j++)for(int k:{0,j-1,j}){
                Vertex v=poly[k];
                if(side>0)v.material=dye;
                m.v.push_back(v);
            }
        }
    }
    m.solids.back()=int(m.v.size());
}
#include "canine.hpp"
static void creature(int id,AUBeast b){
    bool cow=id==AU_P_COW,camel=id==AU_P_CAML,bear=id==AU_P_POLARB,gator=id==AU_P_ALL,
        rex=id==AU_P_DNOA,herb=id==AU_P_DNOB;
    if(auCanine(id)){canine(id,b);return;}
    int color=cow?CHALK:camel?DUN:bear?ICE:gator?FOREST:rex?RUST:MOSS;
    int accent=cow?COFFEE:bear?FOG:camel?BROWN:gator?MOSS:DUN;
    double l=b.length,h=b.height,w=b.girth,z=b.hip;
    bind(AU_CHEST);
    size_t torsoStart=m.v.size();
    if(cow){
        body({{-l,z,.19*w,.32*h},{-.96*l,z,.67*w,.72*h},{-.83*l,z,.91*w,.96*h},
            {-.71*l,z,.972*w,h},{-.62*l,z,.991*w,.954*h},{-.47*l,z,.993*w,.981*h},
            {-.32*l,z-.05*h,w,h},{-.17*l,z-.083*h,1.021*w,1.073*h},{0,z-.102*h,1.037*w,1.10*h},
            {.117*l,z-.101*h,1.047*w,1.109*h},{.211*l,z-.102*h,1.04*w,1.11*h},
            {.327*l,z-.077*h,1.01*w,1.07*h},{.46*l,z-.03*h,w,1.045*h},
            {.535*l,z,w,h},{.626*l,z,.983*w,.99*h},{.727*l,z,.876*w,.927*h},
            {.832*l,z,.798*w,.866*h},{.939*l,z,.565*w,.713*h},{l,z,.242*w,.393*h}},color,28);
        coat(torsoStart,COFFEE,[&](V p){
            double x=p.x/l,u=(p.z-z)/h,v=p.y/w;
            return sin(8.26*x+.92*v)+.71*cos(4.89*u+1.36*v)+.349*sin(8*u+5*x)+
                .25*cos(13*x-7.18*u+v)-.21;
        });
    }else if(bear){
        // Low head and a distinct shoulder hump above the front legs.
        body({{-11.36,8.4,1.03,1.62},{-10.64,8.92,3.38,3.669},{-8.313,9.21,4.72,5.27},
              {-6.4,9.43,5.089,5.39},{-2.85,8.91,5.09,5.56},{.07,8.71,4.73,5.15},
              {2.77,9.19,4.57,5.48},{5.09,9.82,4.943,6.158},{7.29,9.81,4.88,6.266},
              {9.23,9.34,3.989,5.074},{11.32,9.449,2.74,3.912},{12.717,9.4,.87,1.32}},ICE,24);
        coat(torsoStart,FOG,[&](V p){return z-.79*h-p.z+.218*cos(p.x*1.53+p.y);});
        for(double side:sides)for(int i=0;i<6;i++){
            V a={3.1+1.16*i,side*(3.63+.31*cos(i)),z+.093*i};
            curve({{a,1.22},{a+V{-.448,side*.28,-1.429},1.03},
                   {a+V{-1.84,side*.184,-3.43+.43*cos(i*5)},.073}},ICE,.81,9);
        }
        pip({-10.523,0,10.31},{1.7,1.23,1.12},ICE);
    }else if(camel){
        body({{-11.94,14.6,.776,1.44},{-10.76,14.5,2.925,3.19},{-8.26,14.98,4.19,4.96},
              {-5.82,14.81,4.36,4.66},{-2.72,14.26,4.35,4.86},{.68,14.19,4.239,5.37},
              {3.35,14.24,4.206,5.16},{6.41,14.6,4.31,5.24},{8.92,14.06,3.719,4.68},
              {10.92,13.771,2.761,3.18},{11.61,13.87,.661,1.026}},DUN,22);
        coat(torsoStart,FLAX,[&](V p){return z-2.09-p.z+.26*sin(3*p.x);});
        body({{-8.7,17.61,1.2,1.68},{-6.07,18.16,3.258,3.26},{-4.32,18.49,3.53,4.56},
              {-2.58,19.03,3.35,5.88},{-1.076,19.47,3.113,5.968},{.71,19.27,3.29,5.10},
              {2.91,18.74,3.46,3.4},{6.21,17.89,1.83,1.431}},DUN,18);
        for(int n=0;n<14;n++){
            double t=(n-6.5)/7.;
            V a={-1.8+4.3*t,.41*sin(4.7*n),23.9-3.29*t*t};
            curve({{a,1.27},{a+Z*1.083,.94},{a+V{-.91,0,1.89+.27*cos(3*n)},.078}},BROWN,.76,7);
        }
    }else{
        // Distinguish the runner's tucked belly, long-necked barrel and
        // the flat flanks of a low, armoured swimmer.
        vector<Ring> rings;
        for(int j=0;j<=32;j++){
            double x=j/16.-1.,cap=sqrt(1.-.94*pow(x,6)),width=cap*w*(1.-.137*x);
            double belly=rex?.87-.2*x:herb?1.076-.1*x*x:.889;
            double lift=rex?1.1*x:herb?-.73+.35*x:0.;
            Ring cross;
            for(int n=0;n<28;n++){
                double t=n*TAU/28;
                cross.push_back({l*x,width*cos(t),z+lift+h*cap*sin(t)*(sin(t)>0?(gator?.83:1.):belly)});
            }
            rings.push_back(cross);
        }
        loft(rings,color);
        coat(torsoStart,gator?KHAKI:DUN,[&](V p){
            return z-p.z-h*(.42+.081*sin(p.x*.87+p.y*.2));
        });
        coat(torsoStart,rex?COFFEE:FOREST,[&](V p){
            return (p.z-z)/h-.731+.38*cos(p.x*1.57+.41*p.z)+.114*sin(3*p.x+p.y);
        });
        for(int i=0;i<15;i++){
            double a=(i-7)*.114;
            double zz=z+h*sqrt(1.-.94*pow(a,6))*(gator?.83:1.)+(rex?1.1*a:herb?-.73+.35*a:0.);
            if(gator){
                for(double side:sides)for(int row=0;row<2;row++){
                    V p={a*l,side*(.76+1.281*row),zz-.213-.375*row};
                    pip(p,{.861,.632,.458},MOSS,8);
                    cord(p,p+V{-.636,0,.94-.279*row},.429,OLIVE,.077);
                }
            }else{
                V p={a*l,0,zz-.395};
                double r=herb?1.61+.732*cos(a*3.):1.22+.32*sin(i*2.16);
                curve({{p,.85},{p+V{-.38,0,r*.75},.571},{p+V{-1.13,0,r+.19},.074}},accent,1.05,8);
            }
        }
    }
    if(cow){
        pip({-5.28,0,z-4.99},{2.873,2.55,1.454},PINK);
        curve({{{6.13,0,11.94},1.492},{{9.56,0,9.687},1.193},
               {{12.03,0,10.281},.468}},CHALK,2.174,12);
        rod({9.71,0,12.058},{10.49,0,12.538},4.058,COFFEE,20,3.951);
        rod({10.002,0,7.433},{10.002,0,8.595},.929,BRONZE,10,.495);
        pip({10.002,0,7.319},{.276,.276,.252},COFFEE);
    }
    bind(AU_HEAD);
    if(gator||rex){
        double x=l+.057,z0=z+(rex?5.37:0.);
        if(rex)curve({{{l*.456,0,z+.62},4.49},{{l*.821,0,z+4.1},3.34},{{l*1.027,0,z0},3.53}},color);
        double jaw=rex?10.262:9.27,wide=rex?3.786:3.179,high=rex?3.366:1.641;
        body({{x-.262*l,z0,wide*.682,high*.863},{x,z0,wide,high},{x+3.999,z0,wide*.774,high*.902},
              {x+jaw-.78,z0,wide*.672,high*.615},{x+jaw,z0,wide*.359,high*.454}},color);
        for(double s:sides){
            V brow={x+.693,wide*.793*s,z0+high*.684};
            curve({{brow-X*1.91,.55},{brow,1.012},{brow+V{1.882,-.231*s,-.069},.74},
                   {brow+V{3.6,-.66*s,-.45},.26}},accent,.671,11);
            pip({x+jaw-1.354,wide*.386*s,z0+high*.521},{.793,.55,.292},accent,10);
            pip({x+jaw-1.19,wide*.411*s,z0+high*.603},{.399,.352,.14},COAL,10);
            for(int j=0;j<6;j++){
                double u=j/5.;
                V dot={x+3.17+u*5.33,wide*s*(.81-.189*u),z0+high*(.19-.17*u)};
                pip(dot,{.371,.194,.297},accent,7);
            }
            pip({x+1.59,s*wide*.855,z0+.334*high},{1.068,.746,.754},accent);
            pip({x+1.845,s*wide*.977,z0+.347*high},{.421,.408,.42},AMBER);
            pip({x+1.932,s*wide*1.064,z0+.383*high},{.147,.153,.298},COAL);
            for(int i=0;i<8;i++){
                V a={x+2.32+i*.884,s*(wide*.66-.047*i),z0-high*.537+.075*i};
                cord(a,a-Z*(rex?1.355:.738),rex?.361:.219,CHALK,.064);
            }
        }
        bind(AU_ACCENT);
        V lower={x+2.746,0,z0-high*(rex?1.172:1.04)};
        pip(lower,{jaw*.628,wide*.917,high*.427},accent,12);
    }else{
        V p=camel?V{l+4.19,0,z+10.121}:herb?V{l+11.213,0,z+15.896}:
              bear?V{l+2.842,0,z+1.172}:V{l+2.714,0,z+2.35};
        double r=herb?2.985:bear?3.384:camel?2.459:3.016;
        V base={l*.457,0,z};
        if(camel){
            curve({{base,3.121},{{10.42,0,13.908},2.932},{{12.43,0,14.312},2.287},
                   {{13.35,0,16.39},2.13},{{12.924,0,19.91},1.902},{{13.033,0,22.459},1.891},
                   {{14.77,0,24.271},2.018},{p,1.777}},DUN,1.29,16);
            for(int j=0;j<9;j++){
                V a={11.82+.391*cos(j*.57),0,16.67+j*.949};
                curve({{a,1.269},{a-X*1.09,.84},{a+V{-2.71,.096*sin(j),-1.069},.075}},BROWN,.88,7);
            }
        }else if(herb)curve({{base,r*1.263},{base+V{5.64,0,.798},r*1.286},
                            {interpolate(base,p,.628),r*.896},{p-X*1.68-Z*.871,r*.795},{p,r*.792}},color,1.131,12);
        else curve({{base,r*1.31},{interpolate(base,p,.548),r*1.261},{p,r*.866}},color,1.133);
        size_t skull=m.v.size();
        body({{p.x-r*1.29,p.z,.47*r,.71*r},{p.x-.71*r,p.z+.019*r,.913*r,1.021*r},
              {p.x,p.z,r,1.052*r},{p.x+.56*r,p.z-.051*r,.88*r,.971*r},
              {p.x+1.09*r,p.z-.32*r,.654*r,.703*r},{p.x+1.51*r,p.z-.594*r,.584*r,.434*r}},color,18);
        if(cow)coat(skull,COFFEE,[&](V v){return abs(v.y)-.906+.63*sin(v.z)-.83*(v.x-p.x);});
        if(herb)coat(skull,DUN,[&](V v){return p.z-v.z-.52*r;});
        V nose=p+V{r*(bear?1.369:1.372),0,-r*(cow?.71:.561)};
        pip(nose,{r*(cow?.72:.841),r*.714,r*(cow?.478:.557)},cow?PINK:camel?DUN:color,12);
        for(double s:sides){
            V eye=p+V{r*.693,r*.798*s,r*.211};
            pip(eye,{.409,.291,.30},COAL);
            cord(eye+V{-.401,s*.124,.394},eye+V{.452,-s*.272,.271},.184,color,.158);
            pip(eye+V{.159,s*.223,.071},{.078,.067,.074},FOG,6);
            pip(nose+V{r*.759,r*.317*s,r*.133},{.379,.37,.287},COFFEE);
            if(bear){
                V e=p+V{-.857,r*.733*s,r*.793};
                pip(e,{.954,.893,1.072},ICE,12);
                pip(e+V{.636,.241*s,.067},{.427,.541,.746},GREY,10);
            }
            else if(!herb){
                V ear=p+V{-.657,r*.66*s,r*.613};
                curve({{ear,.707},{ear+V{-.812,(cow?1.794:1.026)*s,.683},.976},
                     {ear+V{-1.384,(cow?2.633:1.567)*s,camel?1.844:1.13},.296}},color,.55);
            }
            if(cow){
                V ear=p+V{-1.66,s*4.069,2.31};
                pip(ear,{1.29,1.715,.693},COFFEE,12);
                if(s>0)box(ear+V{.67,.93,-.46},.847,.239,1.218,MUSTARD,.13,.04);
            }
            if(herb){
                for(int j=0;j<13;j++){
                    double u=j/12.;
                    V mark=interpolate(base+V{4.3,0,1.74},p-X*1.21-Z*1.17,u);
                    mark.y=s*(3.326-.717*u);
                    pip(mark,{.982,.469,.686},j%2?KHAKI:DUN,9);
                }
            }
            if(cow)curve({{p+V{.36,1.971*s,2.153},.702},{p+V{.51,3.524*s,2.787},.42},{p+V{-.33,4.223*s,4.126},.087}},KHAKI);
        }
        if(bear)pip(nose+X*2.323+Z*.431,{1.426,1.675,.991},COAL,12);
        pip(nose+V{.627,0,-r*.486},{1.421,1.783,.361},COFFEE);
        for(double s:sides)cord(nose+V{1.42,s*1.076,-r*.349},nose+V{.404,s*1.343,-r*.451},.111,COFFEE);
        if(camel)for(int n=0;n<9;n++){
            double a=TAU*n/9.;
            V mane=p+V{-2.37,.619*sin(a),1.162+.469*cos(a)};
            cord(mane,mane+V{-.774,.427*sin(a),.735+.124*cos(4*a)},.164,BROWN,.043);
        }
    }
    for(int i=0;i<4;i++){
        double front=i<2?1:-1,side=i%2? -1:1;
        V joint={b.span*front,.55*w*side,b.hip};
        V knee=joint+V{-.12*z*front,.195*w*side,-.47*z};
        V ankle=joint+V{.03*z*front,.229*w*side,-.91*z};
        int paw=camel||cow?COFFEE:color;
        if(gator){
            knee.y+=2.151*side;
            knee.z+=.54;
            ankle.y+=2.041*side;
        }
        bind(i);
        if(rex&&i<2){
            V finger={l*.573,1.067*w*side,z-3.141};
            curve({{{l*.482,.684*w*side,z+.851},1.32},{{l*.391,1.061*w*side,z-2.577},.82},{finger,.77}},color);
            for(int n=-1;n<2;n++)cord(finger+Y*(n*.413),finger+V{1.478,n*.417,-.496},.291,CHALK,.06);
            continue;
        }
        double r=camel?1.126:cow?1.319:bear?1.871:gator?.872:rex?2.694:2.59;
        int shade=cow&&(i==0||i==3)?COFFEE:color;
        curve({{joint+Z*r*1.24,.891*r},{joint,r*1.46},
               {interpolate(joint,knee,.467),r*(camel?1.063:1.368)},
               {knee,r*.907},{knee-Z*(r*.29),r*.779}},shade,i>=2?1.47:1.21,13);
        bind(10+i);
        V hock=interpolate(knee,ankle,.409)+X*((i>=2?-.683:.218)*r);
        curve({{knee+Z*.41,r*.819},{knee,r*.892},{hock,r*(bear?.973:.778)},
               {interpolate(hock,ankle,.778),r*(bear?.749:.497)},{ankle,r*.683}},color,1.151,12);
        if(camel||cow)pip(knee,{.923*r,.91*r,.987*r},camel?BROWN:CHALK,10);
        bind(auPaw(i));
        if(cow||camel){
            V hoof={ankle.x+.254*r,ankle.y,.02};
            loft({rect(hoof,2.239*r,1.829*r,.399),rect(hoof+V{0,0,.67*r},2.32*r,1.94*r,.475),
                  rect(hoof+V{-.261*r,0,1.426*r},1.521*r,1.33*r,.44)},paw,true);
            cord(hoof+X*1.132*r,hoof+V{.933*r,0,.951*r},.092,COAL);
        }else pip(ankle+V{.379*r,0,.848*r-ankle.z},{1.196*r,1.027*r,.79*r},paw,10);
        if(!cow&&!camel)for(int n=-1;n<2;n++){
            V toe=ankle+V{1.221*r,n*.577*r,.421*r-ankle.z};
            pip(toe,{r*.73,r*.394,r*.416},paw);
            if(rex||bear||gator)cord(toe+X*.447*r,toe+V{1.21*r,0,-.24*r},.213*r,COAL,.046*r);
        }
    }
    bind(AU_TAIL);
    if(gator||rex||herb){
        curve({{{-l*.519,0,z+.647},w*.962},{{-.838*l,0,z},w*.811},
               {{-l*1.25,.638,z*.893},w*.621}},color);
        bind(AU_FAN);
        curve({{{-l*1.211,.592,z*.91},w*.649},{{-l*1.817,1.33,z*.709},w*.397},{{-l*2.357,3.14,z*.631},w*.117},
            {{-l*2.519,4.121,z*.648},.184}},color);
        for(int i=0;i<8;i++){
            double u=i/8.;
            V crest={-l*(1.211+1.077*u),.592+2.14*u,z*(.91-.295*u)+w*(.56-.437*u)};
            double r=(1.-.64*u)*(gator?.645:1.092);
            cord(crest-Z*(.713*r),crest+V{-.87*r,0,1.218*r},r,accent,.093);
        }
    }else if(!bear){
        curve({{{-l*.8,0,z+1.131},.682},{{-l*.999,-.263,z*.77},.385},{{-l*1.088,.054,z*.293},.264}},color);
        pip({-l*1.088,.054,z*.298},{.712,.696,1.49},accent);
    }
}
// Span-wise sections. Keep the leading edge rounded and the trailing edge thin
// even when a flipper sweeps aft across more than its own length.
struct FinSection {double x,span,z,chord,thickness;};
static void flipper(double side,initializer_list<FinSection> sections,int dye){
    vector<Ring> rings;
    for(auto f:sections){
        Ring ring;
        for(int i=0;i<14;i++){
            double a=TAU*i/14;
            ring.push_back({f.x+f.chord*cos(a),side*f.span,
                            f.z-side*f.thickness*sin(a)*(1+.32*cos(a))});
        }
        rings.push_back(ring);
    }
    loft(rings,dye);
}

static void aquatic(int id){
    bind(AU_CHEST);
    if(id==AU_P_DLPH){
        // Countershading follows the cheek and tapers into the beak.
        size_t start=m.v.size();
        body({{-8.61,4.162,2.48,2.76},{-6.39,4.51,3.21,3.32},{-3.82,4.91,3.84,3.94},
            {.27,5.13,4.022,4.19},{3.8,5.25,3.96,4.01},{6.23,5.25,3.83,3.8},
            {8.61,5.137,3.39,3.31},{10.28,4.98,2.96,2.85},{11.56,4.86,2.37,2.22},
            {12.37,4.55,1.74,1.34},{12.68,4.29,1.39,.87},{14.67,4.34,1.03,.67},
            {15.72,4.43,.81,.55},{16.15,4.49,.36,.28}},FOG,24);
        auto pattern=[](V v){return 4.25+.36*sin(v.x*.52)-.01*v.x;};
        coat(start,BLUE,[&](V v){return v.z-pattern(v)-1.48+.52*cos(.46*v.x);});
        coat(start,ICE,[&](V v){return pattern(v)-v.z;});
        vector<Ring> fin;
        for(auto f:{Spine{-.7,8.55,2.93,.83},Spine{-1.02,9.59,2.09,.58},
                Spine{-1.51,10.67,1.28,.373},Spine{-2.29,11.81,.84,.271},
                Spine{-3.37,12.78,.47,.152},Spine{-4.21,13.16,.102,.077}}){
            Ring r;
            for(int i=0;i<14;i++){
                double a=TAU*i/14;
                r.push_back({f.x+f.yRadius*cos(a),f.zRadius*sin(a),f.z});
            }
            fin.push_back(r);
        }
        loft(fin,BLUE);
        pip({7.54,0,8.72},{.32,.49,.13},FIELD,10);
        for(double s:sides){
            pip({9.55,3.012*s,5.45},{1.12,.32,.51},NAVY,12);
            pip({9.87,3.16*s,5.48},{.46,.34,.391},COAL,12);
            pip({10.01,3.421*s,5.61},{.103,.105,.118},ICE);
            curve({{{10.42,2.67*s,4.6},.108},{{11.87,1.995*s,4.13},.105},
                   {{12.76,1.37*s,4.14},.094},{{14.73,.99*s,4.21},.073},{{15.97,.51*s,4.37},.046}},NAVY);
        }
        rod({3.024,0,5.19},{5.16,0,5.19},4.075,TEAM,24,4.007);
        for(int n=0;n<2;n++){
            bind(n);
            flipper(n?-1:1,{{4.13,2.17,3.77,2.11,.736},{3.31,4.34,3.06,1.746,.49},
                {1.92,6.06,2.24,1.408,.324},{.51,7.34,1.75,.93,.234},
                {-1.26,8.36,1.43,.48,.145},{-2.26,8.69,1.37,.14,.065}},BLUE);
        }
        bind(AU_TAIL);
        start=m.v.size();
        body({{-13.74,3.08,.76,.91},{-12.27,3.26,1.293,1.77},{-10.249,3.618,1.976,2.41},
              {-8.53,4.19,2.56,2.79},{-7.02,4.36,2.97,3.21}},FOG,20);
        coat(start,BLUE,[](V v){return v.z-5.16-.29*(v.x+9.);});
        coat(start,ICE,[](V v){return 3.46-v.z;});
        bind(AU_FAN);
        for(double s:sides)
            flipper(s,{{-13.43,0,3.13,1.79,.68},{-13.92,1.58,3.16,2.27,.64},
                {-14.26,3.32,3.33,2.01,.54},{-14.68,5.16,3.67,1.44,.36},
                {-15.67,6.8,4.06,.81,.24},{-16.88,7.98,4.34,.125,.082}},BLUE);
    }else{
        size_t start=m.v.size();
        body({{-19.44,4.71,.21,.28},{-17.7,4.68,1.98,2.14},{-15.541,4.73,3.326,3.29},
            {-12.07,5.12,4.78,4.46},{-8.828,5.27,5.39,4.995},{-5.26,5.38,5.68,5.13},
            {-3.109,5.347,5.551,5.037},{.43,5.046,4.329,4.273},{3.81,5.045,3.437,3.539}},PLUM,22);
        coat(start,BERRY,[](V v){return 5.43-v.z+.52*sin(1.12*v.x);});
        coat(start,PINK,[](V v){return 2.73-v.z;});
        // Pigment cut into the mantle stays flush as the camera circles.
        coat(start,BERRY,[](V v){
            double row=8.26+.714*cos(.37*(v.x+7.));
            return .42+.53*cos(1.934*(v.x+5.27))-abs(v.z-row);
        });
        for(double s:sides){
            flipper(s,{{-15.24,.24,5.23,3.91,1.15},{-14.46,2.61,5.35,4.02,.91},
                {-13.07,4.89,5.6,3.64,.68},{-11.34,6.99,5.95,2.2,.39},
                {-10.08,7.96,6.19,.75,.22},{-9.63,8.16,6.27,.16,.114}},BERRY);
            pip({2.672,s*3.143,6.52},{2.57,2.07,2.241},BERRY,14);
            pip({3.45,s*4.157,6.798},{1.79,1.33,1.661},WINE,14);
            pip({3.69,s*4.463,6.78},{1.48,1.27,1.391},MUSTARD,14);
            pip({4.209,s*5.213,6.93},{1.071,.66,.686},COAL,14);
            pip({4.42,s*5.816,7.15},{.206,.138,.197},ICE,8);
        }
        rod({-2.037,0,5.267},{-.553,0,5.267},5.566,TEAM,24,4.891);
        for(int n=0;n<10;n++){
            bind(n<6?n:n+3);
            bool longArm=n==0||n==5;
            double a=TAU*n/10,c=cos(a),s=sin(a),l=longArm?21.61:13.35+1.94*sin(3*a);
            V p={3.12,c*2.48,5.146+s*2.16};
            vector<Curve> rings;
            for(int k=0;k<=18;k++){
                double u=k/18.,club=longArm?.735*exp(-118*(u-.844)*(u-.844)):0;
                V v=p+V{l*u,c*u*6.72+sin(6.3*u+a)*1.69*u,s*u*1.561+1.11*sin(a+8.2*u)*u};
                double r=1.24*(1-.935*u)+club;
                rings.push_back({v,r});
                if(k>=3&&k<17&&(k%2||club>.35)){
                    double q=.345*r;
                    pip(v+V{0,-c*r,-s*r},{q,q,q},PINK,7);
                }
            }
            curve(rings,n%2?PLUM:BERRY,1,12);
        }
    }
}

// Very narrow bevels can quantize to zero area at 1/128 precision.
// Filter those triangles here so the exported packed list remains clean.
static void prune(size_t start,size_t firstSolid){
    size_t source=start,target=start;
    auto point=[](size_t i){
        const Vertex &v=m.v[i];
        return V{round(v.x*128),round(v.y*128),round(v.z*128)};
    };
    for(size_t k=firstSolid;k<m.solids.size();k++){
        size_t end=m.solids[k];
        for(;source<end;source+=3){
            V a=point(source),b=point(source+1),c=point(source+2);
            if((b-a).cross(c-a).len()<.01)continue;
            for(size_t v=0;v<3;v++)m.v[target++]=m.v[source+v];
        }
        m.solids[k]=int(target);
    }
    m.v.resize(target);
}
#include "uniforms.hpp"
#include "wardrobe.hpp"
static void build(const char *name){
    size_t vertexStart=m.v.size(),solidStart=m.solids.size();
    int id=auPersonId(name);
    if(id<0)throw std::runtime_error("Unknown personnel type");
    if(id==AU_P_DLPH||id==AU_P_SQD)aquatic(id);
    else if(auBeast(id).hip>0)creature(id,auBeast(id));
    else{
        Costume c=profile(id);
        for(double s:sides)legs(id,c,s);
        torso(id,c);head(id,c);
        for(double s:sides)arms(id,c,s);
        prop(id,c);
        // Scale headgear about the neck with the same bind as the face.
        double scale=uniform(id);
        if(scale==1.)scale=wardrobe(id,c);
        if(scale!=1.){
            for(size_t i=vertexStart;i<m.v.size();++i){
                auto& v=m.v[i];
                if(v.part==40+AU_HEAD||(v.part==40+AU_ACCENT&&(auFacialRig(id)||id==AU_P_TANY))){
                    v.x*=scale;v.y*=scale;v.z=19.1+(v.z-19.1)*scale;
                }
            }
        }
    }
    prune(vertexStart,solidStart);
    m.part=0;m.joint={};
}
} // namespace personnel
