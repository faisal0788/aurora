// Standalone regression for foundation registration on partial frames.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../world.h"
#include "../model-fit.h"
// Compare the stored 32-bit fields. On i386 the optimizer can otherwise
// compare a register with excess precision to its rounded copy in memory.
static int sameSize(const Actor *a,const Actor *baseline){
    return !memcmp(&a->scale,&baseline->scale,sizeof a->scale) &&
           !memcmp(&a->vertical,&baseline->vertical,sizeof a->vertical);
}
int main(void){
    Actor a={.role=2,.anchorU=16512,.anchorV=4992,.anchorZ=208};
    int buildings=0;
    for(int slot=300;slot<AU_SLOT_COUNT;slot++){
        a.mesh=slot;
        if(!fitBuilding(&a,1280,720,1124,1289))continue;
        buildings++;
        int x=a.x,y=a.y;
        const Actor baseline=a;
        assert(baseline.scale>0&&baseline.vertical>0);
        if(slot==300)assert(x==782&&y==329);
        if(slot==304)assert(x==782&&y==299);
        for(int j=0;j<127;j++){
            a.x0=15+j;a.x1=18+3*j;a.y0=20;a.y1=31+j;
            a.amount=21*j;
            assert(fitBuilding(&a,1280,720,1124-j,1289+2*j));
            assert(a.x==x+j&&a.y==y-2*j&&sameSize(&a,&baseline));
        }
    }
    assert(buildings==378);
    for(int k=0;k<=45;k++){
        a=(Actor){.role=0,.model=k};
        fitVehicle(&a);
        const Actor baseline=a;
        for(int step=0;step<128;step++){
            a.x1=step;a.y1=128-step;a.a=step*.049087385f;
            a.health=step/128.f;
            fitVehicle(&a);
            assert(sameSize(&a,&baseline));
        }
    }
    // Both jet types must stay inside one Air Command pad as the heading
    // changes. These are the maximum XY radii of the two shipped meshes.
    for(int field=318;field<=319;field++){
        Actor site={.mesh=field,.anchorU=11904,.anchorV=24192,.anchorZ=208};
        assert(fitBuilding(&site,1280,720,-1124,2220));
        assert(site.x==255&&site.y==231);
        float pitch=30.f*sqrtf(2.f);
        assert(fabsf(31.355f*site.scale-pitch)<.01f);
        for(int slot=170;slot<=173;slot+=3){
            Actor plane={.role=3,.model=20,.mesh=slot};
            fitVehicle(&plane);
            Actor initial=plane;
            assert(plane.scale>0 && plane.scale==plane.vertical);
            assert(2.f*plane.scale*(slot==170?32.01f:28.01f)<pitch);
            for(int step=0;step<=120;step++){
                plane.air=step<60?step:120-step;
                plane.elevation=plane.air+site.anchorZ*(17.32051f/104.f);
                plane.a=step*0.05236f;
                fitVehicle(&plane);
                assert(sameSize(&plane,&initial));
            }
        }
    }
    puts("Both airfields clear both fixed-size jets at all headings.");
    puts("378 building footprints and 46 vehicle categories retain their transforms.");
}
