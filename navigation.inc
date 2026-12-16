typedef struct {int id;const char *name;} Action;
static const Action main_actions[]={{1667,"Single player"},{1400,"Network"},{1668,"Westwood Online"},{1372,"Options"},{1670,"Movies and credits"},{1006,"Exit game"},{0,NULL}};
static const Action single_actions[]={{1401,"Skirmish"},{1672,"New campaign"},{1673,"Load saved game"},{1670,"Back"},{0,NULL}};
static const Action pause_actions[]={{1670,"Resume mission"},{1313,"Game controls"},{1310,"Load game"},{1311,"Save game"},{1312,"Delete game"},{1314,"Abort mission"},{0,NULL}};
static const Action quit_actions[]={{1670,"Resume mission"},{1737,"Quit"},{0,NULL}};
// A question box: its buttons are read from the dialog each time.
static Action prompt_actions[4];
static char promptNames[3][40];
static const Action *promptFor(void){
    static const int ids[]={1454,1,6,7,2};
    struct Dialog dialog=top();
    int n=0;
    for(int j=0;j<5&&n<3;j++){
        unsigned c=hle_dialog_item(dialog.handle,ids[j]);
        if(!c||!(hle_window_style(c)&0x10000000))continue;
        char raw[96];auroraRawText(c,raw);
        const char *s=!strncmp(raw,"GUI:",4)?raw+4:raw;
        snprintf(promptNames[n],sizeof promptNames[n],"%s",*s?s:ids[j]==2?"Cancel":"OK");
        prompt_actions[n]=(Action){ids[j],promptNames[n]};n++;
    }
    prompt_actions[n]=(Action){0,NULL};
    return n?prompt_actions:NULL;
}
// The message the game wrote in the box, lifted from its frame as lettering.
static void promptMessage(int x,int y,float k){
    struct Dialog dialog=top();
    unsigned c=hle_dialog_item(dialog.handle,1456);
    int l,t,r,b;
    if(!c||!framePx||!hle_window_screen_rect(c,&l,&t,&r,&b))return;
    if(l<0)l=0;
    if(t<0)t=0;
    if(r>frameW)r=frameW;
    if(b>frameH)b=frameH;
    int w=r-l,h=b-t;
    if(w<=0||h<=0||w>1024||h>400)return;
    static SDL_Texture *tex;static int tw,th;
    static uint32_t bits[1024*400];
    if(!tex||tw!=w||th!=h){
        if(tex)SDL_DestroyTexture(tex);
        tex=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,w,h);
        if(!tex)return;
        tw=w;th=h;SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(tex,SDL_ScaleModeLinear);
    }
    int x0=w,x1=0;
    for(int j=0;j<h;j++){
        const uint16_t *line=(const uint16_t*)(framePx+(t+j)*framePitch)+l;
        for(int i=0;i<w;i++){
            unsigned p=line[i];int red=p>>11,green=(p>>5)&63,blue=p&31;
            // The game letters its messages in yellow.
            int ink=red>=18&&green>=34&&blue<=14;
            bits[j*w+i]=ink?0xff000000u|0xffe9b0:0;
            if(ink){if(i<x0)x0=i;if(i>x1)x1=i;}
        }
    }
    if(x1<x0)return;
    SDL_UpdateTexture(tex,NULL,bits,4*w);
    float s=k*1.9f;
    SDL_Rect from={x0,0,x1-x0+1,h};
    SDL_SetTextureColorMod(tex,0,0,0);SDL_SetTextureAlphaMod(tex,170);
    SDL_RenderCopyF(renderer,tex,&from,&(SDL_FRect){x+2*k,y+2*k,from.w*s,h*s});
    SDL_SetTextureColorMod(tex,255,255,255);SDL_SetTextureAlphaMod(tex,255);
    SDL_RenderCopyF(renderer,tex,&from,&(SDL_FRect){x,y,from.w*s,h*s});
}
static const Action *menu_for(int id){if(id==0x120)return promptFor();return id==0xe2?main_actions:id==0x100?single_actions:id==0xb5?pause_actions:id==0xb6?quit_actions:NULL;}
// Set when the player confirms quitting, until the next menu is up.
static unsigned leaving;
static int focus,pressed=-1;
static unsigned entered,sent;
static void nav_reset(void){entered=SDL_GetTicks();focus=0;pressed=-1;sent=0;}
static void navigate(int n){
    struct Dialog dialog=top();
    if(dialog.id!=(unsigned)page||n<0||(sent&&SDL_GetTicks()-sent<700))return;
    int id=menu_for(page)[n].id;
    unsigned h=hle_dialog_item(dialog.handle,id);
    if(!h||hle_window_style(h)&0x8000000)return;
    hle_post_message(dialog.handle,0x111,id,h);
    sent=SDL_GetTicks();
    if(page==0xb6&&id==1737)leaving=sent;
    fprintf(stderr,"[Aurora] %x command %d\n",page,id);
}
static float ratio(void){return fminf(sh/900.f,sw/1310.f);}
static int nav_event(const SDL_Event *e,int x,int y){
    const Action *a=menu_for(page);int n=0;
    while(a[n].name)n++;
    if(e->type==SDL_KEYDOWN||e->type==SDL_KEYUP){
        int key=e->key.keysym.scancode;
        if(key==SDL_SCANCODE_F9||key==SDL_SCANCODE_F10||key==SDL_SCANCODE_F11||key==SDL_SCANCODE_F12||e->key.keysym.mod&KMOD_ALT)return 0;
        if(e->type==SDL_KEYUP)return 1;
        if(key==SDL_SCANCODE_UP)focus=(focus+n-1)%n;
        if(key==SDL_SCANCODE_DOWN||key==SDL_SCANCODE_TAB)focus=(focus+1)%n;
        if(!e->key.repeat&&(key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_SPACE||key==SDL_SCANCODE_KP_ENTER))navigate(focus);
        if(!e->key.repeat&&key==SDL_SCANCODE_ESCAPE)navigate(page==0xb5||page==0xb6?0:n-1);
        return 1;
    }
    if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP&&e->type!=SDL_MOUSEMOTION)return 0;
    float k=ratio();
    int hit=(int)floorf(((y-sh*.45f)/k+29)/61.f);
    if(x<.075*sw||x>.075*sw+k*366||hit<0||hit>=n)hit=-1;
    if(hit>=0)focus=hit;
    if(e->type==SDL_MOUSEBUTTONDOWN&&e->button.button==1)pressed=hit;
    if(e->type==SDL_MOUSEBUTTONUP){
        if(e->button.button==1&&hit>=0&&hit==pressed)navigate(hit);
        if(e->button.button==3&&page==0x100)navigate(n-1);
        pressed=-1;
    }
    return 1;
}
// Points in the source illustration. Crop around the ring on narrow windows.
static float mod1(float v){return v-floorf(v);}
static void atmosphere(void){
    float k=fmaxf(sw/1672.f,sh/941.f);
    int ox=(sw-1672*k)*.76f,oy=(sh-941*k)*.20f;
    SDL_RenderCopy(renderer,summit,NULL,&(SDL_Rect){ox,oy,ceilf(k*1672),ceilf(k*941)});
    float t=motion?(SDL_GetTicks()%3600000)*.001f:0;
    float x=ox+1293*k,y=oy+276*k;
    if(warRoom){
        ox=(sw-1672*k)*.5f;oy=(sh-941*k)*.5f;
        SDL_RenderCopy(renderer,summit,NULL,&(SDL_Rect){ox,oy,ceilf(k*1672),ceilf(k*941)});
        if(motion){
            // The coil on the valley floor discharges; the console lamps breathe.
            int was=themeUI;themeUI=0;
            float arc=powf(fmaxf(0,sinf(t*2.3f)*sinf(t*7.1f)),2);
            glow(ox+697*k,oy+450*k,(120+60*arc)*k,0x5a7dff,40+120*arc);
            glow(ox+697*k,oy+445*k,34*k,0xe8f0ff,60+150*arc);
            float lamp=.5f+.5f*sinf(t*1.3f);
            glow(ox+236*k,oy+810*k,70*k,0xff2a1a,30+40*lamp);
            glow(ox+560*k,oy+690*k,150*k,0xffa23a,26+14*lamp);
            themeUI=was;
        }
        for(int j=0;j<110;j++){
            float f=(1.f-j/110.f);
            box(j*sw/200,0,(j+1)*sw/200-j*sw/200,sh,0x06080a,185*f*f);
        }
        return;
    }
    if(motion){
        float pulse=.5+.5*sinf(2.12*t);
        glow(x,y,220*k,0x9e3bff,25+32*pulse);
        glow(x,y,(52+pulse*35)*k,0xe6b7ff,85+73*pulse);
        int points[][2]={{1138,38},{1462,37},{1574,47},{1042,140},{750,496},{1530,464}};
        for(int i=0;i<6;i++){
            float f=fmaxf(0,sinf(t*3.4f+1.3f*(i%3)));
            glow(ox+points[i][0]*k,oy+points[i][1]*k,25*k,0xff274b,205*f*f*f);
        }
        // Electrical filaments branch from the core for a fraction of a cycle.
        for(int i=0;i<3;i++){
            float cycle=t*.79f+i*.38f,z=mod1(cycle);
            if(z>.23f)continue;
            float angle=floorf(cycle)*4.39f+i*2.10f;
            float ex=151*cosf(angle)+19*sinf(angle),ey=145*sinf(angle);
            float ax=x,ay=y;
            for(int j=1;j<=16;j++){
                float r=j/16.f,tilt=cosf(j*227.1f+floorf(t*15)*3.3f)*.06f*sinf(3.14f*r);
                float bx=x+k*(ex*r+ey*tilt),by=y+k*(ey*r-ex*tilt);
                segment(ax,ay,bx,by,k*4,0x9231eb,46*(1-z/.23));
                segment(ax,ay,bx,by,k*1.6,0xf8eaff,193*(1-z/.23));
                ax=bx;ay=by;
            }
        }
        for(int i=1;i<=360;i++){
            float d=.3f+mod1(i*.93346f)*.85f;
            float a=mod1(i*.618034f-t*.024f*d+.006*sinf(.75*t+i));
            float b=mod1(i*.41421356f+t*.063f*d);
            if(a<.25f)continue;
            float l=d*d*k;
            segment(a*sw,b*sh,a*sw-1.8*l,b*sh+3.8*l,fmaxf(1,l*1.26),0xdde4ff,25+80*d);
        }
    }
    for(int j=0;j<130;j++){
        float f=(1.f-j/130.f);
        box(j*sw/200,0,(j+1)*sw/200-j*sw/200,sh,0x050816,155*f*f);
    }
}

