// Field meshes share the studio coordinate frame. Vertex part selects a rigid
// motion group. Skin and fabric colours remain independent of the team paint.
#pragma once
#include "fleet.hpp"
// Shared enamel and glass swatches in world.frag and blender/au_surface.py.
namespace accent { enum Surface {ArcGlass=150,Serum,Lens,Velvet,Gilt}; }
enum Extra{SKIN=22,BOOTS,FABRIC,GLAZE,LEAF,LEAF2,BARK,STONE,SIDING,ROOF,DECK,CONCRETE,SIGN,RECESS};
void oval(V p,V r,int mat,int n=12){
    vector<Ring> rings;
    for(double theta:{-1.52,-.92,-.44,.0,.44,.92,1.52}){
        Ring a;
        for(int j=0;j<n;j++){
            double phi=TAU*j/n;
            a.push_back(p+V{r.x*cos(theta)*cos(phi),r.y*cos(theta)*sin(phi),r.z*sin(theta)});
        }
        rings.push_back(a);
    }
    shape(rings,mat,true);
}
#include "tailor.hpp"
void person(int style){
    bool civilian=style==41,tech=style==32,suit=style==33,heavy=style==34||style==39,fly=style==35;
    int coat=tech?BRONZE:suit?RUBBER:civilian?SIDING:style==38?IVORY:style==37?CANVAS:style==31?SHADE:int(FABRIC);
    int gear=tech?IVORY:civilian?CANVAS:TEAM;
    int pants=suit?LINK:tech?SHADE:style==31?CANVAS:HULL;
    for(double k:sides)trousers(k,pants,civilian||suit);
    m.part=6;
    shape({rect({0,0,10.96},3.4,4.99,1.3),rect({0,0,13.51},3.42,4.6,1.07),rect({.33,0,17.58},4.85,6.48,1.58),rect({.33,0,19.35},3.46,4.81,1.5)},coat);
    block(0,0,12.33,4.17,5.74,1.22,BOOTS,1.18);
    for(double k:sides){
        block(.18,k*2.63,12.63,2.22,1.35,2.28,LINK,.43);
        if(!civilian){
            rod({1.96,k*1.92,14.21},{1.36,k*1.93,19.09},.48,SHADE);
            block(2.3,k*1.01,15.67,1.04,1.84,2.03,SHADE,.19);
            block(2.44,k*1.01,16.52,.88,1.84,.25,HUB);
        }
    }
    if(tech||fly||heavy||style==30||style==37||style==40){
        block(-2.64,0,16.07,2.67,4.71,6.06,SHADE,.71,.41);
        box({-3.82,0,16.08},.87,3.89,3.56,SHADE,.44,.22);
        box({-3.95,0,17.33},.91,4.02,1.26,CANVAS,.39,.21);
        block(-4.44,0,17.28,.11,1.64,.57,gear);
        for(double k:sides){
            box({-4.26,1.43*k,15.75},.27,.34,3.89,LINK,.087);
            box({-4.45,1.43*k,16.47},.14,.51,.49,HUB,.06);
            box({-2.66,2.31*k,15.85},1.76,.79,2.28,CANVAS,.19,.21);
            box({-2.66,2.51*k,16.63},1.86,.63,.65,LINK,.19,.11);
        }
        if(heavy||fly)for(double k:sides){
            rod({-3.39,k*2.35,13},{-3.39,k*2.35,19.07},1.37,HUB);
            disk(-3.39,k*2.35,18.32,1.46,1.03,TEAM);
            if(fly)disk(-3.39,k*2.35,12.85,1.13,.81,SIGNAL);
        }
    }
    if(!civilian&&!suit){
        for(double k:sides){
            box({1.89,1.88*k,14.14},1.17,1.46,2.48,CANVAS,.22,.12);
            box({1.97,1.88*k,14.66},1.22,1.57,.14,BOOTS,.13);
            rod({1.19,1.62*k,18.63},{2.45,1.71*k,14.97},.31,LINK,7);
            box({-.19,2.51*k,11.73},1.74,.99,1.27,CANVAS,.27,.13);
        }
        rod({-3.56,-2.23,13.44},{-3.56,2.23,13.44},.82,CANVAS,12);
        for(double k:sides)rod({-3.56,1.24*k-.15,13.44},{-3.56,1.24*k+.15,13.44},.884,LINK,10);
    }
    rod({.23,0,18.67},{.63,0,20.2},1.21,SKIN);
    shape({cloth({1.,0,19.32},.91,.92),cloth({.75,0,19.82},1.36,1.19,-.14),
        cloth({.56,0,20.84},1.65,1.44),cloth({.47,0,21.98},1.69,1.48),cloth({.45,0,22.96},1.32,1.24)},heavy?LINK:int(SKIN),true);
    if(!heavy)oval({2.1,0,20.63},{.31,.28,.46},SKIN,8);
    if(!civilian&&!suit){
        int cap=tech?AMBER:style==37?TARP:gear;
        shape({cloth({.28,0,21.63},2.12,1.83,.54),cloth({.27,0,22.34},2.09,1.84,.29),
            cloth({.25,0,22.99},1.85,1.64,.13),cloth({.22,0,23.46},1.39,1.33),
            cloth({.21,0,23.71},.73,.69),cloth({.2,0,23.78},.23,.21)},cap,true);
        shape({cloth({.42,0,21.51},2.33,1.96,.56),cloth({.42,0,21.7},2.37,1.98,.55)},LINK,true);
        shape({cloth({.27,0,22.17},2.16,1.92,.33),cloth({.27,0,22.52},2.11,1.84,.28)},tech?AMBER:SHADE,true);
        for(double k:sides){
            box({.04,k*1.87,22.31},.56,.14,.29,CANVAS);
            rod({.51,k*1.42,21.36},{1.21,k*.83,19.49},.132,LINK,7);
        }
        block(2.07,0,21.36,1.41,2.96,heavy?1.59:.82,WINDOW,.54,.21);
        for(double k:sides)box({.11,k*1.69,20.78},1.53,.82,1.81,SHADE,.29,.16);
    }else{
        oval({.07,0,22.56},{1.93,1.71,1.21},style==41?CANVAS:int(BOOTS));
        block(2.17,0,21.56,1.02,2.84,.53,LINK,.24);
    }
    for(double k:sides){
        m.part=k>0?7:8;
        V shoulder={.51,k*3.02,17.66},elbow={1.1+k*.45,k*3.56,13.58+.25*k},wrist={3.73,k*1.81,14.97};
        if(civilian||tech||suit)wrist={2.13,k*3.16,10.1};
        rod(shoulder,elbow,heavy?1.77:1.34,coat,12,1.04);
        oval(shoulder,{1.45,1.29,1.47},coat);
        V shoulderBand=shoulder*.71+elbow*.29;
        V axis=(elbow-shoulder).unit();
        rod(shoulderBand-axis*.34,shoulderBand+axis*.36,heavy?1.69:1.31,gear,12);
        oval(elbow,{1.11,1.085,1.1},coat,10);
        rod(elbow,wrist,1.08,coat,10,.83);
        oval(wrist,{.99,.89,1.12},civilian?SKIN:BOOTS,9);
        if(tech&&k>0)box(wrist-Z*1.72,4.27,1.45,2.85,BRONZE,.31);
    }
    m.part=6;
    if(!civilian&&!suit&&!tech){
        V v={.43,-.9,.035};
        box({4.16,0,15.66},6.42,1.16,1.45,LINK,.21,.11,v.unit(),Z.cross(v).unit());
        rod({4.7,-1.4,15.74},{6.53,-5.78,15.94},.38,HUB);
        block(4.13,0,14.66,1.11,1.05,1.96,LINK);
    }
}
void animal(int t){
    bool sea=t==44;
    oval({0,0,7},{sea?14.:7.62,sea?4.8:2.76,3.63},HULL);
    if(sea){
        rod({-9,0,7},{-22,0,9},3.1,HULL,12,.9);
        block(-21,0,9,4,11,.74,HULL,1.67);
        rod({-2,0,9},{-5,0,15},2.3,PANEL,8,.11);
    }else{
        oval({7,0,10.12},{3,2.41,3.03},SHADE);
        block(9,0,9.35,4,3,2.45,BOOTS,.71);
        for(double j:sides){
            rod({6,j*1.27,12},{5.2,j*2.05,14.1},1.01,HULL,8,.17);
            for(double k:sides){
                m.part=k*j>0?2:3;
                rod({k*5,j*1.98,6.84},{k*5.18,j*2.01,.4},1.2,SHADE,8,.58);
            }
        }
        m.part=0;
        rod({-6,0,7},{-11,0,10.4},.94,HULL,8,.33);
    }
    block(0,0,9.13,5.31,5.21,2.37,TEAM,.74);
}
void transport(int i){
    // 8-19 earthmovers, rolling stock, utility carriers and specialty vehicles.
    bool hauler=i==8||i==9,small=i==13||i==18;
    double l=small?33:hauler?56:46,w=small?17:hauler?27:23;
    block(0,0,6,l,w-4,6,SHADE,3);
    for(double k:sides){
        int n=small?2:4;
        for(int j=0;j<n;j++)tire((l-12)*(j/(n-1.)-.5),k*(w*.5-1.6),small?3.42:4.52);
        block(0,k*(w*.5-1.7),9.81,l,6,1.9,HUB,1.87);
        lamp({l*.5,k*w*.32,9.63});
    }
    if(hauler){
        cab(0,17.31,-3.91,16.4,21.41);
        vent({17.3,7.82,13.29},14,7.7,9);
        block(-9.3,0,11,35.1,24,6,HULL,2);
        for(double k:sides){
            block(-10,11*k,17.4,34,2.67,9,TEAM,.61);
            for(int j=0;j<5;j++)block(-24.+j*7,11*k,17.4,1.7,3.78,10.2,PANEL);
        }
        for(double u:{-26.,6.1})block(u,0,17.4,2.8,22,10.2,HULL);
        for(int j=0;j<7;j++)block(-22.5+j*4.1,0,14.07,2,20,.81,LINK);
        if(i==9)for(double s:sides)disk(-11,s*5,18,4.6,6,WINDOW);
    }else{
        shape({rect({0,0,9},l,w,3),rect({-1,0,13},l-3,w-2,3),rect({-4,0,17},l-13,w-6,3)},HULL);
        block(l/2-6,0,15.71,4,w-9,2,WINDOW,1.13);
        for(double s:sides)block(-4,s*(w/2-2),12, l*.55,2.76,4,TEAM,.75);
        if(i==14||i==18){
            block(-6,0,17,l*.47,w-4,11.9,i==14?TARP:int(ROOF),2);
            block(7,0,17,9.22,w-3,6.88,WINDOW,1.2);
            block(6.7,0,21,9.92,w-3,1.3,PANEL,1.6);
        }else if(i==15){
            for(double k:sides)rod({-21,k*4.3,17},{6,k*4.3,17},4.46,BRONZE);
        }else{
            vent({-l*.28,0,17.22},6.54,w*.42,5);
            m.part=1;disk(0,0,17.82,7.13,2.8,LINK);
            block(0,0,19.56,12,11,4.37,TEAM,2.11);
            if(i==11||i==12||i==17){
                for(int j=0;j<4;j++)disk(0,0,22.28+j*1.56,5.22-j*.89,.72,j%2?SIGNAL:HUB);
                oval({0,0,28},{2.24,2.24,3.79},i==12?SIGNAL:WINDOW);
            }else if(i==16){
                for(double k:sides)box({0,k*4.72,23},25,6,7,PANEL,.58,.31,{.93,0,.367},Y);
            }else{
                for(double s:sides)block(0,s*4.64,22,9.5,2.7,3.28,PANEL);
                rod({0,0,21.31},{i==10?17.:24.,0,21.31},.92,SHADE);
            }
        }
    }
}
void sky(int i){
    if(i==24){
        oval({0,0,17},{39,16,16},HULL,22);
        for(double k:sides)block(-28,k*13,17,16,7,15,TEAM,2);
        block(0,0,4,31,11,7,SHADE,3);return;
    }
    if(i==25){
        disk(0,0,7,20,3,LINK,36);disk(0,0,9,19,2,TEAM,36);
        oval({0,0,11},{15,15,5},WINDOW,24);
        for(int j=0;j<12;j++)disk(17*cos(j*TAU/12),17*sin(j*TAU/12),10.23,1.12,.56,SIGNAL);
        return;
    }
    bool heli=i==21||i==22;
    oval({2,0,9},{heli?16.:24.,heli?6.3:4.3,heli?6.7:4.34},HULL);
    oval({heli?10.:12.,0,11},{7,4.22,4.38},WINDOW);
    if(heli){
        rod({-7,0,9},{-34,0,14},4.31,PANEL,12,1.29);
        block(-31,0,16,6.54,1.46,8.46,TEAM,.24);
        for(double k:sides){
            block(-1,k*5.14,10,10,2.04,6.41,TEAM);
            rod({-9,k*4,1},{10,k*4,1},.47,LINK);
            for(double x:{5.,-6.})rod({x,k*4,1},{x,k*2,5},.44,HUB);
        }
        rod({0,0,13},{0,0,19},1.06,HUB);m.part=9;
        for(int j=0;j<4;j++){
            V d={cos(j*TAU/4),sin(j*TAU/4),0};
            box(d*14+Z*19,27,1.29,.28,LINK,.21,.07,d,Z.cross(d));
        }
    }else{
        for(double k:sides){
            shape({{{13,0,8},{-12,26*k,8},{-17,26*k,8},{-11,0,8}},
                   {{13,0,9},{-12,26*k,9},{-17,26*k,9},{-11,0,9}}},PANEL);
            rod({-22,k*4.31,9},{-.5,k*4.31,9},3.17,HUB);
            box({-16,k*4,14},8,1.71,12,TEAM,.61,.18,{.92,0,.392},Y);
            block(-16,k*7,9,7.4,13,1.24,HULL,2.6);
            block(-12,k*23,9.1,4.8,5.88,.42,TEAM,1.77);
        }
    }
}
void ship(int i){
    double l=i==27?121:i==28?64:87,w=i==27?33:i==28?24:19;
    shape({rect({0,0,-2},l-9,w-6,5),rect({0,0,5},l,w,8),rect({0,0,6},l,w,8)},SHADE);
    block(0,0,6,l-1,w-1,1.25,DECK,8);
    if(i==27){
        block(0,0,8,l,w+3,3,PANEL,7);
        for(int j=-4;j<5;j++)block(11*j,-5,9.56,7,1,.27,IVORY);
    }
    if(i==29){
        oval({0,0,4},{l*.48,10,6},SHADE);block(0,0,11,12,5,7,TEAM);return;
    }
    double y=i==27?10:0;
    block(-6,y,11.5,18,10,12,HULL,1.5);block(-5,y,16,19,11,3,WINDOW);
    block(-5,y,18.15,20,12,1.36,TEAM);whip({-5,y,18},13.72);
    for(double j:sides)block(2,j*(w*.5-.68),4,19,2,3,TEAM);
    if(i!=27){
        m.part=1;disk(18,0,9,5,6,HULL);rod({18,0,11},{32,0,13},1,SHADE);
    }
}
void fan(V p,double r){
    rod(p,p+Z*.9,r,LINK,20);
    rod(p+Z*.91,p+Z*1.16,r*.81,GRILLE,20);
    for(int j=0;j<8;j++){
        double a=j*TAU/8;
        V d={cos(a),sin(a),0};
        box(p+d*(r*.4)+Z*1.34,r*.72,r*.18,.42,HUB,.22,0,d,Z.cross(d));
    }
    rod(p+Z*1.12,p+Z*1.56,r*.23,STEEL);
}
void pod(V o,double l,double w,double z,int mat,int accent){
    box(o+Z*(z*.5),l,w,z,mat,2.4,.63);
    box(o+Z*.99,l+1,w+1,2.7,LINK,1.64);
    box(o+Z*(z*.71),l+.7,w+.7,z*.18,GLAZE,2.12);
    box(o+Z*(z-.86),l+.88,w+.88,1.94,accent,2.08);
    box(o+Z*z,l-2.1,w-2.1,1.04,ROOF,1.1);
    for(double k:sides){
        for(int j=0;j<=int(l/6);j++)
            box(o+V{(l-4)*(j/max(1.,floor(l/6))-.5),w*.5*k,z*.71},.77,1.21,.216*z,HUB);
        for(int j=0;j<=int(w/6);j++)
            box(o+V{l*.5*k,(w-4)*(j/max(1.,floor(w/6))-.5),z*.71},1.21,.77,.216*z,HUB);
    }
    if(l>17&&w>14)fan(o+V{l*.21,0,z+.56},min(w*.29,5.3));
}
void stack(V p,double h,double r,int mat){
    rod(p,p+Z*(h*.72),r*1.51,SHADE,16,r);
    rod(p+Z*(h*.6),p+Z*h,r,PANEL,16);
    for(double k:{.69,.85,.96})rod(p+Z*(h*k),p+Z*(h*k+1.6),r+.43,mat,16);
    rod(p+Z*h,p+Z*(h+.47),r*.7,GRILLE);
    rod(p+Z*h+X*r,p+Z*(h+1.4)+X*r,.76,RED);
}
void hangar(double x,double y,double l,double w,double h,int mat){
    block(x,y,h*.5+2,l,w,h,HULL,1.45);
    shape({rect({x,y,h+1},l+1,w+1,1),rect({x,y,h+9},l-14,w+1,1)},ROOF);
    for(double j:sides){
        for(int i=-2;i<=2;i++)block(x+l*.5*j,y+i*w*.19,h*.5+1,2.56,2.21,h,mat);
        block(x+j*(l*.5-3.5),y,h+5.54,2.82,w+2,7,mat,.67);
    }
    block(x,y+w*.5,h*.46+1,l-8,1.8,h*.91,RECESS,.15);
    for(int i=0;i<=6;i++)block(x,y+w*.5+1,i*h*.116+2,l-9,.62,.47,HUB);
    for(int j=-1;j<=1;j++)block(x+j*l*.31,y+w*.5+1,h*.92+1,l*.048,.64,.35,LIGHT);
    for(int j=-2;j<=2;j++)block(x,y+j*w*.198,h+9.11,l-14,1.84,1.71,HUB);
}
void mast(V p,double h){
    for(double k:sides)for(double j:sides)
        rod(p+V{j*5,k*5,0},p+V{j*1.44,k*1.44,h},.76,HUB,7);
    for(int j=0;j<6;j++)box(p+Z*(h*j/6),10.-j*1.19,10.-j*1.19,1.37,j%2?TEAM:STEEL);
    box(p+Z*h,5.12,5.12,2.4,LINK);
    rod(p+Z*h,p+Z*(h+6),.46,STEEL);rod(p+Z*(h+6),p+Z*(h+7.81),.91,RED);
}
void dish(V a,double r){
    V d={.3,.72,.627};
    rod(a-Z*9,a,2.34,HUB);
    rod(a,a+d*4,r*.19,LINK,20,r*.73);
    rod(a+d*4,a+d*7,r*.78,IVORY,28,r);
    rod(a+d*7,a+d*7.34,r*.93,SIDING,28);
    rod(a+d*6,a+d*(r*.55+7),.56,STEEL);
    rod(a+d*(r*.55+6),a+d*(r*.55+8),1.42,SIGNAL);
}
#include "industrial.hpp"
void site(int i){
    if(i>=50&&i<=52){serviceCourt(i);return;}
    // A building uses a 100-unit wide isometric foundation. Game class and
    // footprint choose the type and final scale, independently of map rotation.
    int c=i>=70?int(ROOF):int(TEAM);
    if(i==60||i==61||i==62||i==63){
        disk(0,0,1.52,27,3.04,CONCRETE,16);disk(0,0,4,23,4,LINK,16);
        if(i==60){
            disk(0,0,10,21,11,HULL,16);disk(0,0,15,22.5,4,TEAM,16);
            disk(0,0,18,18,3,ROOF,16);fan({0,0,20},9);
        }else if(i==61){
            stack({0,0,6},55,8,TEAM);
            for(int j=0;j<4;j++)disk(0,0,38+j*6,15-j*1.7,2.41,j%2?SIGNAL:HUB);
            oval({0,0,67},{7,7,7},SIGNAL);
        }else if(i==62){
            disk(0,0,14,13,17,HULL);
            disk(0,0,21,15,3,TEAM);m.part=1;
            block(0,0,29,27,19,13,PANEL,4);
            for(double k:sides)block(12,k*6,32,30,5,5,LINK);
        }else{mast({0,0,5},40);dish({0,0,49},17);}
        return;
    }
    block(0,0,1.12,69,69,3.41,CONCRETE,5);
    block(0,0,2.73,65,65,1.13,APRON,4);
    for(double k:sides){
        block(27*k,31,3.38,8,.55,.23,STRIPE);
        block(31,27*k,3.38,.55,8,.23,STRIPE);
    }
    if(i==53){districtPower();return;}
    if(i==56||i==57||i==58){productionHall(i);return;}
    if(i==54||i==55){
        pod({-16,15,3},27,30,21,HULL,TEAM);
        for(double k:sides){
            V a={k*13,-10,3};
            rod(a,a+Z*9,13.5,SHADE,24,12);
            rod(a+Z*9,a+Z*33,12,HULL,24,8);
            rod(a+Z*33,a+Z*45,8,PANEL,24,10.4);
            for(double j:{9.,29.,44.})rod(a+Z*j,a+Z*(j+2.44),j==9?13:10.92,TEAM,24);
            rod(a+Z*46,a+Z*47,9.1,i==55?SIGNAL:GRILLE,24);
            for(int j=0;j<8;j++){
                V d={cos(j*TAU/8),sin(j*TAU/8),0};
                rod(a+d*12+Z*8,a+d*8+Z*32,.88,HUB);
            }
        }
        for(int j=0;j<3;j++){
            double x=5+j*8;
            rail({{x,2,15},{x,18,15},{x,24,9},{x,24,4}},2.33,j%2?BRONZE:STEEL);
        }
        if(i==54)stack({-26,-21,4},56,3.02,TEAM);
    }else if(i==59||i==65){
        pod({-9,-9,3},41,41,26,HULL,TEAM);
        pod({19,-13,3},17,32,36,PANEL,c);
        for(int j=0;j<2;j++)pod({j*31.-14,21,3},28,17,13,HULL,c);
        if(i==59)dish({-12,-10,40},21);
        else oval({-12,-10,31},{16,16,17},GLAZE);
    }else if(i==64||i==67){
        block(0,0,4,63,61,2.42,HUB,3);
        for(double s:sides)for(double k:sides){
            V a={17*s,16*k,6};
            rod(a,a+Z*.3,12,SHADE,20);
            for(double j:sides)box(a+Y*(4*j)+Z*.6,13,1.74,.52,IVORY);
            box(a+Z*.62,1.82,10,.52,IVORY);
        }
        pod({-21,-24,6},14,12,27,HULL,c);whip({-23,-26,33},13);
    }else if(i==66){
        pod({-16,-15,3},25,26,18,HULL,c);
        rod({5,5,4},{5,5,32},22.34,SHADE,28,12.32);
        for(int j=0;j<5;j++)disk(5,5,17+j*5,19-j*1.3,2,j%2?SIGNAL:c);
        oval({5,5,39},{10,10,12},GLAZE);
    }else if(i==68){
        block(0,-18,9,62,19,12,HULL,1.3);
        for(double a:sides)block(a*24,9,6,12,42,7,PANEL);
        mast({18,-18,13},29);
    }else if(i==69){
        block(0,0,12,64,20,19,CONCRETE,2);
        block(0,0,21,65,21,3,TEAM);
    }else if(i==70){
        pod({-7,-11,3},47,31,17,SIDING,RED);
        for(double k:sides){
            block(18*k,16,10,2,2,15,ROOF);
            block(18*k,16,6.6,6,6,6,RED);
        }
        block(0,16,17.6,50,18,3.1,IVORY,.81);
        block(0,16,19.32,50.3,18.3,1.7,RED,.81);
        block(27,17,14.1,2,2,22,STEEL);block(27,17,25.2,3,10,9,RED);
    }else if(i==71||i==72){
        int n=i==71?3:7;
        for(int j=0;j<n;j++)pod({-4.,-4.,3.+j*10},51,49,10,SIDING,CONCRETE);
        pod({-9,-12,3.+n*10},21,21,6,HUB,ROOF);
        for(int j=0;j<3;j++)fan({13,11.*j-12,n*10.+3.6},4.06);
    }else if(i==73){
        pod({-5,0,3},47,41,17,SIDING,ROOF);
        shape({rect({-5,0,20},52,46,1),rect({-5,0,34},47,2,1)},ROOF);
        block(-16,-10,29,5,5,18,STONE);
    }else if(i==74){
        pod({0,0,3},54,53,14,CONCRETE,LINK);block(0,0,17,53,51,3,HUB,4);
        fan({-9,0,19},11);
    }else if(i==75){
        mast({-12,-6,4},59);pod({15,-7,3},22,28,17,SIDING,BRONZE);
        for(double s:sides)disk(9+s*14,18,10,10,14,STEEL,16);
    }else if(i==76){
        pod({-11,-11,3},38,32,21,SIDING,ROOF);
        block(0,0,34,16,5,3,RED);block(0,0,34,5,16,3,RED);
    }else if(i==77){
        hangar(0,-4,48,51,20,STEEL);
    }else {
        pod({0,0,3},49,51,31,STONE,ROOF);
        block(0,0,37,39,39,6,SIDING,3);mast({12,12,39},24);
    }
}
#include "grove.hpp"
void tree(int t){
    if(t>=82)palm(t);
    else canopy(t==80);
    groundCover(t);
}
