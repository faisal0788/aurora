// Shared modelling details. World +X is forward. All moving joints are local.
struct Joint {
    int previous = m.part;
    V old = m.joint;
    Joint(int part,V pin={} ) {m.part=part;m.joint=pin;}
    ~Joint(){m.part=previous;m.joint=old;}
};
inline V course(double a){return {cos(a),sin(a),0};}
inline V rise(double a){return {cos(a),0,sin(a)};}
inline void quad(V a,V b,V c,V d,int mat,double e=0){
    face(a,b,c,mat,e);face(c,d,a,mat,e);
}
// A lightweight folded plate, for thin panels, trim and painted stencils.
inline void slab(V o,double l,double w,double h,int mat,V x=X,V y=Y){
    auto a=x*(.5*l), b=y*(.5*w), c=x.cross(y)*(.5*h);
    V k=o-a-b-c, p=o+a-b-c,q=o+a+b-c,r=o-a+b-c;
    c=c*2;
    quad(k,r,q,p,mat);quad(k+c,p+c,q+c,r+c,mat);
    quad(k,p,p+c,k+c,mat,.2);quad(p,q,q+c,p+c,mat,.2);
    quad(q,r,r+c,q+c,mat,.2);quad(r,k,k+c,r+c,mat,.2);
}
inline void p(V o,double l,double w,double h,int mat,double c=.29,double b=.12){
    box(o,l,w,h,mat,c,b);
}
inline void tube(V a,V b,double r,int mat,int n=9,double end=-1){
    rod(a,b,r,mat,n,end,0);
}
inline void button(V a,double radius,double h,int mat,int n=14){
    tube(a-Z*(h*.5),a+Z*(h*.5),radius,mat,n);
}
inline void pointed(V a,V b,double l,int mat,int n=10){
    V axis=(b-a).unit(),u=axis.cross(abs(axis.z)<.9?Z:Y).unit(),v=axis.cross(u);
    for(int j=0;j<n;j++) {
        V p=a+(u*cos(TAU*j/n)+v*sin(TAU*j/n))*l,q=a+(u*cos(TAU*(j+1)/n)+v*sin(TAU*(j+1)/n))*l;
        face(a,q,p,mat);face(p,q,b,mat);
    }
}
inline void bar(V a,V b,double r,int mat,int n=6){
    if((b-a).len()>.02)tube(a,b,r,mat,n);
}
inline void line(initializer_list<V> path,double r,int mat){
    auto last=path.begin();
    for(auto i=last+1;i<path.end();++i){bar(*last,*i,r,mat);last=i;}
}
inline void ring(V o,V x,V y,double r,double b,int mat,int count=18,double lo=0,double hi=TAU){
    for(int i=0;i<count;++i){
        double a=lo+(hi-lo)*i/count,v=lo+(hi-lo)*(i+1)/count;
        bar(o+(x*cos(a)+y*sin(a))*r,o+(x*cos(v)+y*sin(v))*r,b,mat);
    }
}
inline void plate(V center,double l,double w,double h,int mat,double bevel=.18){
    p(center,l,w,h,mat,max(.2,bevel*2),bevel);
}
inline void grate(V center,double l,double w,int count,V x=X,V y=Y){
    V n=x.cross(y);
    slab(center,l,w,.26,HUB,x,y);
    slab(center+n*.15,l-.4,w-.4,.12,GRILLE,x,y);
    for(int i=0;i<count;++i)slab(center+n*.26+x*(((i+.5)/count-.5)*(l-.8)),(l-.8)/count*.45,w-.78,.21,LINK,x,y);
}
inline void lampPair(V c,double halfWidth) {
    for(double s:sides){
        V mid=c+Y*(halfWidth*s);
        p(mid,.93,2.49,1.19,HUB,.24,.08);
        for(double u:sides)tube(mid+Y*(u*.54),mid+Y*(u*.54)+X*.58,u*s<0?.45:.32,u*s<0?LIGHT:AMBER,10);
        slab(mid+Z*.63,1.28,2.62,.13,EDGE);
    }
}
inline void cover(V c,double r,int mat){
    button(c,r+.27,.44,GRILLE,18);
    disk(c.x,c.y,c.z+.26,r,.56,mat,20);
    line({c+V{0,-.54,.56},c+V{0,-.54,.87},c+V{0,.54,.87},c+V{0,.54,.56}},.085,HUB);
    for(int j=0;j<6;j++)button(c+course(j*TAU/6)*(.8*r)+Z*.57,.105,.14,BOLT,6);
}
inline void aerial(V a,double h){
    button(a,.37,.8,SHADE);
    tube(a+Z*.4,a+Z*(h*.3),.22,HUB,8,.14);
    tube(a+Z*(h*.3),a-X*(h*.082)+Z*h,.12,LINK,7,.055);
    button(a-X*(h*.082)+Z*h,.1,.23,HUB,7);
}
inline void lantern(V a,int col=AMBER){
    button(a,.98,.43,LINK);button(a+Z*.48,.75,.63,col);button(a+Z*.88,.69,.16,STEEL);
}
inline void radiator(V p,double w,double h){
    grate(p,h,w,6,Z*(-1),Y);
    slab(p+X*.31,.23,.4,h-.36,STEEL);
}
inline void pipe(V a,double h){
    tube(a,a+Z*(h-.71),.63,LINK,10);
    tube(a+Z*(h*.23),a+Z*(h*.7),.77,HUB,12);
    for(double t:{.24,.7})button(a+Z*(t*h),.81,.23,STEEL);
    tube(a+Z*(h-.83),a+Z*h-X*.41,.69,SHADE,12);
    button(a+Z*h-X*.42,.46,.16,GRILLE);
}
inline void roll(V a,double w){
    tube(a-Y*(w*.5),a+Y*(w*.5),1.13,TARP,14);
    for(double s:sides)tube(a+Y*(w*s*.32-.22),a+Y*(w*s*.32+.22),1.22,LINK,12);
}
inline void brace(V a,double l,double h,int mat=STEEL){
    line({a,a+Z*h,a+Z*h+X*l,a+X*l},.11,mat);
    bar(a+Z*(h*.55),a+Z*(h*.55)+X*l,.08,mat);
    for(int i=1;i<l/4;i++)bar(a+X*(4*i),a+X*(4*i)+Z*h,.08,mat);
}
// Revolved sections are defined as longitudinal stations (x, half-width,
// midpoint z, half-height, lateral displacement). Supports swept profiles.
struct Station {double x,r,z,h,cy=0;};
// Smooth longitudinal joins as well as the circumference. Shared studio
// shape() only smooths within a station, appropriate for machined rings.
inline void shell(const vector<Ring>& rings,int mat){
    size_t m1=rings.size()-1,n=rings[0].size();
    for(size_t k=1;k+1<n;k++){
        face(rings[0][0],rings[0][k+1],rings[0][k],mat);
        face(rings[m1][0],rings[m1][k],rings[m1][k+1],mat);
    }
    auto emit=[&](size_t j,size_t i){
        V p=rings[j][i],across=rings[j][(i+1)%n]-rings[j][(i+n-1)%n];
        V along{};
        if(j!=m1)along=along+(rings[j+1][i]-p).unit();
        if(j!=0)along=along+(p-rings[j-1][i]).unit();
        put(p,across.cross(along).unit(),mat,0);
    };
    for(size_t j=0;j<m1;j++)for(size_t i=0;i<n;i++){
        size_t k=(i+1)%n;
        emit(j,i);emit(j,k);emit(j+1,k);
        emit(j+1,k);emit(j+1,i);emit(j,i);
    }
    m.finish();
}
inline void lathe(initializer_list<Station> st,int mat,int n=20,bool smooth=true){
    vector<Ring> hull;
    for(auto s:st){
        Ring section;
        for(int j=0;j<n;++j){
            double v=TAU*j/n;
            section.push_back({s.x,s.cy+s.r*cos(v),s.z+s.h*sin(v)});
        }
        hull.push_back(section);
    }
    if(smooth)shell(hull,mat);else shape(hull,mat);
}
inline void bead(V o,V r,int mat,int n=14){
    vector<Ring> rings;
    for(int j=0;j<=10;++j){
        double t=-1.486+2.972*j/10;
        Ring section;
        for(int k=0;k<n;k++)section.push_back(o+V{r.x*cos(TAU*k/n)*cos(t),r.y*sin(TAU*k/n)*cos(t),r.z*sin(t)});
        rings.push_back(section);
    }
    shell(rings,mat);
}
inline void shield(V p,double l,double w,double h,int mat,double corner=1.5,double dx=-.9){
    shape({rect(p-Z*(h*.5),l-1,w-1,corner),rect(p-Z*(h*.24),l,w,corner),
           rect(p+Z*(h*.37)+X*dx,l-2.7,w-1.8,corner),rect(p+Z*(h*.5)+X*dx,l-3.6,w-2.66,corner)},mat,false,.42);
}
inline void wheel(double x,double y,double r,double depth,bool tread=true){
    double s=y>0?1:-1;
    V c={x,y,r+.17},side=Y*s;
    Joint pin(11,{x,c.z,r});
    rod(c-side*(depth*.54),c+side*(depth*.51),r,RUBBER,18,-1,.24);
    V rim=c+side*(depth*.49);
    tube(rim-side*.09,rim+side*.13,r*.67,LINK,18);
    tube(rim+side*.10,rim+side*.22,r*.51,STEEL,16);
    tube(rim+side*.17,rim+side*.31,r*.34,HUB,14);
    tube(rim+side*.29,rim+side*.41,r*.17,EDGE,10);
    for(int i=0;i<6;i++){
        V stud=rim+rise(i*TAU/6)*(r*.408)+side*.225;
        tube(stud,stud+side*.067,.082,GRILLE,6);
    }
    if(tread)for(int j=0;j<18;j++){
        double a=TAU*j/18;
        V n=rise(a),u=rise(a-TAU/4);
        slab(c+n*(r-.015),r*.124,depth*.93,.196,LINK,u);
    }
}
inline void belts(double x0,double length,double y,double w,int num,double r=3.23){
    // The tangent and pitch of every shoe are stored for the travel shader.
    double d=length-2*r,b=d*.5,z=r+.48,perimeter=2*d+TAU*r;
    int n=int(round(perimeter/1.71));
    double pitch=perimeter/n;
    slab({x0,y,z},d+2*r*.77,w*.68,r*1.74,GRILLE);
    for(int j=0;j<n;j++){
        double u=(j+.5)*pitch;V q,t;
        if(u<d){q={u-b,y,z-r};t=X;}
        else if(u<d+TAU*r*.5){double a=(u-d)/r-TAU/4;q=V{b,y,z}+rise(a)*r;t=rise(a+TAU/4);}
        else if(u<2*d+TAU*r*.5){q={b-(u-d-TAU*r*.5),y,z+r};t=X*(-1);}
        else {double a=(u-2*d-TAU*r*.5)/r+TAU/4;q=V{-b,y,z}+rise(a)*r;t=rise(a+TAU/4);}
        q.x+=x0;V out=Y.cross(t);Joint pin(12,{t.x,t.z,pitch});
        slab(q,pitch-.05,w,.56,LINK,t);
        slab(q+out*.32,pitch*.65,w*.73,.145,RUBBER,t);
        double s=y>0?1:-1;
        slab(q+Y*(s*w*.49),pitch*.32,.21,.47,HUB,t);
    }
    double rad=min(r-.54,d*.48/(num-1));
    for(int j=0;j<num;++j){
        double x=x0-b+d*j/(num-1);double s=y>0?1:-1;
        V a={x,y,z-r+rad+.37},side=Y*s;
        Joint pin(11,{a.x,a.z,rad});
        a=a+side*(w*.28);
        tube(a-side*.35,a+side*(w*.19),rad,RUBBER,16);
        a=a+side*(w*.17);
        tube(a,a+side*.18,rad*.82,HUB,14);
        tube(a+side*.15,a+side*.28,rad*.42,STEEL,12);
        tube(a+side*.25,a+side*.33,rad*.21,LINK,9);
        for(int i=0;i<5;++i)slab(a+rise(i*TAU/5)*(rad*.64)+side*.18,.28,.14,.34,EDGE,rise(i*TAU/5));
    }
}
inline void boxSide(V o,double length,double width,double height,int mat,int n=3) {
    p(o,length,width,height,mat,.45,.17);
    for(int i=0;i<n;i++){
        V a=o+X*((i+.5-n*.5)*(length/n));
        slab(a+Z*(height*.5+.05),length/n-.23,width-.19,.24,PANEL);
        slab(a+Z*(height*.5+.215),.61,width-.47,.16,HUB);
    }
}
