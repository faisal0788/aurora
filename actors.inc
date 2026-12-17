Actor live[DRAW_LIST];
int live_count;
// When the camera moves the game can publish the next draw while the
// previous picture is still on screen. Match both camera positions, and the
// two latest construction stages, using samples from the displayed surface.
static int evidence(const uint8_t *pixels,int stride,int w,int h,Change *p,int n,int ax,int ay){
    int matches=0,considered=0;
    int step=n>192?n/192:1;
    for(int j=0;j<n;j+=step){
        int x=p[j].x+ax,y=p[j].y+ay;
        if(x<0||x>=w-168||y<0||y>=h-32)continue;
        if(((p[j].before>>1)&0x7bef)==p[j].after)continue;
        matches+=((const uint16_t*)(pixels+y*stride))[x]==p[j].after;
        considered++;
    }
    return considered>8?1000*matches/considered:0;
}
static void gather(const uint8_t *pixels,int stride,int w,int h,uint32_t *out,int k){
    live_count=0;
    if(!mesh_ready)return;
    viewWidth=w-168;viewHeight=h-32;
    SceneIds shown={0};
    ViewExtent extent=cameraExtent();
    int mx=battlefieldX,my=battlefieldY;
    Drawing *old=&batches[batch^1];
    if((old->mapX!=mx || old->mapY!=my) && batches[batch].tick-old->tick<=1){
        int here=0,there=0;
        for(int i=0;i<old->list.n && i<20;i++){
            Actor *a=&old->list.actor[i];
            Change *p=old->list.data+a->first;
            here+=evidence(pixels,stride,w,h,p,a->amount,old->mapX-mx,old->mapY-my);
            there+=evidence(pixels,stride,w,h,p,a->amount,0,0);
        }
        if(there>here+600){mx=old->mapX;my=old->mapY;}
    }
    sceneX=mx;sceneY=my;
    // Current and previous tick, then fixed sites. Each candidate must still
    // match this exact displayed image. Never display a mesh on a timer alone.
    int best[SITE_LIMIT]={0};
    for(int pass=0;pass<3;pass++){
      Drawing *b=&batches[batch^(pass==1)];
      if(pass==1 && (unsigned)(batches[batch].tick-b->tick)>1)continue;
      Frame *f=&b->list;
      int n=pass==2?2*SITE_LIMIT:f->n;
      for(int i=0;i<n && live_count<DRAW_LIST;i++){
        StaticDraw *site=NULL;
        if(pass==2){
            StaticDraw *pair=fixed[i/2];
            if(!pair[0].item.amount)continue;
            // Revalidate even inside the native window. A destroyed site
            // can otherwise return when another object reuses its address.
            if(pair[0].item.role==2&&!knownSite[i/2])continue;
            if(!(i%2) && pair[1].item.amount){
                int quality[2];
                for(int s=0;s<2;s++)quality[s]=evidence(pixels,stride,w,h,pair[s].changes,pair[s].item.amount,pair[s].x-mx,pair[s].y-my);
                best[i/2]=quality[1]>quality[0]+12;
            }
            site=pair+(best[i/2]^(i%2));
        }
        Actor a=site?site->item:f->actor[n-1-i];
        if(pass==1&&a.synthetic)continue;
        int ownUnit=pass==0&&a.localSelection&&(a.role==1||(a.role==0&&a.model<8));
        if(!a.amount&&!ownUnit&&!a.synthetic)continue;
        int ax=(site?site->x:b->mapX)-mx,ay=(site?site->y:b->mapY)-my;
        unsigned *entry=sceneEntry(&shown,(unsigned)a.id);
        if(*entry)continue;
        a.x+=ax;a.x0+=ax;a.x1+=ax;a.y+=ay;a.y0+=ay;a.y1+=ay;
        int structure=a.role==2;
        int anchored=structure&&fitBuilding(&a,w,h,mx,my);
        int ownBase=anchored&&(site?ownSite[i/2]:a.ownStructure);
        a.ownStructure=ownBase;
        int outside=a.x1<0||a.y1<0||a.x0>=w-168||a.y0>=h-32;
        if(outside&&!a.synthetic){
            // Sites have fixed map anchors. A pan should not discard a
            // living base or a previously surveyed tree still in the 3D view.
            if(!ownBase&&!(site&&structure)&&
               !(site&&a.role==4&&treeAlive((unsigned)a.id)))continue;
            if(outsideExtent(extent,a.x,a.y,w-168,h-32))continue;
        }
        int same=0,solid=0,bodyPixels=0;
        // Only pixels of this actor that survived all later native draws
        // are safe click anchors. In particular skip the native shadow.
        int aimX=(a.x0+a.x1)/2,aimY=(a.y0+a.y1)/2;
        // A rifle, shadow or raised arm can shift the sprite bounds between
        // poses. Aim for the torso above the soldier's fixed foot point.
        // The search below still requires a surviving pixel of this soldier.
        if(a.role==1&&!a.air&&a.x>=a.x0&&a.x<=a.x1&&a.y-8>=a.y0&&a.y-8<=a.y1){
            aimX=a.x;aimY=a.y-8;
        }
        int closest=0x7fffffff;
        a.hasPick=0;
        Change *p=site?site->changes:f->data+a.first;
        for(int j=0;!outside&&j<a.amount;j++){
            int x=p[j].x+ax,y=p[j].y+ay;
            if(x>=w-168 || y>=h-32 || x<0 ||y<0)continue;
            if(((p[j].before>>1)&0x7bef)==p[j].after)continue;
            solid++;
            if(((const uint16_t*)(pixels+y*stride))[x]!=p[j].after)continue;
            same++;
            int ox=x-aimX,oy=y-aimY;
            // Prefer a supported interior sample over a fringe or a
            // surviving highlight along an overlapping hull. Only compare
            // neighbours that this same actor drew on the same row.
            int cost=ox*ox+oy*oy;
            if(a.role<=1&&cost<closest){
                if(a.role==0&&!pass&&(out[(y*k*w+x)*k]>>24)!=255)cost+=64;
                const uint16_t *row=(const uint16_t*)(pixels+y*stride);
                for(int side=-1;side<=1;side+=2){
                    int m=j+side;
                    if((unsigned)m>=(unsigned)a.amount||p[m].y!=p[j].y||p[m].x!=p[j].x+side||
                       (unsigned)(x+side)>=(unsigned)(w-168)||row[x+side]!=p[m].after)cost+=12;
                }
            }
            if(cost<closest){
                closest=cost;a.pickX=x;a.pickY=y;a.hasPick=1;
            }
            // resolve.inc marks matching, non-shadow voxel samples with
            // alpha 255. Count only the ones THIS draw also wrote.
            if(a.role==0 && !pass && (out[(y*k*w+x)*k]>>24)==255)bodyPixels++;
        }
        // Matching pixels in the newest batch can be sparse where two
        // moving subjects overlap. Require stronger evidence for stale draws.
        int mobile=pass==0&&(a.role==0||a.role==1);
        int minHits=structure?(anchored?(a.mesh>=400?20:60):360):a.role==1?(mobile?14:22):65;
        int coverage=structure?16:mobile?23:58;
        // As a vehicle crosses a screen edge, the last patch can be
        // smaller than a full-size body. Still require matching ink now.
        if(mobile&&a.role==0&&(a.x0<2||a.y0<2||a.x1>=w-170||a.y1>=h-34)){
            minHits=7;coverage=50;
        }
        // Solid pixels can fall below the area threshold while crossing
        // another unit. Accept a current draw corroborated by the host's
        // voxel mask. Do not apply this exception to older batches.
        int visibleBody=bodyPixels>=24 && same>=32;
        // Near the edge of a crowd, another live actor can overwrite
        // most of a small silhouette. Require both actual visible pixels
        // and a second draw covering the same rectangle in this tick.
        if(mobile && !visibleBody && same>=(a.role==1?7:18) && same*100>=solid*6 &&
           (same<minHits||same*100<solid*coverage)){
            for(int j=0;j<f->n;j++){
                const Actor *neighbor=&f->actor[j];
                if(neighbor->id==a.id || neighbor->amount<8)continue;
                if(neighbor->x1+ax>=a.x0 && neighbor->x0+ax<=a.x1 &&
                   neighbor->y1+ay>=a.y0 && neighbor->y0+ay<=a.y1){visibleBody=1;break;}
            }
        }
        int trusted=site&&structure?knownSite[i/2]:objectAlive(&a);
        // A building is selected through its foundation: the tall part of a
        // model can lie outside what the game treats as clickable.
        if(trusted&&structure&&a.x>=4&&a.y>=4&&a.x<w-172&&a.y<h-36){
            a.pickX=a.x;a.pickY=a.y+(anchored?2:0);a.hasPick=1;
        }
        int tree=a.role==4&&site&&trusted;
        if(trusted&&!a.hasPick&&a.x>=0&&a.y>=8&&a.x<w-168&&a.y<h-32){
            // Orders aimed at the model go to the object's own screen point.
            a.pickX=a.x;a.pickY=a.y-6;a.hasPick=1;
        }
        if(!trusted && !visibleBody && (same<minHits||same*100<solid*coverage)){
            // A current, owned building can be repainted in disjoint
            // strips. Require a lit host surface, not a hold timer. A
            // sparse frame cannot create a pick anchor by itself.
            if((!ownUnit&&!ownBase)||a.x<5||a.y<13||a.x>=w-173||a.y>=h-36)continue;
            int field=0;
            for(int v=-12;v<=0;v+=4)for(int u=-4;u<=4;u+=4)
                field+=((const uint16_t*)(pixels+(a.y+v)*stride))[a.x+u]!=0;
            if(field<4)continue;
        }
        int dx=a.x1-a.x0+1,dy=a.y1-a.y0+1;
        if(!anchored)a.scale=a.vertical=1;
        if(structure){
            // Unknown mod types still have a fixed draw anchor. Never
            // resize them to a dirty rectangle or animated roof.
            if(!anchored){
                a.y+=15;
                a.scale=a.vertical=1.2f;
            }
        }else if(a.role==4){
            a.x=(a.x0+a.x1)/2;a.y=a.y1;
            if(tree){
                // Each tree type's full size and its offset from the map
                // position are learned from the largest body seen so far.
                static struct { char name[24]; int dx,dy,ox,oy; } kinds[96];
                static int kindCount;
                unsigned o=(unsigned)a.id;
                int X=MEM32(o+OBJ_LOCATION),Y=MEM32(o+OBJ_LOCATION+4),Z=MEM32(o+OBJ_LOCATION+8);
                int px=(X-Y)*30/256+(w-168)/2-mx,py=(X+Y)*15/256-Z*15/104+(h-32)/2-my;
                int q=0;
                for(;q<kindCount;q++)if(!strncmp(kinds[q].name,a.name,23))break;
                if(q==kindCount&&kindCount<96){memset(&kinds[q],0,sizeof kinds[q]);memcpy(kinds[q].name,a.name,23);kindCount++;}
                if(q<kindCount){
                    if(dx*dy>kinds[q].dx*kinds[q].dy&&dx<140&&dy<160){
                        kinds[q].dx=dx;kinds[q].dy=dy;kinds[q].ox=a.x-px;kinds[q].oy=a.y-py;
#ifdef AU_TEST
                        fprintf(stderr,"[tree] %s size %d %d offset %d %d\n",a.name,dx,dy,kinds[q].ox,kinds[q].oy);
#endif
                    }
                    if(kinds[q].dx>=17&&kinds[q].dy>=24){
                        dx=kinds[q].dx;dy=kinds[q].dy;a.x=px+kinds[q].ox;a.y=py+kinds[q].oy;
                    }
                }
            }
            a.scale=dx/33.f;a.vertical=dy/49.f;
            // Survey an annulus, away from the trunk. Classify once per
            // stationary tree, so changing light or units cannot swap it.
            if(!a.anim && site && a.x>45 && a.x<w-213 && a.y>24 && a.y<h-56){
                int sand=0,sea=0,land=0;
                for(int i=0;i<48;i++){
                    float angle=i*.3926991f, r=25+9*(i/16);
                    int sx=a.x+(int)(r*cosf(angle)),sy=a.y+(int)(r*.5*sinf(angle));
                    unsigned c=((const uint16_t*)(pixels+sy*stride))[sx];
                    int red=(c>>11),green=(c>>6)&31,blue=c&31;
                    sea+=blue>red+3&&blue>green+1&&green>4;
                    sand+=red>green+1&&green>blue+1&&red>=16;
                    land+=green>blue+2&&green>red&&red>=6;
                }
                a.anim=(sea>4&&sand>1)||(sand>10&&land<20)?2:1;
                fixed[i/2][0].item.anim=fixed[i/2][1].item.anim=a.anim;
            }
            if(a.anim==2){
                a.model=82+(a.id>>4&1);
                a.scale=fminf(1.52f,fmaxf(.78f,dx/29.f));
                a.vertical=fminf(1.89f,fmaxf(.89f,dy/35.f));
            }
        }else if(a.role==1){
            a.ground=a.anim==6||a.anim==7||a.anim==8;
            fitPerson(&a);
        }else fitVehicle(&a);
#ifdef AU_TEST
        if(a.role==3&&getenv("AURORA_AIR_TRACE"))
            fprintf(stderr,"[dock] %u %x %s %d %d %d %d %d %.2f %.3f %.3f %d\n",
                batches[batch].tick,a.id,a.name,a.anchorU,a.anchorV,a.anchorZ,a.x+mx,a.y+my,
                a.air,a.scale,a.a,a.mission);
        if(getenv("AURORA_SIZE_TRACE")&&(structure||a.model==8||a.model==9))
            fprintf(stderr,"[fit] %u %x %s %d %d %d %d %.6f %.6f %d %d %d %d %d %d\n",
              batches[batch].tick,a.id,a.name,a.anchorU,a.anchorV,a.x+mx,a.y+my,a.scale,a.vertical,
              dx,dy,a.mission,ownBase,same,solid);
#endif
        if(a.mesh<84)a.mesh=a.model;
        a.sample=batches[batch].tick;
        *entry=(unsigned)a.id;
        live[live_count++]=a;
        if(outside)continue;
        // Only remove the host image where its last write still survives.
        if(ownBase&&same<minHits)continue;
        for(int j=0;j<a.amount;j++){
            int x=p[j].x+ax,y=p[j].y+ay;
            if(x<0||y<0||x>=w-168 || y>=h-32)continue;
            uint16_t final=((const uint16_t*)(pixels+y*stride))[x];
            if(final!=p[j].after && (!structure || !final || final==0x7e0 || final==0xffff))continue;
            uint32_t c=bgrx(p[j].before)|0x18000000u;
            uint32_t *d=out+(y*w*k+x)*k;
            *d=c;
            if(k==2)d[1]=d[2*w]=d[2*w+1]=c;
        }
    }
  }
#ifdef AU_TEST
    if(getenv("AURORA_CHECK")){
        int count[5]={0},yard=0;
        for(int j=0;j<live_count;j++){
            count[live[j].role]++;
            yard+=live[j].model>=50&&live[j].model<=52;
        }
        fprintf(stderr,"[draws] %u %u %d %d %d %d %d %d %d %d\n",SDL_GetTicks(),batches[batch].tick,
          batches[batch].list.n, count[0],count[1],count[2],yard,vehicle_count,battlefieldX,battlefieldY);
    }
#endif
}
