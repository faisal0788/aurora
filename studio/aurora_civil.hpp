// Stand-alone CPU geometry compilation. Include after studio/world.hpp.
#pragma once
#include <cstring>
#include <stdexcept>
namespace civil {
inline constexpr int WALL=131, BRICK=132, CREAM=133, REDTILE=134, COPPER=135, MARBLE=136, STUCCO=137, POST=138, GLASS=139, LIT=140, TAR=141, SLATES=142, MORTAR=143, TERRA=144, WATER=145, SAND=146, VINE=147, BLUE=148, INK=149;
struct Plan {const char* name;int slot;double w,d;int color;};
inline constexpr Plan list[]={
#define CV_PLAN(name,slot,w,d,color) {#name,slot,w,d,color},
#include "civil_plans.inc"
#undef CV_PLAN
};
struct Pivot {
    int part=m.part; V pin=m.joint;
    Pivot(int id,V a){m.part=id;m.joint=a;}
    ~Pivot(){m.part=part;m.joint=pin;}
};
inline V xy(double a){return {cos(a),sin(a),0};}
inline void quad(V a,V b,V c,V d,int mat,double edge=.0){
    face(a,b,c,mat,edge);
    face(c,d,a,mat,edge);
}
inline void beam(V a,V b,double r,int mat,int n=6){
    if((b-a).len()>.006)rod(a,b,r,mat,n,-1,0);
}
struct View {
    V o={0,0,2.58},u=X,v=Y;
    V at(double x=0,double y=0,double z=0)const{return o+u*x+v*y+Z*z;}
    View to(double x=0,double y=0,double z=0,double turn=0)const{
        double a=turn*TAU*.25,c=cos(a),s=sin(a);
        return {at(x,y,z),u*c+v*s,v*c-u*s};
    }
    void b(double x,double y,double z,double w,double d,double h,int mat)const{
        V a=at(x-w*.5,y-d*.5,z),p=a+u*w,q=p+v*d,r=a+v*d,k=Z*h;
        quad(a,r,q,p,mat);quad(a+k,p+k,q+k,r+k,mat);
        quad(a,p,p+k,a+k,mat);quad(p,q,q+k,p+k,mat);
        quad(q,r,r+k,q+k,mat);quad(r,a,a+k,r+k,mat);
    }
    void chamfer(double x,double y,double z,double w,double d,double h,double cut,int mat)const{
        box(at(x,y,z+h*.5),w,d,h,mat,cut,.0,u,v);
    }
    void pane(double x,double y,double z,double w,double h,int mat)const{
        V a=at(x+w*.5,y,z),p=a-u*w;
        quad(a,p,p+Z*h,a+Z*h,mat);
    }
    void tile(double x,double y,double z,double w,double d,int mat)const{
        V a=at(x-w*.5,y-d*.5,z);
        quad(a,a+u*w,a+u*w+v*d,a+v*d,mat);
    }
    void c(double x,double y,double z,double r,double h,int mat,int n=12,double rt=-1)const{
        rod(at(x,y,z),at(x,y,z+h),r,mat,n,rt,0);
    }
    void link(double x,double y,double z,double xx,double yy,double zz,double r,int mat,int n=6)const{
        beam(at(x,y,z),at(xx,yy,zz),r,mat,n);
    }
    void rim(double x,double y,double z,double w,double d,double rw,double rd,double h,int mat,double cut=0)const{
        if(cut>0){
            shape({rect(at(x,y,z),w,d,cut,u,v),rect(at(x,y,z+h),rw,rd,cut,u,v)},mat);
            return;
        }
        auto band=[&](double k,double a,double b){
            V p=at(x-a*.5,y-b*.5,k);
            return Ring{p,p+u*a,p+u*a+v*b,p+v*b};
        };
        shape({band(z,w,d),band(z+h,rw,rd)},mat);
    }
    void cap(double x,double y,double z,double r,double h,int mat,int n=16,double stretch=1)const{
        vector<Ring> rings;
        for(double a:{0.,.40,.86,1.23,1.548}){
            Ring p;
            for(int j=0;j<n;j++){
                double s=TAU*j/n;
                p.push_back(at(x+r*cos(a)*cos(s),y+stretch*r*cos(a)*sin(s),z+h*sin(a)));
            }
            rings.push_back(p);
        }
        shape(rings,mat,true);
    }
    void rails(double x,double y,double z,double len,double h,int mat=IRON,double pitch=3.4)const{
        int n=max(1,int(ceil(len/pitch)));
        b(x,y,z+h-.12,len+.21,.21,.21,mat);
        b(x,y,z+h*.44,len,.14,.14,mat);
        for(int j=0;j<=n;j++)b(x+len*(double(j)/n-.5),y,z,.17,.19,h,mat);
    }
    void stairs(double x,double y,double z,double w,double d,double h,int n=6,int mat=MORTAR)const{
        for(int j=0;j<n;j++)b(x,y+d*((j+.5)/n),z,w,d/n,h*(1.-double(j)/n),mat);
    }
    void podium(double w,double d,double h=1.2,int mat=MORTAR)const{
        chamfer(0,0,0,w,d,h,.69,mat);
        b(0,0,h,w-.45,d-.45,.16,CREAM);
    }
    void parapet(double w,double d,double z,double h=.9,int mat=CREAM,double l=.59)const{
        for(double s:sides){
            b(0,s*(d-l)*.5,z,w,l,h,mat);
            b(s*(w-l)*.5,0,z,l,d-2*l,h,mat);
        }
    }
    void strip(double x,double y,double z,double w,double d,double h,int mat)const{
        b(x,y,z,w,d,h,mat);
        b(x,y,z+h,w+.2,d+.2,.17,CREAM);
    }
    void arch(double x,double y,double z,double w,double h,double thick,int col,int count=12)const{
        double a=w*.5;
        for(int j=0;j<count;j++){
            double t=TAU*.5*j/count,t2=TAU*.5*(j+1)/count;
            link(x+a*cos(t),y,z+h*sin(t),x+a*cos(t2),y,z+h*sin(t2),thick,col);
        }
    }
    void ring(double x,double y,double z,double r,double thick,int mat,int n=16)const{
        for(int j=0;j<n;j++)link(x+r*cos(TAU*j/n),y+r*sin(TAU*j/n),z,
            x+r*cos(TAU*(j+1)/n),y+r*sin(TAU*(j+1)/n),z,thick,mat);
    }
    void mark(double x,double y,double z,double w,double h,int col,int n=5)const{
        for(int j=0;j<n;j++){
            double left=x+w*((j+.5)/n-.5),s=w/n;
            pane(left,y,z,s*.54,h,col);
            int cut=j%3;
            if(cut!=1)pane(left+s*.21,y+.029,z+h*.31,s*.29,h*.36,INK);
            else pane(left-s*.16,y+.029,z+h*.13,s*.26,h*.61,INK);
        }
    }
    void vent(double x,double y,double z,double w,double d,double h=1.61)const{
        b(x,y,z,w,d,h,LOUVER);
        b(x,y,z+h,w+.18,d+.17,.19,IRON);
        tile(x,y,z+h+.22,w-.5,d-.4,RECESS);
        for(int j=0;j<5;j++)b(x+w*(j-2)*.18,y,z+h+.23,.26,d-.31,.11,RIB);
    }
    void mast(double x,double y,double z,double h)const{
        c(x,y,z,.73,h*.22,IRON,8);
        c(x,y,z+h*.2,.31,h*.8,STEEL,8,.11);
        c(x,y,z+h,.22,.37,RED,8);
        for(double t:{.53,.67,.81})b(x,y,z+h*t,h*.34,.19,.17,WALL);
    }
    void spire(double x,double y,double z,double w,double h,int col=SLATES)const{
        rim(x,y,z,w,w,.42,.42,h,col);
        c(x,y,z+h-.17,.19,1.8,BRONZE,7,.07);
    }
    void shutter(double x,double y,double z,double w,double h,int col)const{
        pane(x,y,z,w,h,INK);
        for(int k=0;k<5;k++)pane(x,y+.08,z+h*(.01+.195*k),w-.4,h*.17,col);
    }
    #include "civil_facades.hpp"
    #include "civil_public.hpp"
    #include "civil_landmarks.hpp"
    #include "civil_props.hpp"
    #include "civil_industry.hpp"
    void draw(const Plan& p)const{
        double w=p.w,d=p.d;
        switch(p.slot){
            #include "civil_dispatch.inc"
            default:throw std::invalid_argument(p.name);
        }
    }
};
inline const Plan* lookup(const char* id){
    #define AU_ALIAS(name,art) if(!std::strcmp(id,#name))id=#art;
    #include "civil_aliases.inc"
    #undef AU_ALIAS
    for(auto& info:list)if(!std::strcmp(id,info.name))return &info;
    return nullptr;
}
inline void build(const char* id){
    auto p=lookup(id);
    if(!p)throw std::invalid_argument(id);
    m=Mesh{};
    View{}.draw(*p);
    auto pos=[](Vertex v){return V{round(v.x*128.),round(v.y*128.),round(v.z*128.)};};
    size_t end=0;
    for(size_t i=0;i<m.v.size();i+=3){
        V a=pos(m.v[i]),b=pos(m.v[i+1]),c=pos(m.v[i+2]);
        if((b-a).cross(c-a).len()>.01)for(int k=0;k<3;k++)m.v[end++]=m.v[i+k];
    }
    m.v.resize(end);m.solids.clear();m.finish();
}
}
