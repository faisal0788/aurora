// Skirmish interface. The game owns the dialogs, lists, rules and validation.
// All control queries run on the window thread. Mouse input is routed back
// through the dialog's standard selection and command notifications.
#define WHITE 0xf4f3ff
#define PALE 0xbbb9d6
#define VIOLET 0xd0b6ff
typedef struct {int id,item,x,y,w,h,action;} Choice;
enum {COMMAND=1,COMBO,POP,LIST,TOGGLE,ADJUST,SCROLL};
static Choice hotspots[192],popup;
static int spotCount,mxUI,myUI,offsetMap=-1,previousMode=-1,previousMap=-1,navKey=-1;
static float ui;
static int ux,uy;
static char lastMap[96],lastMode[96];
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
    hle_post_message(menuHandle,0x111,id,c);
    if(id==1472&&page==0x6b)lastMap[0]=lastMode[0]=0;
    if(id==1559){pending=1;transition=SDL_GetTicks();}
}
static void lobbyReset(int old,int next){
    spotCount=0;popup.id=0;offsetMap=-1;navKey=-1;previousMode=previousMap=-1;
    if(next==0xe2||next==0x100){sessionMenu=1;pending=0;}
    if(next==0x102){if(old!=0x6b)lastMap[0]=lastMode[0]=0;pending=0;sessionMenu=1;}
    if(old==0x102&&next==0){pending=1;transition=SDL_GetTicks();}
    if(next==0xffff)startedSession=1;
    if(old==0xffff&&next!=0xffff)stageReady=0;
    if(next==0x6b||next==0x102)menuHandle=top().handle;
}
static int lobbyEvent(const SDL_Event *e,int x,int y){
    if(!ui||menuHandle!=top().handle)return 0;
    if(e->type==SDL_KEYUP||e->type==SDL_KEYDOWN){
        int key=e->key.keysym.scancode;
        if(key>=SDL_SCANCODE_F8&&key<=SDL_SCANCODE_F12)return 0;
        if(e->type==SDL_KEYUP)return 1;
        if(key==SDL_SCANCODE_ESCAPE){if(popup.id)popup.id=0;else lobbyCommand(1472);}
        if(key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_KP_ENTER){
            if(popup.id){if(navKey>=0)selectRow(popup.id,navKey,1);popup.id=0;}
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
        if(page==0x6b)offsetMap=fmaxf(0,fminf(query(1363,0x18b)-12,offsetMap-3*e->wheel.y));
        return 1;
    }
    if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP&&e->type!=SDL_MOUSEMOTION)return 0;
    mxUI=(x-ux)/ui;myUI=(y-uy)/ui;
    if(e->type!=SDL_MOUSEBUTTONUP)return 1;
    if(e->button.button==3){if(popup.id)popup.id=0;else lobbyCommand(1472);return 1;}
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
    if(plateButton){
        int was=themeUI;themeUI=0;
        plate(plateButton,ux+931*ui,uy+y*ui,289*ui,45*ui,11*ui,hover?0xffffff:primary?0xd8d8d8:0xa8a8a8,ok?255:130);
        if(primary||hover){
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
            uiRect(935,y+4,281,37,primary?0x5a1808:0x2a1c08,hover?190:120);
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
            uiRect(937,y+38,277,2,0xffb43c,hover?255:150);
        }
        char caps[64];int n=0;
        for(const char *c=name;*c&&n<63;c++)caps[n++]=toupper((unsigned char)*c);
        caps[n]=0;
        uiText(caps,BOLD,20,966,y+22,0,!ok?0x77705f:primary||hover?0xffe9b0:0xd8d2c0);
        if(ok)uiText("›",BOLD,27,1195,y+20,1,0xffcf7a);
        themeUI=was;
        return;
    }
    uiRect(931,y,289,45,primary?(hover?0xe6d7ff:0xceafff):(hover?0x453863:0x27283e),ok?255:130);
    uiText(name,BOLD,18,950,y+22,0,!ok?0x817f9c:primary?0x201435:WHITE);
    if(ok)uiText("›",BOLD,27,1195,y+20,1,primary?0x251439:VIOLET);
}
static void panelTitle(int x,int y,const char *text){
    uiRect(x,y-8,3,17,VIOLET,255);uiText(text,BOLD,19,x+13,y,0,WHITE);
}
static const unsigned colorsUI[]={0x76768c,0xffd14f,0xe65554,0x4b93ec,0x55cc88,0xf89c43,0x67dfea,0xbb7de7,0xf695ce};
static void cellUI(int id,int x,int y,int width,int palette){
    unsigned c=control(id);if(!shown(c))return;
    int ok=available(c),idx=query(id,0x147);
    int hover=ok&&hotspot(id,palette,x,y,width,31,COMBO);
    uiRect(x,y,width,31,hover?0x4d3e70:0x24273d,ok?244:120);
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
    uiRect(x-2,y-2,w+4,n*28+5,0xa18bcd,253);
    for(int j=0;j<n;j++){
        int hot=hotspot(popup.id,j,x,y+j*28,w,28,POP);
        uiRect(x,y+j*28,w,28,hot?0x66508b:j==navKey?0x413864:0x141529,255);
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
        if(i&&!ids[i][0])continue;
        char seat[8];snprintf(seat,sizeof seat,"%02d",i+1);
        uiText(seat,MONO,14,70,y+15,1,i?PALE:VIOLET);
        if(!i){uiRect(cols[0],y,widths[0],31,0x39314f,235);uiText("You",BOLD,16,106,y+15,0,WHITE);}
        for(int j=!i;j<5;j++)if(ids[i][j])cellUI(ids[i][j],cols[j],y,widths[j],j==2);
    }
    uiRect(62,449,806,1,0x9583bc,110);panelTitle(64,480,"Match settings");
    int idsB[]={1358,1683,1686,1690,1693};
    const char *names[]={"Short game","MCV repacks","Crates","Superweapons","Build near allies"};
    for(int j=0;j<5;j++){
        int x=65+(j/3)*214,y=523+(j%3)*44,id=idsB[j];
        if(!shown(control(id)))continue;
        int on=query(id,0xf0)>0,hot=available(control(id))&&hotspot(id,0,x,y-17,208,34,TOGGLE);
        uiRect(x,y-9,33,18,on?0xbc9cf6:0x444563,255);uiRect(x+(on?18:3),y-6,12,12,on?0x251c38:0xceccde,255);
        uiText(names[j],REGULAR,16,x+45,y,0,hot?VIOLET:WHITE);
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
            uiRect(x,y-15,35,30,hover?0x584276:0x30334b,255);uiText(dir>0?"+":"-",BOLD,21,x+17,y-1,1,WHITE);
        }
    }
    char name[96],mode[96];menuString(control(1448),-1,0,name);menuString(control(1772),-1,0,mode);
    if(name[0])snprintf(lastMap,sizeof lastMap,"%s",name);
    if(mode[0])snprintf(lastMode,sizeof lastMode,"%s",mode);
    menuButton(1559,"Start game",292,1);menuButton(1450,"Customize battle",347,0);
    menuButton(1472,"Back",596,0);
}
static void mapPanel(void){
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
        if(!row)uiText("COASTAL BATTLEFIELDS",MONO,14,935,380,0,VIOLET);
        int y=398+row++*37,sel=current==rows[i];
        int hot=hotspot(1363,rows[i],934,y,282,34,LIST);
        uiRect(934,y,282,34,sel?0xceb3ff:hot?0x483b65:0x23243b,235);
        uiRect(934,y,4,34,sel?0x1f1535:0x68c4d5,255);
        uiText(beaches[i],sel?BOLD:REGULAR,17,949,y+17,0,sel?0x1f1535:WHITE);
        uiText(sel?"*":">",BOLD,17,1199,y+17,1,sel?0x1f1535:VIOLET);
    }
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
            if(sel)snprintf(k?lastMap:lastMode,96,"%s",item);
            int hover=hotspot(id,index,x,y,w,34,LIST);
            uiRect(x,y,w,34,sel?0xceb3ff:hover?0x483b65:0x23243b,sel||hover?255:180);
            uiText(item,sel?BOLD:REGULAR,16,x+14,y+17,0,sel?0x1f1535:WHITE);
            if(sel)uiText(">",BOLD,17,x+w-22,y+16,1,0x251637);
        }
    }
    if(total>12){
        uiText("Scroll to browse",REGULAR,14,371,639,0,PALE);
        for(int i=0;i<2;i++){
            int x=680+i*94;int hover=hotspot(1363,i?12:-12,x,623,89,30,SCROLL);
            uiRect(x,623,89,30,hover?0x523b73:0x313048,255);uiText(i?"Next":"Previous",REGULAR,14,x+44,638,1,WHITE);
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
    unsigned out[140*57];int ink=0;
    for(int y=0;y<57;y++)for(int x=0;x<140;x++){
        unsigned v=((const Uint16*)(px+(y+167)*pitch))[648+x];
        int l=(v>>11),g=(v>>6)&31,b=v&31;
        int a=fminf(255,fmaxf(0,(fminf(l,g)-b-7)*13));
        if(a>90)ink++;
        out[y*140+x]=((unsigned)a<<24)|(y<21?0xcebcf7:0xffffff);
    }
    if(ink<15)return 0;
    SDL_UpdateTexture(lettering,NULL,out,140*4);
    SDL_RenderCopy(renderer,lettering,NULL,&(SDL_Rect){ux+941*ui,uy+158*ui,264*ui,107*ui});return 1;
}
static void lobbyDraw(const uint8_t *px,int w,int h,int pitch,int bpp){
    if(!hle_is_window(menuHandle))return;
    spotCount=0;
    atmosphere();box(0,0,sw,sh,0x060713,115);
    if(platePanel){
        int was=themeUI;themeUI=0;
        plate(platePanel,ux+29*ui,uy+93*ui,878*ui,584*ui,60*ui,0xffffff,246);
        plate(platePanel,ux+898*ui,uy+93*ui,355*ui,584*ui,60*ui,0xffffff,246);
        themeUI=was;
    }else{
    uiRect(41,105,854,560,0x0e1021,240);
    uiRect(910,105,331,560,0x0e1021,228);
    uiRect(41,105,854,2,0xbe99f3,193);
    }
    uiText(page==0x102?"Skirmish":"Customize battle",BOLD,41,43,59,0,WHITE);
    uiText("SINGLE PLAYER    /    SKIRMISH",MONO,15,1239,64,2,VIOLET);
    if(page==0x102)skirmishPanel();else mapPanel();
    uiText("SELECTED MAP",MONO,14,934,140,0,VIOLET);
    if(page==0x102&&w==800&&h==600&&!lastMap[0]&&mapLettering(px,pitch,bpp)){}
    else{
    char map[96];snprintf(map,96,"%s",lastMap[0]?lastMap:"Choose battlefield");
    char *suffix=strrchr(map,'(');if(suffix&&suffix<=map+1)suffix=NULL;
    if(suffix){*suffix++=0;char *end=strchr(suffix,')');if(end)*end=0;}
    uiText(map,BOLD,strlen(map)>23?17:21,934,177,0,WHITE);
    uiText(lastMode[0]?lastMode:"Skirmish",REGULAR,16,934,211,0,PALE);
    if(suffix&&suffix>map+2){char cap[40];snprintf(cap,40,"%.12s players",suffix);uiText(cap,MONO,15,1214,211,2,PALE);}
    }
    uiRect(932,551,286,1,0x7e729f,115);
    uiText("Esc   Back",MONO,15,935,571,0,PALE);
    comboOptions();
}
static void showCurtain(int loading){
    atmosphere();box(0,0,sw,sh,0x080719,79);
    if(mark)SDL_RenderCopy(renderer,mark,NULL,&(SDL_Rect){ux+90*ui,uy+191*ui,562*ui,72*ui});
    uiText("RED ALERT 2",MONO,20,92,166,0,VIOLET);
    uiText(leaving?"Leaving the battlefield":loading?"Preparing battlefield":"Starting Aurora",BOLD,28,93,473,0,WHITE);
    if(loading&&lastMap[0])uiText(lastMap,REGULAR,18,94,515,0,PALE);
    uiRect(95,561,430,3,0x454258,255);
    float t=motion?(.5f-.5f*cosf(SDL_GetTicks()*.0037f)):.5f;
    uiRect(95+332*t,561,98,3,VIOLET,255);
}
static void frontEnd(int old){
    ui=fminf(sw/1280.f,sh/720.f);ux=(sw-1280*ui)/2;uy=(sh-720*ui)/2;
    if(old!=page)lobbyReset(old,page);
}
#undef WHITE
#undef PALE
#undef VIOLET
