// Standalone regression for foundation registration on partial frames.
#include <assert.h>
#include <stdio.h>
#include "../world.h"
#include "../model-fit.h"
int main(void){
    Actor a={.role=2,.anchorU=16512,.anchorV=4992,.anchorZ=208};
    int buildings=0;
    for(int slot=300;slot<AU_SLOT_COUNT;slot++){
        a.mesh=slot;
        if(!fitBuilding(&a,1280,720,1124,1289))continue;
        buildings++;
        int x=a.x,y=a.y;
        float xy=a.scale,z=a.vertical;
        assert(xy>0&&z>0);
        if(slot==300)assert(x==782&&y==329);
        if(slot==304)assert(x==782&&y==299);
        for(int j=0;j<127;j++){
            a.x0=15+j;a.x1=18+3*j;a.y0=20;a.y1=31+j;
            a.amount=21*j;
            assert(fitBuilding(&a,1280,720,1124-j,1289+2*j));
            assert(a.x==x+j&&a.y==y-2*j&&a.scale==xy&&a.vertical==z);
        }
    }
    assert(buildings==378);
    for(int k=0;k<=45;k++){
        a=(Actor){.role=0,.model=k};
        fitVehicle(&a);
        float xy=a.scale,z=a.vertical;
        for(int step=0;step<128;step++){
            a.x1=step;a.y1=128-step;a.a=step*.049087385f;
            a.health=step/128.f;
            fitVehicle(&a);
            assert(a.scale==xy&&a.vertical==z);
        }
    }
    puts("378 building footprints and 46 vehicle categories retain their transforms.");
}
