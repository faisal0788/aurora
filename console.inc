#include "interface.h"
#include "roster.inc"
// Native button locations and scrolling stay in the host. The UI samples
// live cameos, build clocks and radar, then composes vector controls at output DPI.
extern SDL_Texture *radar_image,*portraits;
static int pointerX=-1,pointerY=-1,pressed,tab;
static int ox,oy;
static float zoom;
static int Xp(float a){return ox+lroundf(a*zoom);}
static int Yp(float a){return oy+lroundf(a*zoom);}
static int dim(float a){return (int)fmaxf(1,lroundf(zoom*a));}
static void panel(float x,float y,float w,float h,unsigned c,int a){
    box(Xp(x),Yp(y),Xp(x+w)-Xp(x),Yp(y+h)-Yp(y),c,a);
}
static void line(float x,float y,float u,float v,float wt,unsigned c){
    segment(Xp(x),Yp(y),Xp(u),Yp(v),fmaxf(1,wt*zoom),c,255);
}
static void caption(const char *s,int font,float size,float x,float y,int align,unsigned c){
    label(s,font,dim(size),Xp(x),Yp(y),align,c,255);
}
static void circle(float x,float y,float radius,float width,unsigned c){
    for(int i=0;i<20;i++){
        float t=i*.31415926f;
        line(x+radius*cosf(t),y+radius*sinf(t),x+radius*cosf(t+.31415926f),y+radius*sinf(t+.31415926f),width,c);
    }
}
static int over(float x,float y,float w,float h){
    return pointerX>=Xp(x)&&pointerX<Xp(x+w)&&pointerY>=Yp(y)&&pointerY<Yp(y+h);
}
static void glyph(float x,float y,int n,unsigned c){
    #define S(a,b,d,e) line(x+(a),y+(b),x+(d),y+(e),1.19,c)
    if(n==0){
        S(-8,6,8,6);S(-7,6,-7,-3);S(-7,-3,-1,-6);S(-1,-6,-1,-2);
        S(-1,-2,5,-6);S(5,-6,5,6);S(-4,1,-4,3);S(0,1,0,3);S(7,-7,7,4);
    }else if(n==1){
        S(-6,-5,0,-7);S(0,-7,6,-5);S(-6,-5,-5,2);S(6,-5,5,2);
        S(-5,2,0,7);S(5,2,0,7);S(-3,-1,3,-1);S(0,-4,0,2);
    }else if(n==2){
        circle(x,y-3.2,3.62,1.14,c);S(-7,6,-6,2);S(-6,2,-2,1);
        S(2,1,6,2);S(6,2,7,6);S(-7,6,7,6);S(-5,-3,5,-3);
    }else if(n==3){
        S(-7,0,-5,-4);S(-5,-4,3,-4);S(3,-4,5,0);
        S(-7,0,7,0);S(-8,1,-6,5);S(8,1,6,5);S(-6,5,6,5);S(2,-3,9,-3);
        for(int j=-4;j<=4;j+=4)S(j,1,j,4);
    }else if(n==4||n==5){
        float a=n==4?-1:1;S(-4,a*3,0,-a*1);S(0,-a*1,4,a*3);
    }else if(n==6){
        S(-5,5,2,-2);S(-4,6,3,-1);S(1,-2,1,-5);S(1,-5,4,-6);
        S(6,-4,5,-1);S(5,-1,2,-1);
    }else if(n==7){
        caption("$",BOLD,13,x,y,1,c);
    }else if(n==8){
        circle(x,y,3.4,1.02,c);S(0,-6,0,-2);S(-6,0,-2,0);S(2,0,6,0);S(0,2,0,6);
    }else{
        S(-4,5,-4,-5);S(-4,-5,5,-4);S(5,-4,4,1);S(4,1,-4,0);
    }
    #undef S
}
static const char *unitTitle(Actor *p){
    static const char *title[]={"Grizzly","Rhino","Lasher","Apocalypse","Allied MCV","Soviet MCV","Yuri MCV","Battle Fortress"};
    if((unsigned)p->model<8)return title[p->model];
    if(!strcmp(p->name,"CMIN"))return "Chrono Miner";
    if(!strcmp(p->name,"HARV"))return "War Miner";
    if(!strcmp(p->name,"SMIN"))return "Slave Miner";
    if(!strcmp(p->name,"NAMISL"))return "Nuclear silo";
    if(!strcmp(p->name,"GAWEAT"))return "Weather control";
    for(int j=0;cardMap[j].id;j++)
        if(!strcmp(p->name,cardMap[j].id))return cardMap[j].label;
    switch(p->model){
        case 30:return "GI";case 31:return "Infantry";case 32:return "Engineer";case 33:return "Specialist";
        case 35:return "Airborne";case 39:return "Guardian";case 50:case 51:case 52:return "Construction yard";
        case 53:case 54:case 55:return "Power plant";case 56:return "Factory";case 58:return "Barracks";
        default:return p->name;
    }
}
// Cache only known production cards. The host still draws unknown
// types and special actions with their live counters.
static SDL_Texture *cardArt(const Card *card,int side){
    static SDL_Texture *cache[sizeof(cardMap)/sizeof(cardMap[0])][3];
    if(!mesh_ready||!meshFbo||targetW<240||targetH<144)return NULL;
    SDL_Texture **out=&cache[card->design][side];
    if(*out)return *out;
    const char *name=cardMap[card->design].id;
    int slot=artSlot(name);
    if(slot<84||slot>=AU_SLOT_COUNT||!counts[3+2*slot])return NULL;
    Actor p={.role=card->role,.health=1,.build=1,
             .scale=1,.vertical=1,.color=side==0?21:side==1?11:7};
    snprintf(p.name,sizeof p.name,"%s",name);
    routeActor(&p);
    if(p.mesh!=slot||p.model<0)return NULL;
    SDL_Surface *pixels=SDL_CreateRGBSurfaceWithFormat(0,240,144,32,SDL_PIXELFORMAT_RGBA32);
    if(!pixels)return NULL;
    renderPortrait(&p,0,0,120,72,pixels);
    *out=SDL_CreateTextureFromSurface(renderer,pixels);
    SDL_FreeSurface(pixels);
    if(*out){
        SDL_SetTextureScaleMode(*out,SDL_ScaleModeLinear);
        SDL_SetTextureBlendMode(*out,SDL_BLENDMODE_BLEND);
    }
    return *out;
}
static int cardImage(const Card *card,int x,int y,int sheetW,int sheetH,const CommandColors *palette){
    SDL_Texture *sprite=cardArt(card,displayed.side);
    if(!sprite){
        if(!portraits||card->pic>=MESH_CARD)return 0;
        int col=card->pic%4,row=card->pic/4;
        SDL_Rect src={col*sheetW/4+5,row*sheetH/4+10,sheetW/4-10,sheetH/4-55};
        SDL_RenderCopy(renderer,portraits,&src,&(SDL_Rect){Xp(x),Yp(y),dim(60),dim(48)});
        return 1;
    }
    panel(x,y,60,48,palette->base,255);
    panel(x+1,y+1,58,34,palette->lift,255);
    for(int i=0;i<6;i++)panel(x+1,y+1+i*5,58,5,palette->line,142-i*22);
    panel(x+6,y+30,48,3,palette->dark,42);
    panel(x+10,y+31,40,1,palette->dark,85);
    SDL_Rect box={Xp(x),Yp(y),dim(60),dim(36)};
    SDL_RenderCopyEx(renderer,sprite,NULL,&box,0,NULL,SDL_FLIP_VERTICAL);
    panel(x,y+35,60,1,palette->line,210);
    return 1;
}
static void insignia(float x,float y,int side,unsigned c){
    if(!side){
        for(int j=0;j<3;j++)for(int k=-1;k<=1;k+=2)
            line(x+k*3,y-2+j*2.6,x+k*(12-j*2),y-5+j*3,1.52,c);
        line(x-3,y-3,x,y+4,1.61,c);line(x+3,y-3,x,y+4,1.61,c);
    }else if(side==1){
        for(int i=0;i<5;i++){
            float a=i*1.256637f,b=a+2.513274f;
            line(x+8*sinf(a),y-8*cosf(a),x+8*sinf(b),y-8*cosf(b),1.49,c);
        }
    }else{
        for(int j=-1;j<=1;j+=2){
            line(x-10,y,x,y+j*5,1.32,c);line(x,y+j*5,x+10,y,1.32,c);
        }
        circle(x,y,2.4,1.47,c);
    }
}
// Sample the five fixed rows of the 1.001 standby images in RGB565.
// The red crest has no dominant colour, and a real radar map can have
// one. Unknown art and active maps always retain the native image.
static int standbyRows(const uint8_t *buf,int pitch,int side){
    static const uint32_t signature[3][5]={
        {0xf6da39f9,0x1b605587,0x6efefef1,0x70ef9ba4,0x0b1665c7},
        {0x37ebdf67,0x81dc2535,0x42a55e0f,0x4ef4c24f,0xf825cac3},
        {0xf663b7d8,0xcf1e772e,0x245db637,0xf5520b09,0x72b88385}
    };
    static const int rows[5]={58,76,95,115,139};
    int matches=0;
    for(int i=0;i<5;i++){
        const uint16_t *row=(const uint16_t*)(buf+rows[i]*pitch);
        uint32_t hash=2166136261u;
        for(int x=27;x<=141;x+=19)hash=(hash^row[x])*16777619u;
        matches+=hash==signature[side][i];
    }
    return matches;
}
static void consoleDraw(SDL_Rect dst,const uint8_t* px,int w,int h,int pitch,float k,unsigned now){
    static SDL_Texture *native;
    static int prevH;
    if(w<800||h<480||k<.60)return;
    zoom=k;ox=dst.x+dst.w-lroundf(168*k);oy=dst.y;
    if(!native||prevH!=h){
        if(native)SDL_DestroyTexture(native);
        native=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,168,h);prevH=h;
        if(!native)return;
        SDL_SetTextureScaleMode(native,SDL_ScaleModeLinear);
    }
    const uint8_t *buf=px+2*(w-168);
    SDL_UpdateTexture(native,NULL,buf,pitch);
    const CommandColors *tones=&commandColors[displayed.side];
    unsigned black=tones->dark,base=tones->base,raised=tones->lift,rim=tones->line;
    unsigned ice=tones->bright,muted=tones->muted,ink=0xf2f6fb;
    if(displayed.valid)tab=displayed.tab;
    panel(0,0,168,h,black,255);
    panel(0,0,1.3,h,ice,210);
    panel(2,0,166,21,base,255);
    panel(2,0,166,1,rim,255);
    // Cash stays at a fixed edge so changing digit counts never shift the HUD.
    insignia(18,10.5f,displayed.side,ice);
    caption("CREDITS",MONO,9,37,10,0,muted);
    char num[48];snprintf(num,sizeof num,"$%d",funds);
    labelFit(dim(70),num,BOLD,dim(14),Xp(159),Yp(10),2,0xffd78b,255);
    for(int i=0;i<2;i++){
        float x=8+i*77;
        int hot=over(x,21,75,16);
        panel(x,22,75,15,hot?rim:raised,255);
        glyph(x+11,29.3,i?8:9,hot?ink:ice);
        caption(i?"OPTIONS":"ALLIANCES",MONO,8.7,x+45,29.4,1,ink);
    }
    int matches=standbyRows(buf,pitch,displayed.side);
    int offline=matches>=3;
    consolePlate(Xp(6),Yp(39),dim(156),dim(124),dim(6),base,rim,ice);
    // Keep the active map at the exact coordinates used by the game.
    SDL_Rect radar={Xp(11),Yp(43),Xp(157)-Xp(11),Yp(159)-Yp(43)};
    static unsigned radarEpoch;
    static uint16_t previousRadar[116][146];
    static unsigned lit[116][146];
    static int tracking;
    if(offline){
        tracking=0;
        if(radar_image)SDL_RenderCopy(renderer,radar_image,NULL,&radar);
        panel(11,43,146,116,black,80);
        panel(11,43,146,116,raised,45);
        for(int i=0;i<4;i++){
            panel(15+35*i,65,.6,73,ice,36);
            panel(14,66+23*i,139,.6,ice,36);
        }
        panel(11,43,146,19,black,224);
        const char *command[]={"ALLIED COMMAND","SOVIET COMMAND","YURI COMMAND"};
        insignia(26,52.5f,displayed.side,ice);
        caption(command[displayed.side],BOLD,9.75,42,52.5f,0,ink);
        panel(11,62,146,.78,ice,177);
        panel(11,139,146,20,black,235);
        panel(18,147,4,4,0xffbd69,255);
        caption("RADAR OFFLINE",MONO,9,28,149,0,ink);
        if(motion)glow(Xp(20),Yp(149),dim(6),0xffaf54,120+88*sinf(now*.003f));
        for(int i=0;i<4;i++)panel(136+i*4,151-i*2,2,2+i*2,muted,140);
    }else{
        SDL_RenderCopy(renderer,native,&(SDL_Rect){11,43,146,116},&radar);
        // Briefly accent newly occupied radar pixels. Never retain the
        // old position, mark hidden units or use a simulation object list.
        if(motion){
            int reset=!tracking||radarEpoch!=sceneEpoch,budget=64;
            radarEpoch=sceneEpoch;tracking=1;
            for(int y=0;y<116;y++){
                const uint16_t *row=(const uint16_t*)(buf+(43+y)*pitch)+11;
                for(int x=0;x<146;x++){
                    unsigned c=row[x],old=previousRadar[y][x];
                    int r=c>>11,g=(c>>6)&31,b=c&31;
                    previousRadar[y][x]=c;
                    if(reset||SDL_max(r,SDL_max(g,b))<24||SDL_min(r,SDL_min(g,b))>12){lit[y][x]=0;continue;}
                    if(c!=old)lit[y][x]=now;
                    if(lit[y][x]&&now-lit[y][x]<210&&budget>0){
                        panel(11+x,43+y,1,1,0xffffff,110-(now-lit[y][x])/2);
                        budget--;
                    }
                }
            }
        }else tracking=0;
        for(int i=1;i<8;i++){
            float tick=i==4?3:1;
            panel(11+i*18.25,43-tick,1,tick,muted,210);
            panel(11+i*18.25,159,1,tick,muted,210);
        }
    }
    for(int i=0;i<2;i++){
        int x=8+i*77;
        int hot=over(x,166,75,26);
        int active=i?mouseUI.sell:mouseUI.repair;
        unsigned fg=active?black:hot?ink:ice;
        panel(x,166,75,25,active?ice:hot?(pressed?rim:raised):base,255);
        panel(x,166,75,.8,ice,hot?255:110);
        glyph(x+14,178,i+6,fg);
        caption(i?"SELL":"REPAIR",BOLD,10,x+46,178,1,active?black:ink);
    }
    // These four positions are the host tabs. Indicate work on hidden tabs
    // without changing the tab, scrolling a queue or posting a command.
    static float blend[4];
    static unsigned previous;
    float dt=fminf(1,(now-previous)/110.f);previous=now;
    const char *categories[]={"Structures","Support","Infantry","Vehicles"};
    int hotTab=-1;
    for(int i=0;i<4;i++){
        float x=25+i*29.7f;
        int hot=over(x,196,29.7,27);
        if(hot)hotTab=i;
        float target=tab==i?1.f:hot?.34f:0;
        blend[i]=motion?blend[i]+dt*(target-blend[i]):target;
        panel(x,196,28.7,26,blendInk(raised,ice,blend[i]),255);
        glyph(x+14.35,208,i,blend[i]>.56f?black:ink);
        if(tab==i)panel(x,221,28.7,1,ink,244);
        if(displayed.valid&&displayed.job[i]){
            float width=limit(28.7f*(displayed.job[i]-1)/54.f,1.2f,28.7f);
            panel(x,218,28.7,3,black,255);
            if(displayed.job[i]==55){
                panel(x+18,198,9,8,black,238);
                line(x+19,202,x+21,204,1.4f,0x86ffc0);
                line(x+21,204,x+25,199,1.4f,0x86ffc0);
            }
            panel(x,218,width,3,displayed.job[i]==55?0x6fe1ac:displayed.held[i]?0xff8c71:0xffcf76,255);
        }
    }
    if(flight){
        int turn=lroundf(fmodf(yaw,360.f));
        if(turn<0)turn+=360;
        snprintf(num,sizeof num,"%03d",turn);
        caption(num,MONO,8,13,201,1,muted);
        line(13,215,13+5*sa,215-5*ca,1.5f,ice);
        snprintf(num,sizeof num,"%.1fx",mag);
        caption(num,MONO,7.5,155,208,1,muted);
    }
    if(hotTab>=0){
        panel(-103,196,100,24,black,239);panel(-5,196,2,24,ice,255);
        caption(categories[hotTab],BOLD,11,-53,208,1,ink);
    }
    int overTile=0,last=0,rows=(h-270)/50;
    Card *hovered=NULL,*activeCard=NULL;
    int sheetW=0,sheetH=0;
    if(portraits)SDL_QueryTexture(portraits,NULL,NULL,&sheetW,&sheetH);
    for(int i=0;i<rows*2;i++){
        int x=22+62*(i%2),y=228+50*(i/2);
        if(y+49>h-40)break;
        // Empty Soviet slots include bright bevels. Use the host list for
        // occupancy, falling back to pixel sampling only for an unknown list.
        Card *card=displayed.valid&&i<displayed.n?displayed.tiles+i:NULL;
        int occupied=card!=NULL;
        if(!displayed.valid){
            int nonzero=0;
            for(int v=y+5;v<y+45&&nonzero<7;v+=3)for(int u=x+4;u<x+55;u+=3){
                uint16_t c=((const uint16_t*)(buf+v*pitch))[u];
                if((c&0xf800)>0x2000||(c&0x7e0)>0x140||(c&0x1f)>6)nonzero++;
            }
            occupied=nonzero>=7;
        }
        int hot=occupied&&over(x,y,60,48);
        if(!occupied)continue;
        last=i/2+1;
        int known=card&&card->pic>=0&&cardImage(card,x,y,sheetW,sheetH,tones);
        if(!known){
            SDL_RenderCopy(renderer,native,&(SDL_Rect){x,y,60,48},&(SDL_Rect){Xp(x),Yp(y),dim(60),dim(48)});
            overTile|=hot;
        }else{
            if(hot)hovered=card;
            int active=card->busy;
            unsigned accent=ice;
            if(active){
                activeCard=card;
                accent=card->held?0xffbf70:card->progress==54?0x79f4b6:ice;
                panel(x,y,60,36,black,86);
                if(card->progress==54)strcpy(num,"READY");
                else if(card->held)strcpy(num,"ON HOLD");
                else snprintf(num,sizeof num,"%d%%",100*card->progress/54);
                panel(x,y+19,60,14,black,211);
                caption(num,BOLD,10.3,x+30,y+26,1,accent);
                panel(x,y+33,60,3,rim,255);
                panel(x,y+33,60*card->progress/54.f,3,accent,255);
            }
            panel(x,y+36,60,12,hot?raised:base,255);
            labelFit(dim(57),card->label,BOLD,dim(9.6),Xp(x+30),Yp(y+42),1,ink,255);
            if(card->quantity){
                int w=card->quantity>9?20:14;
                panel(x+60-w,y,w,13,accent,255);
                snprintf(num,sizeof num,"%d",card->quantity);
                caption(num,BOLD,10.6,x+60-.5f*w,y+6,1,black);
            }
#ifdef AU_TEST
            if(getenv("AURORA_QUEUE_TRACE"))
                fprintf(stderr,"[queue] %d %s %d %d %d %d\n",tab,cardMap[card->design].id,
                        card->quantity,card->busy,card->progress,card->held);
#endif
        }
        panel(x,y,60,1,hot?ink:ice,hot?255:170);
        if(hot){
            panel(x,y,60,48,ice,24);
            panel(x,y,1,48,ice,235);panel(x+59,y,1,48,ice,235);
            panel(x,y+47,60,1,ice,235);
        }
    }
    // Empty rows stay clear. Use spare space for the current category and
    // live queues, without covering a single production or portrait target.
    int info=230+last*50,bottom=(selected&&h-192>info)?h-192:h-40;
    int room=info+32<bottom;
    if(hovered||(room&&activeCard)){
        Card *card=hovered?hovered:activeCard;
        int x=room?22:-139;
        int y=room?info:238+50*((int)(card-displayed.tiles)/2);
        consolePlate(Xp(x),Yp(y),dim(122),dim(30),0,base,rim,ice);
        panel(x,y,2,30,card->held?0xffcf76:ice,255);
        caption(card->label,BOLD,10.4,x+7,y+9,0,ink);
        if(card->busy&&card->progress==54)strcpy(num,card->role==2?"Ready to place":"Ready");
        else if(card->busy)snprintf(num,sizeof num,"%s  %d%%",card->held?"On hold":"Building",100*card->progress/54);
        else if(card->quantity)snprintf(num,sizeof num,"Queued  %d",card->quantity);
        else snprintf(num,sizeof num,"Base cost  $%d",card->cost);
        caption(num,MONO,8.7,x+7,y+21,0,ice);
    }else if(room){
        panel(22,info,122,1,rim,155);
        caption(categories[tab],BOLD,10.4,23,info+12,0,muted);
        snprintf(num,sizeof num,"%02d",displayed.rows[tab]);
        caption(num,MONO,10,143,info+12,2,ice);
    }
    int qy=info+36;
    for(int j=0;j<4&&qy+22<bottom;j++){
        if(!displayed.valid||!displayed.job[j])continue;
        int progress=displayed.job[j]-1;
        unsigned accent=displayed.held[j]?0xffbf70:progress==54?0x79f4b6:ice;
        if(progress==54)strcpy(num,"READY");
        else if(displayed.held[j])strcpy(num,"HOLD");
        else snprintf(num,sizeof num,"%d%%",progress*100/54);
        caption(categories[j],REGULAR,10.5,23,qy+6,0,ink);
        caption(num,MONO,9.4,144,qy+6,2,accent);
        panel(23,qy+14,121,2,raised,255);panel(23,qy+14,121*progress/54.f,2,accent,255);
        qy+=22;
    }
    int high=h-276;
    if(over(4,226,14,high)){
        snprintf(num,sizeof num,"Power   %d / %d",drain,generated);
        panel(-137,225,132,24,black,245);
        labelFit(dim(120),num,BOLD,dim(11),Xp(-71),Yp(237),1,drain>generated?0xff977c:ink,255);
    }
    panel(9,230,4,high,raised,255);
    if(generated>0||drain>0){
        int len=generated?lroundf(high*fminf(1.f,(float)drain/generated)):high;
        panel(9,230+high-len,4,len,drain>generated?0xff8867:0x57cca8,255);
    }
    for(int j=0;j<high;j+=7)panel(9,230+j,4,1,black,200);
    for(int i=0;i<2;i++){
        int x=25+i*60;
        panel(x,h-37,58,24,over(x,h-37,58,24)?rim:raised,255);
        glyph(x+29,h-25,i+4,muted);
    }
    Actor *focus=NULL;
    if(selected)for(int i=0;i<live_count;i++)if(member(live[i].id)&&live[i].role!=4&&(!focus||live[i].role<focus->role))focus=&live[i];
    if(focus && h-192>230+last*50){
        int y=h-190;
        consolePlate(Xp(19),Yp(y),dim(130),dim(146),dim(6),base,rim,ice);
        panel(20,y+1,128,18,raised,255);
        insignia(34,y+10,displayed.side,ice);
        caption(selected>1?"GROUP":"SELECTED",MONO,9,51,y+11,0,ink);
        snprintf(num,sizeof num,"%02d",selected);
        caption(num,MONO,10,141,y+11,2,ink);
        panel(22,y+21,124,96,raised,255);
        for(int i=0;i<7;i++)panel(23,y+24+i*14,121,.54,rim,110);
        for(int i=0;i<9;i++)panel(27+14*i,y+22,.5,93,rim,110);
        preview(focus,Xp(23),Yp(y+22),dim(122),dim(94));
        if(focus->capacity){
            panel(25,y+96,118,18,black,230);
            int loaded=(int)lroundf(100*focus->load);
            caption("CARGO",MONO,9,29,y+103,0,muted);
            snprintf(num,sizeof num,"%d%%",loaded);
            caption(num,MONO,10,139,y+103,2,0xffd471);
            panel(29,y+110,110,2,rim,255);
            if(loaded)panel(29,y+110,110*focus->load,2,0xffc44d,255);
        }
        labelFit(dim(79),unitTitle(focus),BOLD,dim(10.8),Xp(26),Yp(y+128),0,ink,255);
        snprintf(num,sizeof num,"%d%%",(int)lroundf(100*limit(focus->health,0,1)));
        unsigned vitality=focus->health>.50f?0x7ce6af:focus->health>.25f?0xffc260:0xff6d61;
        caption(num,MONO,10.8,141,y+128,2,vitality);
        panel(26,y+140,116,1.7,rim,255);
        panel(26,y+140,116*fminf(1,focus->health),1.7,vitality,255);
    }
    // When there is no portrait, show how much capacity another building
    // could draw. Never overlap a queue or a production target.
    if(!selected&&(generated>0||drain>0)&&qy+66<h-40){
        int y=h-105,low=drain>generated;
        unsigned accent=low?0xff977c:0x7ce6af;
        panel(22,y,122,58,base,255);
        panel(22,y,122,1,rim,255);
        caption(low?"Power deficit":"Power reserve",BOLD,10,28,y+11,0,ink);
        snprintf(num,sizeof num,"%+d",generated-drain);
        labelFit(dim(40),num,MONO,dim(10),Xp(139),Yp(y+11),2,accent,255);
        for(int j=0;j<2;j++){
            caption(j?"In use":"Output",REGULAR,10,28,y+30+14*j,0,muted);
            snprintf(num,sizeof num,"%d",j?drain:generated);
            caption(num,MONO,10,139,y+30+14*j,2,ink);
        }
    }
    // The lower command bar keeps the game's six original click regions.
    // Draw its icons at output resolution as well.
    if(w>=840&&h>=500&&k>=.69){
        ox=dst.x;
        int cy=h-16;
        panel(0,h-32,368,32,black,255);
        panel(w-204,h-32,36,32,black,255);
        panel(0,h-32,w-168,1,rim,245);
        for(int j=0;j<3;j++)line(17+j*4,cy-4,17+j*4,cy+4,1.3,muted);
        for(int j=0;j<6;j++){
            int cx=70+j*53;
            int hot=over(cx-26,h-31,52,31);
            panel(cx-25,h-29,50,26,hot?rim:base,255);
            unsigned col=hot?ink:ice;
            if(j<2){
                circle(cx,cy,8,.96,col);
                caption(j?"2":"1",BOLD,10,cx,cy,1,col);
            }else if(j==2){
                for(int u=-1;u<=1;u++)for(int v=-1;v<=1;v++)
                    panel(cx+u*5-1,cy+v*5-1,2.3,2.3,col,255);
            }else if(j==3){
                for(int u=-1;u<=1;u+=2)for(int v=-1;v<=1;v+=2){
                    line(cx+u*3,cy+v*2,cx+u*9,cy+v*7,1.4,col);
                    line(cx+u*9,cy+v*7,cx+u*5,cy+v*7,1.25,col);
                    line(cx+u*9,cy+v*7,cx+u*9,cy+v*3,1.25,col);
                }
            }else if(j==4){
                line(cx-6,cy-6,cx+6,cy-6,1.4,col);
                for(int u=-1;u<=1;u+=2){
                    line(cx+u*6,cy-6,cx+u*5,cy+2,1.35,col);
                    line(cx+u*5,cy+2,cx,cy+7,1.35,col);
                }
                line(cx,cy-3,cx,cy+3,2,col);
            }else{
                circle(cx-9,cy+5,1.6,1.2,col);
                line(cx-7,cy+5,cx+4,cy+5,1.3,col);
                line(cx+4,cy+5,cx+4,cy-7,1.3,col);
                panel(cx+4,cy-7,6,4,col,255);
            }
        }
        if(over(309,h-31,52,31)){
            panel(274,h-56,96,21,base,249);
            panel(274,h-36,96,1,ice,255);
            caption("Waypoints",BOLD,10,322,h-45,1,ink);
        }
        line(w-189,cy-4,w-184,cy,1.5,muted);
        line(w-189,cy+4,w-184,cy,1.5,muted);
        ox=dst.x+dst.w-lroundf(168*k);
    }
    if((flight||!overTile)&&(pointerX>=ox||pointerY>=Yp(h-32))&&pointerX<Xp(168)&&pointerY>=oy&&pointerY<Yp(h)){
        float x=(pointerX-ox)/k,y=(pointerY-oy)/k;
        line(x,y,x+2,y+12,3,black);line(x,y,x+10,y+8,3,black);
        for(int j=0;j<9;j++)line(x+j,y+j*.85,x+j*.13,y+j*1.37,1.4,ink);
        line(x+4,y+6,x+8,y+14,1.8,ink);
    }
#ifdef AU_TEST
    static int lastStatus=-9;
    if(displayed.n>0&&displayed.tiles[0].busy){
        Card *a=displayed.tiles;
        int status=a->pic<0?-2:a->held?-1:a->progress;
        if(status!=lastStatus)fprintf(stderr,"[production] %s stage=%d held=%d art=%d\n",a->label,a->progress,a->held,a->pic);
        lastStatus=status;
    }
    static int logi;
    if(++logi%130==1)fprintf(stderr,"[panel] side %d standby %d offline %d cash %d slots %d\n",displayed.side,matches,offline,funds,last);
#endif
}
