// Skirmish interface. The game owns the dialogs, lists, rules and validation.
// All control queries run on the window thread. Mouse input is routed back
// through the dialog's standard selection and command notifications.
#define WHITE 0xf0f6fa
#define PALE 0xb6c7d1
#define AMBER 0xffc568
typedef struct {int id,item,x,y,w,h,action;} Choice;
enum {COMMAND=1,COMBO,POP,LIST,TOGGLE,ADJUST,SCROLL};
static Choice hotspots[192],popup;
static int spotCount,mxUI,myUI,offsetMap=-1,previousMode=-1,previousMap=-1,navKey=-1;
static float ui;
static int ux,uy;
static char lastMap[96],lastMode[96];
static int titleCoverage,titleLocked;
static int pending,sessionMenu,startedSession,stageReady;
static unsigned transition,menuHandle;
static void uiRect(int x,int y,int w,int h,unsigned c,int a){
    box(ux+lroundf(x*ui),uy+lroundf(y*ui),ceilf(w*ui),ceilf(h*ui),c,a);
}
static void uiText(const char *s,int face,float size,int x,int y,int align,unsigned color){
    label(s,face,lroundf(size*ui),ux+x*ui,uy+y*ui,align,color,255);
}
static int insideUI(int x,int y,int w,int h){return mxUI>=x&&mxUI<x+w&&myUI>=y&&myUI<y+h;}
static int hotspot(int id,int item,int x,int y,int w,int h,int kind){
    if(spotCount>=192)return 0;
    hotspots[spotCount++]=(Choice){id,item,x,y,w,h,kind};
    return insideUI(x,y,w,h)&&(!popup.id||kind==POP);
}
static unsigned control(int id){return hle_dialog_item(menuHandle,id);}
static int shown(unsigned c){return c&&(hle_window_style(c)&0x10000000);}
static int available(unsigned c){return shown(c)&&!(hle_window_style(c)&0x08000000);}
static int query(int id,int msg){
    unsigned c=control(id);return c?(int)hle_send(c,msg,0,0):-1;
}
static void menuString(unsigned c,int item,int combo,char *out){
    (void)combo;auroraItemText(c,item,out);
    // A map pack cannot extend the host string table. Translate only our key.
    if(!strcmp(out,"MISSING:'Breakwater Bay' (2)")||!strcmp(out,"MISSING:'Breakwater Bay'"))
        strcpy(out,"Breakwater Bay (2)");
}
static void selectRow(int id,int n,int combo){
    unsigned c=control(id);
    if(n<0||!available(c))return;
    hle_post_message(c,combo?0x14e:0x186,n,0);
    hle_post_message(menuHandle,0x111,id|0x10000,c);
}
static void lobbyCommand(int id){
    unsigned c=control(id);
    if(!available(c))return;
    // The host can redraw the browser while processing Cancel. Keep
    // the summary independent of the browsed row until Use map.
    if(page==0x6b&&id==1733){
        menuString(control(1363),query(1363,0x188),0,lastMap);
        menuString(control(1771),query(1771,0x188),0,lastMode);
    }
    hle_post_message(menuHandle,0x111,id,c);
    if(id==1559){pending=1;transition=SDL_GetTicks();}
}
static void lobbyReset(int old,int next){
    spotCount=0;popup.id=0;offsetMap=-1;navKey=-1;previousMode=previousMap=-1;
    if(next==0xe2||next==0x100||next==0xbb){
        sessionMenu=1;pending=0;lastMap[0]=lastMode[0]=0;
    }
    if(next==0x6b)titleLocked=titleCoverage>0;
    if(next==0x102){
        if(old!=0x6b){lastMap[0]=lastMode[0]=0;titleCoverage=titleLocked=0;}
        pending=0;sessionMenu=1;
    }
    if((old==0x102||old==0xbc||old==0xbd)&&next==0){pending=1;transition=SDL_GetTicks();}
    if(next==0xffff)startedSession=1;
    if(old==0xffff&&next!=0xffff)stageReady=0;
    if(next==0x6b||next==0x102)menuHandle=top().handle;
}
static int lobbyEvent(const SDL_Event *e,int x,int y){
    if(!ui||menuHandle!=top().handle)return 0;
    if(e->type==SDL_KEYUP||e->type==SDL_KEYDOWN){
        int key=e->key.keysym.scancode;
        if((key>=SDL_SCANCODE_F8&&key<=SDL_SCANCODE_F12)||e->key.keysym.mod&KMOD_ALT)return 0;
        if(e->type==SDL_KEYUP)return 1;
        if(key==SDL_SCANCODE_ESCAPE){if(popup.id)popup.id=0;else lobbyCommand(1472);}
        if(key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_KP_ENTER){
            if(popup.id){if(navKey>=0&&navKey<query(popup.id,0x146))selectRow(popup.id,navKey,1);popup.id=0;}
            else if(!e->key.repeat)lobbyCommand(page==0x102?1559:1733);
        }
        if(key==SDL_SCANCODE_UP||key==SDL_SCANCODE_DOWN){
            int step=key==SDL_SCANCODE_UP?-1:1;
            if(popup.id)navKey=fmaxf(0,fminf(query(popup.id,0x146)-1,navKey+step));
            else if(page==0x6b){
                int n=query(1363,0x188)+step;
                if(n>=0&&n<query(1363,0x18b))selectRow(1363,n,0);
            }
        }
        return 1;
    }
    if(e->type==SDL_MOUSEWHEEL){
        if(popup.id){
            int n=query(popup.id,0x146);
            if(n>0)navKey=fmaxf(0,fminf(n-1,navKey-e->wheel.y));
            return 1;
        }
        if(page==0x6b)offsetMap=fmaxf(0,fminf(query(1363,0x18b)-12,offsetMap-3*e->wheel.y));
        return 1;
    }
    if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP&&e->type!=SDL_MOUSEMOTION)return 0;
    mxUI=(x-ux)/ui;myUI=(y-uy)/ui;
    if(e->type!=SDL_MOUSEBUTTONUP)return 1;
    if(e->button.button==3){if(popup.id)popup.id=0;else lobbyCommand(1472);return 1;}
    if(e->button.button!=SDL_BUTTON_LEFT)return 1;
    for(int i=spotCount-1;i>=0;i--){
        Choice q=hotspots[i];
        if(!insideUI(q.x,q.y,q.w,q.h)||(popup.id&&q.action!=POP))continue;
        unsigned c=control(q.id);
        switch(q.action){
          case COMMAND:lobbyCommand(q.id);break;
          case TOGGLE:
            hle_post_message(c,0x201,1,0x80008);hle_post_message(c,0x202,0,0x80008);break;
          case ADJUST:{
            int next=query(q.id,0x400)+q.item;
            int lo=query(q.id,0x401),hi=query(q.id,0x402);
            if(hi>lo)next=fmaxf(lo,fminf(hi,next));
            if(next>=0){
                hle_post_message(c,0x405,1,next);
                hle_post_message(menuHandle,0x114,8,c);
            }break;}
          case COMBO:popup=q;navKey=query(q.id,0x147);break;
          case POP:selectRow(q.id,q.item,1);popup.id=0;break;
          case LIST:selectRow(q.id,q.item,0);break;
          case SCROLL:offsetMap=fmaxf(0,fminf(query(1363,0x18b)-12,offsetMap+q.item));break;
        }
        return 1;
    }
    popup.id=0;return 1;
}
static void menuButton(int id,const char *name,int y,int primary){
    int ok=available(control(id)),hover=ok&&hotspot(id,0,931,y,289,45,COMMAND);
    unsigned ink=!ok?0x7a8993:primary?0x121920:WHITE;
    unsigned fill=!ok?0x18232c:primary?(hover?0xffda90:AMBER):hover?0x32495c:0x1c3041;
    consolePlate(ux+931*ui,uy+y*ui,289*ui,45*ui,0,fill,primary||hover?AMBER:0x4e6576,AMBER);
    uiRect(931,y,4,45,primary?0xffebbc:AMBER,ok?255:80);
    uiText(name,BOLD,20,948,y+22,0,ink);
    uiText(id==1472?"<":">",MONO,20,1198,y+22,1,ink);
}
static void panelTitle(int x,int y,const char *text){
    uiRect(x,y-8,3,17,AMBER,255);uiText(text,BOLD,19,x+13,y,0,WHITE);
}
static const unsigned colorsUI[]={0x76768c,0xffd14f,0xe65554,0x4b93ec,0x55cc88,0xf89c43,0x67dfea,0xbb7de7,0xf695ce};
static void cellUI(int id,int x,int y,int width,int palette){
    unsigned c=control(id);if(!shown(c))return;
    int ok=available(c),idx=query(id,0x147);
    int hover=ok&&hotspot(id,palette,x,y,width,31,COMBO);
    uiRect(x,y,width,31,hover?0x34536a:0x1b2f3e,ok?244:120);
    if(palette&&idx>0){
        {int was=themeUI;themeUI=0;uiRect(x+12,y+9,width-44,13,colorsUI[idx%9],255);themeUI=was;}
    }else{
        char name[96];menuString(c,idx,1,name);if(!name[0])menuString(c,-1,1,name);
        if(strstr(name,"???"))strcpy(name,width>120?"Random":"–");
        uiText(name,REGULAR,15,x+11,y+15,0,ok?WHITE:PALE);
    }
    if(ok){
        int ex=ux+(x+width-17)*ui,ey=uy+(y+15)*ui;
        segment(ex-4*ui,ey-2*ui,ex,ey+2*ui,1.5*ui,PALE,255);
        segment(ex,ey+2*ui,ex+4*ui,ey-2*ui,1.5*ui,PALE,255);
    }
}
static void comboOptions(void){
    if(!popup.id)return;
    int n=query(popup.id,0x146);if(n<1||n>16){popup.id=0;return;}
    int x=popup.x,y=popup.y+32,w=fmaxf(120,popup.w);
    if(y+28*n>695)y=693-28*n;
    uiRect(x-2,y-2,w+4,n*28+5,0x64889d,253);
    for(int j=0;j<n;j++){
        int hot=hotspot(popup.id,j,x,y+j*28,w,28,POP);
        uiRect(x,y+j*28,w,28,hot?0x436680:j==navKey?0x275572:0x0d1b26,255);
        if(popup.item&&j){int was=themeUI;themeUI=0;uiRect(x+10,y+j*28+8,w-20,12,colorsUI[j%9],255);themeUI=was;}
        else{
            char name[96];menuString(control(popup.id),j,1,name);
            uiText(strstr(name,"???")?"Random":name,REGULAR,15,x+10,y+j*28+14,0,WHITE);
        }
    }
}
static void skirmishPanel(void){
    static int ids[8][5];static unsigned lastRead,lastHandle;
    unsigned now=SDL_GetTicks();
    if(lastHandle!=menuHandle||now-lastRead>330){
        lastRead=now;lastHandle=menuHandle;memset(ids,0,sizeof ids);
        for(int id=1260;id<=1940;id++){
            unsigned h=control(id);if(!shown(h)||strcasecmp(hle_window_class(h),"ComboBox"))continue;
            int l,t,r,b;if(!hle_window_screen_rect(h,&l,&t,&r,&b))continue;
            int row=(t-58+6)/26,col=l<220?0:l<412?1:l<480?2:l<539?3:4;
            if(t>=54&&(unsigned)row<8)ids[row][col]=id;
        }
    }
    int cols[]={94,342,564,675,785},widths[]={237,211,100,99,87};
    const char *heads[]={"COMMANDER","COUNTRY","COLOR","START","TEAM"};
    for(int j=0;j<5;j++)uiText(heads[j],MONO,14,cols[j]+6,132,0,PALE);
    for(int i=0;i<8;i++){
        int y=151+i*36;
        if(i&&!ids[i][0]){
            uiRect(94,y+15,778,1,0x334855,119);
            continue;
        }
        char seat[8];snprintf(seat,sizeof seat,"%02d",i+1);
        uiText(seat,MONO,14,70,y+15,1,i?PALE:AMBER);
        if(!i){uiRect(cols[0],y,widths[0],31,0x1c4152,235);uiText("You",BOLD,16,106,y+15,0,WHITE);}
        for(int j=!i;j<5;j++)if(ids[i][j])cellUI(ids[i][j],cols[j],y,widths[j],j==2);
    }
    uiRect(62,449,806,1,0x547990,110);panelTitle(64,480,"Match settings");
    int idsB[]={1358,1683,1686,1690,1693};
    const char *names[]={"Short game","MCV repacks","Crates","Superweapons","Build near allies"};
    for(int j=0;j<5;j++){
        int x=65+(j/3)*214,y=523+(j%3)*44,id=idsB[j];
        if(!shown(control(id)))continue;
        int on=query(id,0xf0)>0,hot=available(control(id))&&hotspot(id,0,x,y-17,208,34,TOGGLE);
        uiRect(x,y-9,33,18,on?0x69d7c8:0x374b59,255);uiRect(x+(on?18:3),y-6,12,12,on?0x0a2029:0xceccde,255);
        uiText(names[j],REGULAR,16,x+45,y,0,hot?AMBER:WHITE);
    }
    int track[]={1321,1297,1292};const char *labels[]={"Game speed","Starting credits","Unit count"};
    for(int j=0;j<3;j++){
        int id=track[j],y=523+j*44,val=query(id,0x400);char text[22];
        if(!shown(control(id)))continue;
        uiText(labels[j],REGULAR,16,505,y,0,PALE);
        snprintf(text,sizeof text,"%d",val);
        uiText(text,MONO,18,772,y,1,WHITE);
        for(int dir=-1;dir<=1;dir+=2){
            int x=755+dir*73;int hover=available(control(id))&&hotspot(id,dir*(j==1?500:1),x,y-16,35,32,ADJUST);
            uiRect(x,y-15,35,30,hover?0x41627b:0x203646,255);uiText(dir>0?"+":"-",BOLD,21,x+17,y-1,1,WHITE);
        }
    }
    char name[96],mode[96];menuString(control(1448),-1,0,name);menuString(control(1772),-1,0,mode);
    if(name[0])snprintf(lastMap,sizeof lastMap,"%s",name);
    if(mode[0])snprintf(lastMode,sizeof lastMode,"%s",mode);
    menuButton(1559,"Start game",292,1);menuButton(1450,"Customize battle",347,0);
    menuButton(1472,"Back",596,0);
}
static void mapPanel(char *name,char *modeName){
    int mode=query(1771,0x188),current=query(1363,0x188),total=query(1363,0x18b);
    // Resolve featured scenarios through the live list. Mods, language and
    // game type can change both the available names and the order.
    static const char *const beaches[]={"Breakwater Bay","South Pacific","Isle of War","Isle Of Oades"};
    static int rows[4],lastCount;
    if(mode!=previousMode||total!=lastCount||offsetMap<0){
        lastCount=total;
        for(int k=0;k<4;k++)rows[k]=-1;
        for(int i=0;i<total&&i<4096;i++){
            char item[96];menuString(control(1363),i,0,item);
            for(int k=0;k<4;k++){
                size_t n=strlen(beaches[k]);
                if(!strncasecmp(item,beaches[k],n)&&(!item[n]||item[n]=='('||item[n]==' '))rows[k]=i;
            }
        }
    }
    int row=0;
    for(int i=0;i<4;i++)if(rows[i]>=0){
        if(!row)uiText("COASTAL BATTLEFIELDS",MONO,14,935,380,0,AMBER);
        int y=398+row++*37,sel=current==rows[i];
        int hot=hotspot(1363,rows[i],934,y,282,34,LIST);
        uiRect(934,y,282,34,sel?0xffc568:hot?0x34556c:0x1b3042,235);
        uiRect(934,y,4,34,sel?0x1f1535:0x68c4d5,255);
        uiText(beaches[i],sel?BOLD:REGULAR,17,949,y+17,0,sel?0x1f1535:WHITE);
        uiText(sel?"*":">",BOLD,17,1199,y+17,1,sel?0x1f1535:AMBER);
    }
    // Browsing away from the selected row must not replace its name.
    if(mode>=0)menuString(control(1771),mode,0,modeName);
    if(current>=0&&current<total)menuString(control(1363),current,0,name);
    if(mode!=previousMode||current!=previousMap||offsetMap<0){
        previousMode=mode;previousMap=current;
        offsetMap=fmaxf(0,fminf(total-12,current-5));
    }
    panelTitle(65,143,"Game type");panelTitle(372,143,"Battlefield");
    char note[48];snprintf(note,sizeof note,"%d maps",total);uiText(note,MONO,15,859,143,2,PALE);
    for(int k=0;k<2;k++){
        int id=k?1363:1771,n=k?total:query(1771,0x18b);
        int x=k?371:65,w=k?494:278;
        for(int j=0;j<12;j++){
            int index=j+(k?offsetMap:0);if(index>=n)break;
            int y=171+37*j,sel=index==(k?current:mode);
            char item[96];menuString(control(id),index,0,item);
            int hover=hotspot(id,index,x,y,w,34,LIST);
            uiRect(x,y,w,34,sel?0xffc568:hover?0x34556c:0x1b3042,sel||hover?255:180);
            uiText(item,sel?BOLD:REGULAR,16,x+14,y+17,0,sel?0x1f1535:WHITE);
            if(sel)uiText(">",BOLD,17,x+w-22,y+16,1,0x251637);
        }
    }
    if(total>12){
        uiText("Scroll to browse",REGULAR,14,371,639,0,PALE);
        for(int i=0;i<2;i++){
            int x=680+i*94;int hover=hotspot(1363,i?12:-12,x,623,89,30,SCROLL);
            uiRect(x,623,89,30,hover?0x405f77:0x253d4e,255);uiText(i?"Next":"Previous",REGULAR,14,x+44,638,1,WHITE);
        }
    }
    menuButton(1733,"Use map",244,1);
    if(available(control(1411)))menuButton(1411,"Random map",298,0);
    menuButton(1472,"Cancel",596,0);
}
static int mapLettering(const uint8_t *px,int pitch,int bpp){
    // The active map summary lives in two custom owner-drawn labels during
    // initial setup. Retain the actual localized lettering on a clean surface.
    if(bpp!=16||!px)return 0;
    static SDL_Texture *lettering;
    if(!lettering){
        lettering=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,140,57);
        if(!lettering)return 0;
        SDL_SetTextureBlendMode(lettering,SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(lettering,SDL_ScaleModeLinear);
    }
    // Owner-drawn labels can be blank during partial redraws and on
    // returning from Cancel. Keep the complete initial title for this
    // setup session. A confirmed choice has its own map and mode strings.
    // The host reveals the lettering progressively. Never replace a
    // complete title with a partially erased frame from that transition.
    if(!titleLocked){
        unsigned out[140*57];int ink[2]={0};
        for(int y=0;y<57;y++)for(int x=0;x<140;x++){
            unsigned v=((const Uint16*)(px+(y+167)*pitch))[648+x];
            int l=(v>>11),g=(v>>6)&31,b=v&31;
            int a=fminf(255,fmaxf(0,(fminf(l,g)-b-7)*13));
            ink[y>=21]+=a;
            out[y*140+x]=((unsigned)a<<24)|(y<21?0xffc568:0xffffff);
        }
        if(ink[0]>2550&&ink[1]>2550&&ink[0]+ink[1]>titleCoverage&&
           !SDL_UpdateTexture(lettering,NULL,out,140*4))titleCoverage=ink[0]+ink[1];
    }
    if(!titleCoverage)return 0;
    SDL_RenderCopy(renderer,lettering,NULL,&(SDL_Rect){ux+941*ui,uy+158*ui,264*ui,107*ui});return 1;
}
static void lobbyDraw(const uint8_t *px,int w,int h,int pitch,int bpp){
    if(!hle_is_window(menuHandle))return;
    int was=themeUI;themeUI=0;
    spotCount=0;
    atmosphere();box(0,0,sw,sh,0x040e19,134);
    float t=uiEase(SDL_GetTicks()-entered,210);
    consolePlate(ux+41*ui,uy+105*ui,854*ui,560*ui,12*ui,0x0c1721,0x486072,AMBER);
    consolePlate(ux+910*ui,uy+105*ui,331*ui,560*ui,12*ui,0x101e2a,0x486072,AMBER);
    uiRect(43,38,5,43,AMBER,255);
    uiText(page==0x102?"Skirmish":"Customize battle",BOLD,40,64,58,0,WHITE);
    uiText("SINGLE PLAYER    /    SKIRMISH",MONO,15,1239,64,2,AMBER);
    uiRect(43,94,1196*t,1,AMBER,190);
    char preview[96]={0},gameMode[96]={0};
    if(page==0x102)skirmishPanel();else mapPanel(preview,gameMode);
    const char *name=page==0x102?lastMap:preview;
    const char *mode=page==0x102?lastMode:gameMode;
    panelTitle(934,139,"Selected map");
    if(!(page==0x102&&w==800&&h==600&&!lastMap[0]&&mapLettering(px,pitch,bpp))){
        char map[96];snprintf(map,96,"%s",name[0]?name:"Choose battlefield");
        char *suffix=strrchr(map,'(');
        if(suffix&&suffix>map+1&&isdigit((unsigned char)suffix[1])){
            *suffix++=0;char *end=strchr(suffix,')');if(end)*end=0;
        }else suffix=NULL;
        labelFit(279*ui,map,BOLD,23*ui,ux+934*ui,uy+178*ui,0,WHITE,255);
        labelFit(156*ui,mode[0]?mode:"Skirmish",REGULAR,17*ui,ux+934*ui,uy+211*ui,0,PALE,255);
        if(suffix){char cap[40];snprintf(cap,40,"%.12s players",suffix);uiText(cap,MONO,15,1214,211,2,PALE);}
    }
    if(page==0x102){
        uiRect(933,277,282,1,0x496172,180);
        uiText("KEYBOARD",MONO,14,934,444,0,PALE);
        uiText("Enter",MONO,16,934,479,0,AMBER);uiText("Start game",REGULAR,16,1042,479,0,WHITE);
        uiText("Esc",MONO,16,934,511,0,AMBER);uiText("Back",REGULAR,16,1042,511,0,WHITE);
    }else{
        uiRect(932,551,286,1,0x496172,145);
        uiText("Esc   Cancel",MONO,15,935,571,0,PALE);
    }
    comboOptions();
    themeUI=was;
}
static void showCurtain(int loading){
    int was=themeUI;themeUI=0;
    atmosphere();box(0,0,sw,sh,0x061321,85);
    if(mark)SDL_RenderCopy(renderer,mark,NULL,&(SDL_Rect){ux+90*ui,uy+191*ui,562*ui,72*ui});
    uiText("RED ALERT 2    /    AURORA",MONO,19,92,161,0,AMBER);
    consolePlate(ux+90*ui,uy+423*ui,510*ui,146*ui,11*ui,0x09141e,0x476076,AMBER);
    uiText(leaving?"Leaving the battlefield":loading?"Preparing battlefield":"Starting Aurora",BOLD,29,114,461,0,WHITE);
    const char *info=loading&&lastMap[0]?lastMap:loading?"Loading terrain and units":leaving?"Returning to menu":"Initializing display";
    labelFit(456*ui,info,REGULAR,19*ui,ux+114*ui,uy+499*ui,0,PALE,255);
    // Indeterminate activity, never a made-up loading percentage.
    float phase=motion?(SDL_GetTicks()%1800)/1800.f:0;
    for(int i=0;i<33;i++){
        float wave=phase-i/33.f;wave-=floorf(wave);
        uiRect(114+14*i,535,11,5,AMBER,motion?45+210*(1-wave)*(1-wave):190);
    }
    themeUI=was;
}
static void frontEnd(int old){
    ui=fminf(sw/1280.f,sh/720.f);ux=(sw-1280*ui)/2;uy=(sh-720*ui)/2;
    if(old!=page)lobbyReset(old,page);
}
#undef WHITE
#undef PALE
#undef AMBER
