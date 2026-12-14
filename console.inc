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
    SDL_AtomicLock(&queueLock);displayed=queueState;SDL_AtomicUnlock(&queueLock);
    static const unsigned colors[][6]={
        {0x070e17,0x121f2f,0x1b3247,0x385672,0x78d6ff,0x95b2cc},
        {0x160f11,0x281718,0x402424,0x704037,0xff9469,0xd7ada0},
        {0x0f0a1b,0x211832,0x32234b,0x593f7d,0xc497ff,0xb9a7dc}};
    const unsigned *tones=colors[displayed.side];
    unsigned black=tones[0],base=tones[1],raised=tones[2],rim=tones[3],ice=tones[4],ink=0xe5f1fe,muted=tones[5];
    if(displayed.valid)tab=displayed.tab;
    panel(0,0,168,h,black,255);
    panel(0,0,1,h,0x637787,255);panel(1,0,1,h,0x17293e,255);
    panel(2,0,166,21,base,255);
    panel(1,0,1.3,h,ice,126);
    for(int j=0;j<3;j++)line(76+j*4.3,7,73+j*4.3,13,1.5,ice);
    line(13,6,17,10,.95,0xffc87c);line(17,10,13,14,.95,0xffc87c);
    line(13,14,9,10,.95,0xffc87c);line(9,10,13,6,.95,0xffc87c);
    caption("CREDITS",MONO,9,22,10,0,muted);
    char num[48];snprintf(num,sizeof num,"%d",funds);
    caption(num,BOLD,13.6,158,10,2,0xffd296);
    for(int i=0;i<2;i++){
        float x=8+i*77;
        panel(x,22,75,15,over(x,21,75,16)?rim:raised,255);
        glyph(x+11,29.3,i+9-(i?2:0),muted);
        caption(i?"OPTIONS":"ALLIANCES",MONO,8.4,x+45,29.4,1,ink);
    }
    // Compare to the highly uniform standby background. A live map is always
    // passed through when its original image replaces the standby insignia.
    int bins[4096]={0},dominant=0,blackCount=0;
    for(int y=49;y<154;y+=2)for(int x=15;x<153;x+=2){
        int c=((const uint16_t*)(buf+y*pitch))[x];if(!c){blackCount++;continue;}
        int idx=((c>>4)&0xf00)|((c>>3)&0xf0)|((c>>1)&15);
        int size=++bins[idx];if(size>dominant)dominant=size;
    }
    int offline=(dominant>485&&blackCount<700);
    panel(8,40,152,121,rim,255);
    SDL_Rect radar={Xp(9),Yp(41),Xp(159)-Xp(9),Yp(160)-Yp(41)};
    if(offline&&radar_image){
        SDL_RenderCopy(renderer,radar_image,NULL,&radar);
        panel(9,141,150,19,0x07131f,209);
        panel(16,149,3,3,0xf1b471,255);
        caption("RADAR OFFLINE",MONO,8.5,24,150,0,ink);
        if(motion)glow(Xp(16.9),Yp(150.3),dim(5),0xffb04d,120+90*sinf(now*.003f));
        line(144,153,144,150,1.32,muted);line(147,153,147,148,1.32,muted);
        line(150,153,150,146,1.32,muted);
    }else SDL_RenderCopy(renderer,native,&(SDL_Rect){11,43,146,116},&radar);
    for(int i=0;i<2;i++){
        int x=8+i*77;
        int hot=over(x,166,75,26);
        panel(x,166,75,25,hot?(pressed?0x365373:0x273e56):base,255);
        glyph(x+14,178,i+6,hot?ink:ice);
        caption(i?"SELL":"REPAIR",BOLD,9.52,x+46,178,1,ink);
    }
    for(int i=0;i<4;i++){
        float x=25+i*29.7f;
        int hot=over(x,196,29.7,27);
        panel(x,196,28.7,26,tab==i?rim:hot?base:raised,255);
        glyph(x+14.35,208,i,tab==i?ice:ink);
        if(tab==i)panel(x,220,28.7,2,ice,255);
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
        panel(x,y,60,48,hot?rim:base,185);
        if(card&&card->pic>=0&&portraits&&!card->busy){
            int col=card->pic%4,row=card->pic/4;
            SDL_Rect src={col*sheetW/4+5,row*sheetH/4+10,sheetW/4-10,sheetH/4-55};
            SDL_Rect dest={Xp(x),Yp(y),dim(60),dim(48)};
            SDL_RenderCopy(renderer,portraits,&src,&dest);
            panel(x,y+36,60,12,black,220);
            caption(card->label,BOLD,8.3,x+30,y+42,1,ink);
            panel(x,y,60,1,hot?ink:ice,220);
            if(hot){hovered=card;panel(x,y,60,36,ice,34);}
            last=i/2+1;
        }else if(occupied){
            overTile|=hot;
            last=i/2+1;
            SDL_RenderCopy(renderer,native,&(SDL_Rect){x,y,60,48},&(SDL_Rect){Xp(x),Yp(y),dim(60),dim(48)});
            panel(x,y,60,1,hot?ink:ice,222);
            if(hot)panel(x,y,60,48,ice,32);
            if(card&&card->pic>=0&&card->busy&&portraits){
                int col=card->pic%4,row=card->pic/4;
                SDL_Rect src={col*sheetW/4+5,row*sheetH/4+10,sheetW/4-10,sheetH/4-55};
                SDL_RenderCopy(renderer,portraits,&src,&(SDL_Rect){Xp(x),Yp(y),dim(60),dim(48)});
                overTile=0;
                panel(x,y,60,48,black,91);panel(x,y+32,60,16,black,220);
                if(card->progress>=54)strcpy(num,"READY");
                else if(card->held)strcpy(num,"ON HOLD");
                else snprintf(num,sizeof num,"%d%%",100*card->progress/54);
                caption(num,BOLD,10,x+30,y+39,1,ink);
                panel(x,y+45,60,3,rim,255);panel(x,y+45,60*card->progress/54.f,3,ice,255);
                if(hot)hovered=card;
                activeCard=card;
            }
        }else{
            line(x+28,y+24,x+32,y+24,.5,0x2d4356);line(x+30,y+22,x+30,y+26,.5,0x2d4356);
            panel(x,y,10,.62,rim,155);panel(x,y,.62,8,rim,155);
        }
    }
    if(last*50+268<h-196 && (hovered||activeCard)){
        Card *card=hovered?hovered:activeCard;
        int y=230+last*50;
        panel(22,y,122,30,base,255);
        caption(card->label,BOLD,9.9,27,y+9,0,ink);
        if(card->busy)snprintf(num,sizeof num,"%s",card->progress==54?"Ready to place":card->held?"On hold":"In production");
        else snprintf(num,sizeof num,"Base cost  $%d",card->cost);
        caption(num,MONO,8.2,27,y+21,0,ice);
    }
    int high=h-276;
    panel(9,230,4,high,raised,255);
    if(generated>0){
        int len=lroundf(high*fminf(1.f,(float)drain/generated));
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
        panel(19,y,130,146,base,255);panel(19,y,130,1,rim,255);
        caption("SELECTION",MONO,9,26,y+11,0,ice);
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
        caption(unitTitle(focus),BOLD,10.8,26,y+128,0,ink);
        snprintf(num,sizeof num,"%d%%",(int)lroundf(100*limit(focus->health,0,1)));
        caption(num,MONO,10.8,141,y+128,2,0x85efd0);
        panel(26,y+140,116,1.7,rim,255);
        panel(26,y+140,116*fminf(1,focus->health),1.7,0x66d6ae,255);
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
            unsigned col=hot?ink:0x94cbe6;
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
    if(++logi%130==1)fprintf(stderr,"[panel] radar %d black %d offline %d cash %d slots %d\n",dominant,blackCount,offline,funds,last);
#endif
}
