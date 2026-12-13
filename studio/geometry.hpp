// Aurora II. Shared hard-surface geometry for the native voxel bake and turntable.
#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
using namespace std;
constexpr double TAU=6.283185307179586;
struct V {
    double x,y,z;
    V operator+(V b) const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(double k) const{return {k*x,k*y,k*z};}
    double dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double len()const{return sqrt(dot(*this));}
    V unit()const{return *this*(1/max(1e-12,len()));}
};
constexpr V X={1,0,0},Y={0,1,0},Z={0,0,1};
enum Paint{VOID, HULL, PANEL, SHADE, EDGE, RUBBER, LINK, HUB, BOLT, GRILLE, TEAM, IVORY, WINDOW, LIGHT, RED, AMBER, CANVAS, STEEL, BRONZE, SIGNAL, FADE, TARP};
struct Vertex{float x,y,z,nx,ny,nz,material,edge,part,px,py,pz;};
struct Mesh {
    vector<Vertex> v;
    vector<int> solids;
    int part=0;
    V joint={};
    void finish(){solids.push_back(v.size());}
} m;
void put(V p,V n,int c,double e){m.v.push_back({float(p.x),float(p.y),float(p.z),float(n.x),float(n.y),float(n.z),float(c),float(e),float(m.part),float(m.joint.x),float(m.joint.y),float(m.joint.z)});}
void face(V a,V b,V c,int mat,double edge=0){
    V n=(b-a).cross(c-a).unit();
    put(a,n,mat,edge);put(b,n,mat,edge);put(c,n,mat,edge);
}
using Ring=vector<V>;
void shape(const vector<Ring>& rings,int mat,bool smooth=false,double trim=-1){
    int N=rings[0].size();
    for(int j:{0,int(rings.size()-1)}){
        const auto& r=rings[j];
        for(int i=1;i<N-1;i++){
            if(j)face(r[0],r[i],r[i+1],mat);
            else face(r[0],r[i+1],r[i],mat);
        }
    }
    for(int j=1;j<int(rings.size());j++){
        const auto& a=rings[j-1];const auto& b=rings[j];
        double e=(j==1||j==int(rings.size()-1))?max(0.,trim):0;
        for(int i=0;i<N;i++){
            int k=(i+1)%N;
            if(smooth){
                auto normal=[&](int q){return (a[(q+1)%N]-a[(q+N-1)%N]).cross(b[q]-a[q]).unit();};
                V l=normal(i),r=normal(k);
                put(a[i],l,mat,e);put(a[k],r,mat,e);put(b[k],r,mat,e);
                put(b[k],r,mat,e);put(b[i],l,mat,e);put(a[i],l,mat,e);
            }else{
                face(a[i],a[k],b[k],mat,e);
                face(b[k],b[i],a[i],mat,e);
            }
        }
    }
    m.finish();
}
Ring rect(V o,double l,double w,double corner,V x=X,V y=Y){
    double u=l/2,v=w/2,c=max(.0001,min({corner,u*.99,v*.99}));
    return {o-x*(u-c)-y*v,o+x*(u-c)-y*v,o+x*u-y*(v-c),o+x*u+y*(v-c),o+x*(u-c)+y*v,o-x*(u-c)+y*v,o-x*u+y*(v-c),o-x*u-y*(v-c)};
}
void box(V o,double l,double w,double h,int mat,double cut=.035,double b=.06,V x=X,V y=Y){
    V z=x.cross(y);
    b=min({b,l*.27,w*.27,h*.34});
    auto ring=[&](double a,double t){return rect(o+z*a,l-2*t,w-2*t,cut-.55*t,x,y);};
    if(b<=.01)shape({ring(-h*.5,0),ring(h*.5,0)},mat);
    else shape({ring(-h*.5,b),ring(-h*.5+b,0),ring(h*.5-b,0),ring(h*.5,b)},mat,false,1);
}
void block(double x,double y,double z,double l,double w,double h,int c,double cut=.06,double bevel=.1){
    box({x,y,z},l,w,h,c,cut,bevel);
}
void rod(V a,V b,double r,int mat,int n=12,double end=-1,double bevel=.03){
    if(end<=0)end=r;
    V dir=(b-a).unit(),x=dir.cross(abs(dir.z)<.91?Z:Y).unit(),y=dir.cross(x);
    auto ring=[&](V o,double rad){
        Ring t;
        for(int i=0;i<n;i++)t.push_back(o+(x*cos(TAU*i/n)+y*sin(TAU*i/n))*rad);
        return t;
    };
    double k=min({bevel,(b-a).len()*.27,r*.23,end*.23});
    if(k<.012)shape({ring(a,r),ring(b,end)},mat,n>=10);
    else shape({ring(a,r-k),ring(a+dir*k,r),ring(b-dir*k,end),ring(b,end-k)},mat,n>=10,1);
}
void disk(double x,double y,double z,double radius,double h,int c,int n=24){
    rod({x,y,z-h*.5},{x,y,z+h*.5},radius,c,n,-1,min(.13,h*.22));
}
void rail(vector<V> path,double r,int c){
    for(size_t j=1;j<path.size();j++)rod(path[j-1],path[j],r,c,8);
}
void arc(V o,V a,V b,double r,double start,double stop,double d,int c,int count=14){
    V prev;
    for(int i=0;i<=count;i++){
        double t=start+(stop-start)*i/count;V p=o+(a*cos(t)+b*sin(t))*r;
        if(i)rod(prev,p,d,c,8);
        prev=p;
    }
}
// Industrial stencil digits, created from seven short painted strokes.
void label(V center,V u,V v,double h,int id,int ink=IVORY){
    const int mask[]={119,36,93,109,46,107,123,37,127,111};
    int digits=id>99?3:2;
    for(int k=digits-1;k>=0;k--,id/=10){
        V o=center+u*((k-(digits-1)*.5)*h*.71);
        for(int j=0;j<7;j++)if(mask[id%10]&(1<<j)){
            bool flat=j%3==0;
            V p=o+v*(h*(flat?(.5-j/6.):(j<3?.25:-.25)))+u*(flat?0:h*(j%3==1?-.236:.236));
            box(p,h*(flat?.505:.117),h*(flat?.115:.442),.038,ink,.018,0,u,v);
        }
    }
}
