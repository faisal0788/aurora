#include "fleet.hpp"
#include <array>
// Sample each convex solid separately. First sample the surface and accumulate
// entry and exit Z by column. Later solids only replace the cells they occupy.
int main(int argc,char**argv){
    if(argc!=4)return 1;
    int id=atoi(argv[1]),part=atoi(argv[2]),S=atoi(argv[3]);
    if(id<0||id>7||S<1||S>2)return 1;
    build(id);
    int nx=96*S,ny=48*S,nz=48*S;
    vector<unsigned char> color(nx*ny*nz);
    vector<int> hits;
    vector<float> lo(nx*ny,1000),hi(nx*ny,-1000);
    int first=0;
    for(int last:m.solids){
        int mat=m.v[first].material;
        if(m.v[first].part!=part){first=last;continue;}
        for(;first<last;first+=3){
            auto convert=[&](int i){auto v=m.v[first+i];return (V{v.x,v.y,v.z}+V{48,24,2})*S;};
            V a=convert(0),b=convert(1),c=convert(2);
            double det=(b-a).cross(c-a).z;
            if(abs(det)<1e-9)continue;
            for(int x=max(0,(int)min({a.x,b.x,c.x}));x<=min(nx-1,(int)max({a.x,b.x,c.x}));x++)
            for(int y=max(0,(int)min({a.y,b.y,c.y}));y<=min(ny-1,(int)max({a.y,b.y,c.y}));y++){
                V q={x+.5-a.x,y+.5-a.y,0};
                double u=q.cross(c-a).z/det,v=(b-a).cross(q).z/det;
                if(u<-.00001||v<-.00001||u+v>1.00001)continue;
                float z=a.z+(b.z-a.z)*u+(c.z-a.z)*v;
                int k=x*ny+y;
                if(lo[k]>900)hits.push_back(k);
                lo[k]=min(lo[k],z);hi[k]=max(hi[k],z);
            }
        }
        for(int k:hits){
            int bot=max(0,(int)floor(lo[k]+.38)),top=min(nz-1,(int)floor(hi[k]-.38));
            if(bot>top && (hi[k]-lo[k]>.26 || mat==IVORY || mat==TEAM))bot=top=int((lo[k]+hi[k])*.5);
            if(bot>=0 && top<nz)for(int z=bot;z<=top;z++)color[k*nz+z]=mat;
            lo[k]=1000;hi[k]=-1000;
        }
        hits.clear();
    }
    fwrite(color.data(),1,color.size(),stdout);
}