// ---- General reskin for the game's remaining option screens ----
// The game keeps every control where it is and handles all input. Only the
// picture changes: each control is redrawn in place from its live state.
typedef struct {unsigned h;int id;} FormItem;
static FormItem formItems[96];
static int formCount,formPage=-1,formOk;
static unsigned formScan;
static void formRefresh(void){
    unsigned t=SDL_GetTicks();
    if(formPage==page&&t-formScan<500)return;
    formPage=page;formScan=t;formCount=0;formOk=0;
    struct Dialog dialog=top();
    if(dialog.id!=(unsigned)page||!page||page==0xffff)return;
    int back=0,title=0;
    for(int id=1;id<4000&&formCount<96;id++){
        unsigned c=hle_dialog_item(dialog.handle,id);
        if(!c)continue;
        formItems[formCount++]=(FormItem){c,id};
        back|=id==1670;title|=id==1684;
    }
    formOk=back&&title;
}
static int isForm(void){
    if(page==0xb5||page==0xb6||page==0xe2||page==0x100||page==0x102||page==0x6b||page==0x120)return 0;
    formRefresh();return formOk;
}
static void pretty(const char *raw,char *out,int caps){
    const char *s=!strncmp(raw,"GUI:",4)?raw+4:raw;
    int n=0;
    for(int i=0;s[i]&&n<90;i++){
        if(i&&isupper((unsigned char)s[i])&&islower((unsigned char)s[i-1]))out[n++]=' ';
        out[n++]=caps?toupper((unsigned char)s[i]):s[i];
    }
    out[n]=0;
    if(!strcmp(out,"Blank")||!strcmp(out,"BLANK"))out[0]=0;
}
// The campaign emblems are textless Static controls. Their parent dialog
// handles the clicks. Keep its rectangles and the live difficulty slider,
// including the host's thumb position, without intercepting any events.
static void campaignDraw(SDL_Rect dst){
    struct Dialog dialog=top();
    if(dialog.id!=0x94||!framePx||frameW<=0||frameH<=0)return;
    static SDL_Texture *source;
    static int width,height;
    if(width!=frameW||height!=frameH||!source){
        if(source)SDL_DestroyTexture(source);
        width=frameW;height=frameH;
        source=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,width,height);
        if(!source)return;
        SDL_SetTextureScaleMode(source,SDL_ScaleModeLinear);
    }
    if(SDL_UpdateTexture(source,NULL,framePx,framePitch))return;
    float fx=dst.w/(float)frameW,fy=dst.h/(float)frameH;
    const int controls[]={1770,1772,1295,1670};
    SDL_Rect from[4],to[4];
    for(int i=0;i<4;i++){
        unsigned c=hle_dialog_item(dialog.handle,controls[i]);
        int l,t,r,b;
        if(!c||!hle_window_screen_rect(c,&l,&t,&r,&b)||l<0||t<0||r>frameW||b>frameH||l>=r||t>=b)return;
        from[i]=(SDL_Rect){l,t,r-l,b-t};
        to[i]=(SDL_Rect){dst.x+lroundf(l*fx),dst.y+lroundf(t*fy),lroundf((r-l)*fx),lroundf((b-t)*fy)};
    }
    atmosphere();
    int was=themeUI;themeUI=0;
    box(0,0,sw,sh,0x060b12,141);
    SDL_Point mouse={pointerPX,pointerPY};
    for(int i=0;i<2;i++){
        SDL_Rect r=to[i];
        int hot=SDL_PointInRect(&mouse,&r);
        unsigned edge=i?0xff7853:0x71cbff;
        int stroke=fmaxf(1,fy*(hot?2:1));
        int tx=r.x+.585f*r.w;
        // Frame the emblem inside the real hit rectangle. A strip of the
        // surrounding menu artwork is also present in the static's bitmap.
        SDL_Rect crest=from[i];
        crest.x+=crest.w*14/100;crest.w=crest.w*72/100;
        crest.y+=crest.h/20;crest.h=crest.h*9/10;
        SDL_Rect inset={r.x+r.w*.032f,r.y+r.h*.17f,r.w*.504f,r.h*.66f};
        box(r.x-3,r.y+3,r.w+6,r.h+3,0x020509,144);
        box(r.x,r.y,r.w,r.h,hot?0x152333:0x0a111b,248);
        box(r.x,r.y,r.w,r.h,edge,hot?49:13);
        box(r.x,r.y,stroke*2,r.h,edge,255);
        box(r.x,r.y,r.w,stroke,edge,hot?255:99);
        box(r.x,r.y+r.h-stroke,r.w,stroke,edge,hot?255:55);
        SDL_RenderCopy(renderer,source,&crest,&inset);
        label(i?"SOVIETS":"ALLIES",BOLD,24*fy,tx,r.y+r.h*.44f,0,hot?0xffffff:edge,255);
        label("Start campaign",REGULAR,14*fy,tx,r.y+r.h*.64f,0,0xe1e5e9,255);
        int x=r.x+r.w-16*fx,y=r.y+r.h/2;
        segment(x-5*fx,y-6*fy,x,y,1.7f*fy,edge,255);
        segment(x-5*fx,y+6*fy,x,y,1.7f*fy,edge,255);
    }
    SDL_Rect slider=to[2],back=to[3];
    int pad=6*fx;
    box(slider.x-pad,slider.y-pad,slider.w+2*pad,slider.h+2*pad,0x090e16,233);
    SDL_RenderCopy(renderer,source,&from[2],&slider);
    label("DIFFICULTY",BOLD,14*fy,slider.x+slider.w/2,slider.y-22*fy,1,0xffda96,255);
    int hot=SDL_PointInRect(&mouse,&back);
    plate(plateButton,back.x,back.y,back.w,back.h,back.h*.28f,hot?0xffffff:0xbebebe,255);
    label("BACK",BOLD,back.h*.58f,back.x+back.w/2,back.y+back.h/2,1,0xffe9b0,255);
    themeUI=was;
}
static void formDraw(SDL_Rect dst){
    if(page==0x94){campaignDraw(dst);return;}
    if(!frameW||!frameH)return;
    float fx=dst.w/(float)frameW,fy=dst.h/(float)frameH;
    #define FX(v) (dst.x+(int)lroundf((v)*fx))
    #define FY(v) (dst.y+(int)lroundf((v)*fy))
    atmosphere();
    int was=themeUI;themeUI=0;
    box(0,0,sw,sh,0x050607,150);
    // The plate sits behind everything that is not a side button.
    int l=1<<30,t=1<<30,r=-1,b=-1;
    char text[96],raw[96];
    for(int i=0;i<formCount;i++){
        unsigned c=formItems[i].h;int id=formItems[i].id;
        if(!(hle_window_style(c)&0x10000000)||id==1684||id==1685)continue;
        int a,e,f,g;if(!hle_window_screen_rect(c,&a,&e,&f,&g))continue;
        if(a>frameW*.82f)continue;
        if(a<l)l=a;
        if(e<t)t=e;
        if(f>r)r=f;
        if(g>b)b=g;
    }
    if(r>l&&platePanel)plate(platePanel,FX(l-46),FY(t-40),FX(r+46)-FX(l-46),FY(b+40)-FY(t-40),(int)(44*fy),0xffffff,250);
    for(int i=0;i<formCount;i++){
        unsigned c=formItems[i].h;int id=formItems[i].id;
        unsigned style=hle_window_style(c);
        if(!(style&0x10000000)||id==1685)continue;
        int a,e,f,g;if(!hle_window_screen_rect(c,&a,&e,&f,&g))continue;
        int x=FX(a),y=FY(e),w=FX(f)-x,h=FY(g)-y,off=!!(style&0x08000000);
        const char *kind=hle_window_class(c);
        auroraRawText(c,raw);
        SDL_Point p={pointerPX,pointerPY};SDL_Rect area={x,y,w,h};
        int hot=!off&&SDL_PointInRect(&p,&area);
        if(id==1684){
            pretty(raw,text,1);
            label(text,BOLD,(int)(34*fy),FX(64),FY(62),0,0x000000,170);
            label(text,BOLD,(int)(34*fy),FX(62),FY(60),0,0xffe9b0,255);
            box(FX(62),FY(84),FX(360)-FX(62),2,0xffb43c,200);
        }else if(!strcmp(kind,"Button")&&((style&15)==2||(style&15)==3)){
            int on=hle_send(c,0xF0,0,0)&1,s=h<w?h:w;
            box(x,y,s,s,0x0c0d0e,255);box(x,y,s,1,0x8a6d37,255);box(x,y+s-1,s,1,0x8a6d37,255);
            box(x,y,1,s,0x8a6d37,255);box(x+s-1,y,1,s,0x8a6d37,255);
            if(on){
                segment(x+s*.2f,y+s*.55f,x+s*.42f,y+s*.78f,s*.16f,0xffcf7a,255);
                segment(x+s*.42f,y+s*.78f,x+s*.82f,y+s*.22f,s*.16f,0xffcf7a,255);
            }
            pretty(raw,text,0);
            label(text,REGULAR,(int)(h*.95f),x+s+(int)(8*fx),y+h/2,0,off?0x6f6a5c:hot?0xffe9b0:0xd8d2c0,255);
        }else if(!strcmp(kind,"Button")){
            plate(plateButton,x,y,w,h,(int)(h*.28f),off?0x707070:hot?0xffffff:0xc4c4c4,255);
            if(hot){
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
                box(x+3,y+3,w-6,h-6,0x5a1808,170);
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
                box(x+4,y+h-4,w-8,2,0xffb43c,255);
            }
            pretty(raw,text,1);
            label(text,BOLD,(int)(h*.62f),x+w/2,y+h/2,1,off?0x77705f:hot?0xffe9b0:0xd8d2c0,255);
        }else if(!strcmp(kind,"Static")){
            pretty(raw,text,0);
            int mode=style&3;
            if(text[0])label(text,id==1036?BOLD:REGULAR,(int)((id==1036?24:17)*fy),mode==1?x+w/2:mode==2?x+w:x,y+h/2,mode,
                id==1036?0xffe9b0:off?0x6f6a5c:0xd8d2c0,255);
        }else if(strstr(kind,"trackbar")){
            int lo=hle_send(c,0x401,0,0),hi=hle_send(c,0x402,0,0),pos=hle_send(c,0x400,0,0);
            float u=hi>lo?(pos-lo)/(float)(hi-lo):0;
            int cy=y+h/2,pad=(int)(10*fx);
            box(x+pad,cy-3,w-2*pad,6,0x0b0c0d,255);box(x+pad,cy-3,w-2*pad,1,0x000000,255);box(x+pad,cy+3,w-2*pad,1,0x55503f,255);
            box(x+pad,cy-2,(int)((w-2*pad)*u),4,off?0x5a5345:0xc98a2a,255);
            for(int n=0;hi>lo&&n<=hi-lo&&hi-lo<=12;n++)box(x+pad+(w-2*pad)*n/(hi-lo),cy+6,1,4,0x8a6d37,200);
            int kx=x+pad+(int)((w-2*pad)*u);
            plate(plateButton,kx-(int)(7*fx),y+1,(int)(14*fx),h-2,(int)(4*fy),off?0x808080:0xffffff,255);
        }else if(!strcmp(kind,"ListBox")){
            box(x,y,w,h,0x0a0b0c,235);
            box(x,y,w,1,0x000000,255);box(x,y+h-1,w,1,0x6b5a36,255);box(x,y,1,h,0x000000,255);box(x+w-1,y,1,h,0x6b5a36,255);
            int count=hle_send(c,0x18B,0,0),chosen=hle_send(c,0x188,0,0),first=hle_send(c,0x18E,0,0);
            int rowN=hle_send(c,0x1A1,0,0);
            if(rowN<8||rowN>60)rowN=18;
            int row=(int)lroundf(rowN*fy);
            if(first<0)first=0;
            for(int n=first;n<count&&(n-first+1)*row<=h+row/2;n++){
                int ry=y+(n-first)*row;
                if(ry+row>y+h)break;
                if(n==chosen){box(x+2,ry+1,w-4,row-1,0x6a2410,255);box(x+2,ry+row-1,w-4,1,0xffb43c,220);}
                auroraItemText(c,n,text);
                label(text,REGULAR,(int)(row*.78f),x+(int)(10*fx),ry+row/2,0,n==chosen?0xffe9b0:0xcfc8b4,255);
            }
            if(!count&&h<40*fy){auroraRawText(c,raw);pretty(raw,text,0);label(text,REGULAR,(int)(h*.7f),x+(int)(8*fx),y+h/2,0,0xd8d2c0,255);}
        }else if(!strcmp(kind,"Edit")){
            box(x,y,w,h,0x0a0b0c,235);box(x,y+h-1,w,1,0xffb43c,220);
            label(raw,REGULAR,(int)(h*.7f),x+(int)(8*fx),y+h/2,0,0xffe9b0,255);
        }
    }
    themeUI=was;
    #undef FX
    #undef FY
}
static void nav_draw(void){
    float k=ratio(),now=SDL_GetTicks(),in=motion?fminf(1,(now-entered)/300.f):1;
    int x=.075*sw;
    atmosphere();
    unsigned violet=0xccafff;
    int title=sh*.135;
    for(int j=0;j<3;j++)segment(x+(4+j*10)*k,title+9*k,x+(12+j*10)*k,title-9*k,k*6,violet,255-j*48);
    const char *pre="RED ALERT 2";
    for(int j=0;pre[j];j++)label((char[]){pre[j],0},BOLD,19*k,x+k*(57+18*j),title,1,0xe0d3ff,255);
    if(mark){
        SDL_SetTextureColorMod(mark,70,12,8);
        SDL_RenderCopy(renderer,mark,NULL,&(SDL_Rect){x,sh*.175+4*k,670*k,86*k});
        SDL_SetTextureColorMod(mark,255,236,200);
        SDL_RenderCopy(renderer,mark,NULL,&(SDL_Rect){x,sh*.175,670*k,86*k});
    }else label("YURI’S REVENGE",BOLD,65*k,x,.22*sh,0,0xffffff,255);
    if(page==0x120)promptMessage(x,.315f*sh,k);
    else label(page==0x100?"Single player":page==0xb5?"Game paused":page==0xb6?"What would you like to do?":"Main menu",REGULAR,19*k,x+2*k,.363*sh,0,0xc9cce5,248);
    int start=page==0x100?138:page==0xb6?260:page==0x120?355:125;
    box(x+k*start,.364*sh,(355-start)*k,1,0xadc2fc,98);
    const Action *a=menu_for(page);
    static float hover[6];
    static unsigned last;
    float dt=fminf(1,(now-last)/95.f);last=now;
    for(int i=0;a[i].name;i++){
        float target=i==focus;
        hover[i]=motion?hover[i]+(target-hover[i])*dt:target;
        float q=hover[i];
        int y=sh*.45f+i*k*61,u=x-(1-in)*(1-in)*k*32,w=k*355;
        int mask=q*255;
        if(plateButton){
            // Steel plates: the chosen one lights up and slides forward.
            int was=themeUI;themeUI=0;
            int px=u+q*10*k,py=y-26*k+(pressed==i?2*k:0),ph=52*k;
            plate(plateButton,px,py,w,ph,13*k,pressed==i?0x9a9a9a:0xb4b4b4+0x4b4b4b*(mask>127),255);
            if(mask){
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
                box(px+4*k,py+4*k,w-8*k,ph-8*k,0x5a1808,mask*150/255);
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
                box(px+6*k,py+ph-7*k,w-12*k,2*k,0xffb43c,mask);
                for(int j=-1;j<=1;j+=2)segment(px+w-34*k,y+8*j*k,px+w-24*k,y,3*k,0xffcf7a,mask);
            }
            char caps[64];int n=0;
            for(const char *c=a[i].name;*c&&n<63;c++)caps[n++]=toupper((unsigned char)*c);
            caps[n]=0;
            label(caps,BOLD,k*27,px+42*k+2*k,y+1*k,0,0x000000,170);
            label(caps,BOLD,k*27,px+42*k,y-1*k,0,q>.5?0xffe9b0:0xd8d2c0,255);
            themeUI=was;
            continue;
        }
        if(mask){
            unsigned color=pressed==i?0x9a79e3:0xd5bdff;
            box(u,y-27*k,w-(int)(18*k),54*k,color,mask);
        }
        unsigned fg=q>.5?0x15132b:0xf3f5ff;
        label(a[i].name,BOLD,k*26,u+(46+5*q)*k,y-1*k,0,fg,255);
    }
    const char *keys[]={"F10","F11"};
    for(int i=0;i<2;i++){
        int u=x+(i?168:0)*k,y=.922*sh;
        box(u,y-12*k,42*k,24*k,0x4d5069,155);
        label(keys[i],MONO,16*k,u+21*k,y,1,0xe0d5ff,255);
        label(i?"Fullscreen":"Display",REGULAR,17*k,u+51*k,y,0,0xe3e8ff,255);
    }
}
