// The resolver removes foreground sprites before sampling the visible soil.
// Store color in map coordinates so the same ground follows camera changes.
enum { TAPS=4, GROUND_SIDE=512*TAPS, WINDOW_TAPS=SIDE*TAPS };
static uint32_t groundColor[GROUND_SIDE*GROUND_SIDE];
static uint8_t learned[512*512];
static GLuint groundTex,groundPlan;
static int groundDirty;
// Mean colour of every tile type seen so far. A cell not yet read takes the
// colour of its tile type, so roads, paving and sand look right on reveal.
static float tileTint[65536][3];
static unsigned tileSeen[65536];
// The installed game's own tile pictures, sampled per cell by
// work/lift/tiles.py. With them a cell's surface is known from the map data
// alone, before the original game has ever drawn it.
static struct { char (*name)[16]; unsigned *count; const unsigned char **taps; int n; unsigned char *blob; } tileBook;
static int tileEntry[65536];
static double tileGain[2][3];static int tileGainSamples;
static void loadTileBook(void){
    static int tried;if(tried++)return;
    extern const char *auTilesPath;
    FILE *f=fopen(auTilesPath,"rb");if(!f)return;
    fseek(f,0,SEEK_END);long size=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *d=malloc(size);
    if(!d||fread(d,1,size,f)!=(size_t)size||size<4){fclose(f);free(d);return;}
    fclose(f);
    unsigned n;memcpy(&n,d,4);
    if(n>100000){free(d);return;}
    tileBook.name=malloc(n*16);tileBook.count=malloc(n*4);tileBook.taps=malloc(n*sizeof *tileBook.taps);
    long at=4;unsigned i=0;
    for(;i<n&&at+20<=size;i++){
        memcpy(tileBook.name[i],d+at,16);tileBook.name[i][15]=0;
        memcpy(tileBook.count+i,d+at+16,4);at+=20;
        if(tileBook.count[i]>400||at+(long)tileBook.count[i]*3*TAPS*TAPS>size)break;
        tileBook.taps[i]=d+at;at+=(long)tileBook.count[i]*3*TAPS*TAPS;
    }
    tileBook.n=i;tileBook.blob=d;
#ifdef AU_TEST
    fprintf(stderr,"[tiles] book %d of %u\n",tileBook.n,n);
#endif
}
static const unsigned char *tileTaps(unsigned tile,unsigned sub){
    if(!tileBook.n)return NULL;
    // The map stores plain clear ground as tile -1, which is tile 0.
    if(tile==0xffff)tile=0;
    int e=tileEntry[tile];
    if(!e){
        e=-1;
        unsigned n=MEM32(0xA8ED28+DVC_COUNT),items=MEM32(0xA8ED28+DVC_ITEMS);
        unsigned o=items&&tile<n?MEM32(items+4*tile):0;
        if(o){
            char key[16]={0};
            for(int k=0;k<15;k++){
                unsigned char ch=MEM8(o+0x2f5+k);
                if(ch<=32||ch>126)break;
                key[k]=ch>='A'&&ch<='Z'?ch+32:ch;
            }
            int lo=0,hi=tileBook.n-1;
            while(lo<=hi){
                int mid=(lo+hi)/2,c=strcmp(key,tileBook.name[mid]);
                if(!c){e=mid+1;break;}
                if(c<0)hi=mid-1;else lo=mid+1;
            }
#ifdef AU_TEST
            if(getenv("AURORA_TILE_TRACE"))fprintf(stderr,"[tilename] %u '%s' %d\n",tile,key,e);
#endif
        }
        tileEntry[tile]=e;
    }
    if(e<0||sub>=tileBook.count[e-1])return NULL;
    const unsigned char *t=tileBook.taps[e-1]+sub*3*TAPS*TAPS;
    return t[0]|t[1]|t[2]?t:NULL;
}
static void resetGroundColors(void){
    memset(groundColor,0,sizeof groundColor);
    memset(learned,0,sizeof learned);
    memset(tileTint,0,sizeof tileTint);memset(tileSeen,0,sizeof tileSeen);
    memset(tileEntry,0,sizeof tileEntry);memset(tileGain,0,sizeof tileGain);tileGainSamples=0;loadTileBook();
    groundDirty=1;
}
void sampleGroundColors(const uint32_t *out,int k,int w,int h){
    if(!flight||!visibleLand.ready||!k)return;
    for(int v=0;v<SIDE;v++)for(int u=0;u<SIDE;u++){
        int x=visibleLand.x+u,y=visibleLand.y+v;
        if((unsigned)x>=512||(unsigned)y>=512||learned[x+512*y]==2)continue;
        LandCell d=visibleLand.data[v*SIDE+u];
        if(d.visibility!=255||d.ore||d.span||d.material==2)continue;
        // The native shroud fades over the cells next to its edge. Learn a
        // cell only once every neighbour within two cells is fully open.
        int clear=u>=2&&v>=2&&u<SIDE-2&&v<SIDE-2;
        for(int j=-2;clear&&j<=2;j++)for(int i=-2;i<=2;i++)
            if(visibleLand.data[(v+j)*SIDE+u+i].visibility!=255){clear=0;break;}
        // Roads and sand are read at once, so they look right the moment
        // they open, and read again once clear of the shroud's shading.
        if(!clear&&(learned[x+512*y]||(d.material!=1&&d.material!=6)))continue;
        int cx=(x-y)*30+(w-168)/2-sceneX;
        int cy=(x+y+1-d.level)*15+(h-32)/2-sceneY;
        if(cx<30||cy<15||cx>=w-198||cy>=h-47)continue;
        int total=0,rs=0,gs=0,bs=0;
        unsigned swatches[TAPS*TAPS]={0};
        for(int row=0;row<TAPS;row++)for(int col=0;col<TAPS;col++){
            int sx=cx+lroundf(30.f*(col-row)/TAPS);
            int sy=cy+lroundf(15.f*(col+row+1-TAPS)/TAPS);
            int n=0,r=0,g=0,b=0;
            for(int j=-2;j<=2;j++){
                const uint32_t *src=out+(sy+j)*w*k*k+sx*k;
                int edge=5-abs(j)*2;
                for(int i=-edge;i<=edge;i+=2){
                    uint32_t c=src[i*k];
                    if((c>>24)!=0&&(c>>24)!=24)continue;
                    int red=(c>>16)&255,green=(c>>8)&255,blue=c&255;
                    if(red+green+blue<40||blue>green+25||green>red+51||red>green+126||
                       (red>245&&green>238&&blue>234)||(red>248&&blue<32))continue;
                    n++;r+=red;g+=green;b+=blue;
                }
            }
            if(n<8)continue;
            rs+=r;gs+=g;bs+=b;total+=n;
            swatches[row*TAPS+col]=(r/n)|((g/n)<<8)|((b/n)<<16)|0xff000000u;
        }
        if(total<162)continue;
        unsigned average=rs/total|((gs/total)<<8)|((bs/total)<<16)|0xff000000u;
        for(int j=0;j<TAPS;j++)for(int i=0;i<TAPS;i++){
            unsigned s=swatches[j*TAPS+i];
            groundColor[(y*TAPS+j)*GROUND_SIDE+x*TAPS+i]=s?s:average;
        }
        // Match the table's brightness to this map's lighting once.
        const unsigned char *book=clear&&tileGainSamples<400?tileTaps(d.tile,d.sub):NULL;
        if(book){
            double sum[3]={0};
            for(int i=0;i<TAPS*TAPS;i++)for(int ch=0;ch<3;ch++)sum[ch]+=book[i*3+ch];
            tileGain[0][0]+=rs/(double)total;tileGain[0][1]+=gs/(double)total;tileGain[0][2]+=bs/(double)total;
            for(int ch=0;ch<3;ch++)tileGain[1][ch]+=sum[ch]/(TAPS*TAPS);
            tileGainSamples++;
        }
        if(clear&&d.tile!=0xffff){
            tileTint[d.tile][0]+=rs/(float)total;tileTint[d.tile][1]+=gs/(float)total;
            tileTint[d.tile][2]+=bs/(float)total;tileSeen[d.tile]++;
        }
        learned[x+512*y]=clear?2:1;
        // With the tile table most cells never change after a reading.
        if(!tileBook.n||!tileTaps(d.tile,d.sub)||(book&&(tileGainSamples==12||tileGainSamples%100==0)))groundDirty=1;
    }
}
// Keep cell labels separate from the filtered surface tint. A paint stripe
// has a precise position inside its tile even on a map with soft lighting.
// Matched by tile family, never by a particular map's numeric tileset IDs.
// groundPlan.r is also read by streetPaint in land.frag. 1-2 avenues,
// 3-4 car parks, 5-6 paving, 7-8 narrow streets, 9-17 intersections,
// 18-19 unlabelled two-cell roads. The green channel selects a subtile.
static unsigned char roadLayout(const char *name,unsigned count){
    if(count==3){
        if(!strncmp(name,"proad01.",8))return 1;
        if(!strncmp(name,"proad02.",8))return 2;
    }
    if(count==9){
        if(!strncmp(name,"proad03.",8))return 11;
        if(!strncmp(name,"proad06.",8))return 12;
        if(!strncmp(name,"proad07.",8))return 13;
        if(!strncmp(name,"proad08.",8))return 14;
        if(!strncmp(name,"proad09.",8))return 15;
    }
    const char *ext=strrchr(name,'.');
    if(!ext||(strcmp(ext,".urb")&&strcmp(ext,".ubn")))return 0;
    if(count==16&&!strncmp(name,"proad17.",8))return 9;
    if(count==20&&!strncmp(name,"proad18.",8))return 10;
    if(count==16&&!strncmp(name,"proad20.",8))return 16;
    if(count==20&&!strncmp(name,"proad21.",8))return 17;
    if(count==28){
        if(!strncmp(name,"rough03.",8))return 3;
        if(!strncmp(name,"rough06.",8))return 4;
    }
    if(!strncmp(name,"sandy01.",8)||!strncmp(name,"clear01.",8))return 5;
    if(!strncmp(name,"pvclr01.",8))return 6;
    if(count>=2&&!strncmp(name,"droads",6)){
        if(!strncmp(name+6,"21.",3)||!strncmp(name+6,"22.",3)||
           !strncmp(name+6,"23.",3)||!strncmp(name+6,"24.",3))return 7;
        if(!strncmp(name+6,"54.",3)||!strncmp(name+6,"55.",3)||
           !strncmp(name+6,"56.",3)||!strncmp(name+6,"57.",3))return 8;
    }
    return 0;
}
static void bindGroundColors(void){
    static unsigned char plan[SIDE*SIDE][2];
    glActiveTexture(GL_TEXTURE6);
    if(!groundPlan){
        glGenTextures(1,&groundPlan);glBindTexture(GL_TEXTURE_2D,groundPlan);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,SIDE,SIDE,0,GL_RG,GL_UNSIGNED_BYTE,NULL);
        groundDirty=1;
    }else glBindTexture(GL_TEXTURE_2D,groundPlan);
    static uint32_t patch[WINDOW_TAPS*WINDOW_TAPS];
    static int lastX,lastY;
    glActiveTexture(GL_TEXTURE5);
    if(!groundTex){
        glGenTextures(1,&groundTex);glBindTexture(GL_TEXTURE_2D,groundTex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        groundDirty=1;
    }else glBindTexture(GL_TEXTURE_2D,groundTex);
    if(groundDirty||lastX!=visibleLand.x||lastY!=visibleLand.y){
        lastX=visibleLand.x;lastY=visibleLand.y;
        int x0=lastX*TAPS,y0=lastY*TAPS;
        int left=x0<0?-x0:0,right=x0+WINDOW_TAPS>GROUND_SIDE?GROUND_SIDE-x0:WINDOW_TAPS;
        memset(patch,0,sizeof patch);
        memset(plan,0,sizeof plan);
        for(int i=0;i<WINDOW_TAPS;i++)if((unsigned)(y0+i)<GROUND_SIDE&&right>left)
            memcpy(patch+i*WINDOW_TAPS+left,groundColor+(y0+i)*GROUND_SIDE+(x0+left),4*(right-left));
        // Every cell whose tile picture is known takes it, revealed or not.
        float gain[3]={1,1,1};
        if(tileGainSamples>=12)for(int ch=0;ch<3;ch++)
            gain[ch]=limit(tileGain[0][ch]/fmax(1.,tileGain[1][ch]),.55f,1.7f);
        for(int c=0;c<SIDE*SIDE;c++){
            LandCell d=visibleLand.data[c];
            if(!d.exists||d.material==2)continue;
            const unsigned char *book=tileTaps(d.tile,d.sub);
            if(!book){
                // Without a tile atlas, only infer a centreline on two-cell
                // straight runs. Leave ambiguous crossings unmarked.
                if(!tileBook.n&&d.material==1&&c>=SIDE&&c<SIDE*(SIDE-1)&&c%SIDE&&c%SIDE<SIDE-1){
                    const LandCell *q=visibleLand.data+c;
                    int a=q[-1].material==1,b=q[1].material==1;
                    int l=q[-SIDE].material==1,r=q[SIDE].material==1;
                    if(a&&b&&l!=r){plan[c][0]=18;plan[c][1]=l;}
                    if(l&&r&&a!=b){plan[c][0]=19;plan[c][1]=a;}
                }
                continue;
            }
            if(d.tile!=0xffff){
                int id=tileEntry[d.tile]-1;
                plan[c][0]=roadLayout(tileBook.name[id],tileBook.count[id]);
                plan[c][1]=plan[c][0]==7?d.sub/(tileBook.count[id]/2):d.sub;
            }
            uint32_t *t=patch+(c/SIDE)*TAPS*WINDOW_TAPS+(c%SIDE)*TAPS;
            for(int j=0;j<TAPS;j++)for(int i=0;i<TAPS;i++){
                const unsigned char *q=book+(j*TAPS+i)*3;
                unsigned r=fminf(255,q[0]*gain[0]),gr=fminf(255,q[1]*gain[1]),bl=fminf(255,q[2]*gain[2]);
                t[j*WINDOW_TAPS+i]=r|(gr<<8)|(bl<<16)|0xff000000u;
            }
        }
        // Cells not yet learned take the colour of the nearest learned
        // ground, so the tint never changes along cell outlines.
        static float tint[SIDE*SIDE][4],grown[SIDE*SIDE][4];
        float mean[3]={0};int known=0;
        for(int c=0;c<SIDE*SIDE;c++){
            const uint32_t *t=patch+(c/SIDE)*TAPS*WINDOW_TAPS+(c%SIDE)*TAPS;
            float r=0,g=0,bl=0;int n=0;
            for(int j=0;j<TAPS;j++)for(int i=0;i<TAPS;i++){
                uint32_t p=t[j*WINDOW_TAPS+i];
                if(p>>24){r+=p&255;g+=(p>>8)&255;bl+=(p>>16)&255;n++;}
            }
            if(!n){
                unsigned t=visibleLand.data[c].tile;
                if(visibleLand.data[c].exists&&t!=0xffff&&tileSeen[t]&&visibleLand.data[c].material!=2){
                    float k=1.f/tileSeen[t];
                    r=tileTint[t][0]*k;g=tileTint[t][1]*k;bl=tileTint[t][2]*k;n=1;
                    uint32_t p=(uint32_t)r|((uint32_t)g<<8)|((uint32_t)bl<<16)|0xff000000u;
                    uint32_t *w=patch+(c/SIDE)*TAPS*WINDOW_TAPS+(c%SIDE)*TAPS;
                    for(int j=0;j<TAPS;j++)for(int i=0;i<TAPS;i++)w[j*WINDOW_TAPS+i]=p;
                }
            }
            // Only open grass spreads. Roads and paving keep their own cells.
            int grass=n&&g-bl>26*n&&r-g<10*n;
            tint[c][3]=grass?1:n?3:0;
            if(grass){tint[c][0]=r/n;tint[c][1]=g/n;tint[c][2]=bl/n;
                mean[0]+=r/n;mean[1]+=g/n;mean[2]+=bl/n;known++;}
        }
        if(known&&!tileBook.n){
            for(int pass=0;pass<10;pass++){
                memcpy(grown,tint,sizeof tint);
                for(int y=1;y<SIDE-1;y++)for(int x=1;x<SIDE-1;x++){
                    int c=y*SIDE+x;
                    if(tint[c][3])continue;
                    float r=0,g=0,bl=0,n=0;
                    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
                        const float *q=tint[c+j*SIDE+i];
                        if(q[3]&&q[3]!=3){r+=q[0];g+=q[1];bl+=q[2];n++;}
                    }
                    if(n>0){grown[c][0]=r/n;grown[c][1]=g/n;grown[c][2]=bl/n;grown[c][3]=2;}
                }
                memcpy(tint,grown,sizeof tint);
            }
            for(int c=0;c<SIDE*SIDE;c++){
                if(tint[c][3]==1||tint[c][3]==3)continue;
                // Only open ground takes a borrowed grass tint. Roads, rock,
                // sand and water keep their own surface until learned.
                int kind=visibleLand.data[c].material;
                if(kind==1||kind==2||kind==6)continue;
                const float *q=tint[c][3]?tint[c]:mean;
                float k=tint[c][3]?1.f:1.f/known;
                uint32_t p=(uint32_t)(q[0]*k)|((uint32_t)(q[1]*k)<<8)|((uint32_t)(q[2]*k)<<16)|0xff000000u;
                uint32_t *t=patch+(c/SIDE)*TAPS*WINDOW_TAPS+(c%SIDE)*TAPS;
                for(int j=0;j<TAPS;j++)for(int i=0;i<TAPS;i++)t[j*WINDOW_TAPS+i]=p;
            }
        }
#ifdef AU_TEST
        if(getenv("AURORA_DUMP_GROUND")){
            FILE *f=fopen(getenv("AURORA_DUMP_GROUND"),"wb");
            if(f){
                fwrite(patch,4,WINDOW_TAPS*WINDOW_TAPS,f);
                for(int c=0;c<SIDE*SIDE;c++){
                    int x=lastX+c%SIDE,y=lastY+c/SIDE;
                    unsigned char rec[4]={visibleLand.data[c].material,visibleLand.data[c].visibility,
                        (unsigned)x<512&&(unsigned)y<512?learned[x+512*y]:0,visibleLand.data[c].tile&255};
                    fwrite(rec,1,4,f);
                }
                fclose(f);
            }
        }
#endif
        GLint row;
        glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        static int allocated;
        if(!allocated++)glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,WINDOW_TAPS,WINDOW_TAPS,0,GL_RGBA,GL_UNSIGNED_BYTE,patch);
        else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,WINDOW_TAPS,WINDOW_TAPS,GL_RGBA,GL_UNSIGNED_BYTE,patch);
#ifdef AU_TEST
        {static Uint64 mark;Uint64 nowT=SDL_GetPerformanceCounter();(void)mark;(void)nowT;}
#endif
        glActiveTexture(GL_TEXTURE6);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,SIDE,SIDE,GL_RG,GL_UNSIGNED_BYTE,plan);
        glActiveTexture(GL_TEXTURE5);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,row);
        groundDirty=0;
    }
}
