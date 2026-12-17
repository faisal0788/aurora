// LAN control coordinates, the focused edit caret and the room list belong
// to the host. Only redraw the chrome. No join or ready messages originate here.
extern int auroraDropdownHeight(unsigned);

static int networkPage(int p){return p==0xbb||p==0xbc||p==0xbd;}
static void networkDraw(SDL_Rect dst){
    struct Dialog dialog=top();
    if(!framePx||frameW!=800||frameH!=600||dialog.id!=(unsigned)page)return;
    formRefresh();
    static SDL_Texture *native;
    if(!native){
        native=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,800,600);
        if(!native)return;
        SDL_SetTextureScaleMode(native,SDL_ScaleModeLinear);
    }
    if(page==0xbb){
        // Keep names, chat, focus and the selected listing pixel-registered.
        // Tint the scarlet lobby map and selection band to match the panels.
        void *pixels;int pitch;
        if(SDL_LockTexture(native,NULL,&pixels,&pitch))return;
        for(int y=0;y<600;y++){
            const uint16_t *in=(const uint16_t*)(framePx+y*framePitch);
            uint16_t *out=(uint16_t*)((uint8_t*)pixels+y*pitch);
            for(int x=0;x<800;x++){
                unsigned c=in[x],red=c>>11;
                if(x<625&&y>=73&&y<550&&!(c&0x07ff))
                    c=((1+red/7)<<11)|((4+red*2/3)<<5)|(3+red/2);
                out[x]=c;
            }
        }
        SDL_UnlockTexture(native);
    }else if(SDL_UpdateTexture(native,NULL,framePx,framePitch))return;
    int was=themeUI;themeUI=0;
    int lobby=page==0xbb;
    float sx=dst.w/800.f,sy=dst.h/600.f;
    const CommandColors p=commandColors[3];
    #define NR(u,v,w,h) (SDL_Rect){dst.x+lroundf((u)*sx),dst.y+lroundf((v)*sy),lroundf((w)*sx),lroundf((h)*sy)}
    #define NATIVE(x,y,w,h) SDL_RenderCopy(renderer,native,&(SDL_Rect){x,y,w,h},&NR(x,y,w,h))
    #define TXT(s,u,v,n,c) label(s,BOLD,n*sy,dst.x+(u)*sx,dst.y+(v)*sy,0,c,255)
    atmosphere();box(0,0,sw,sh,0x06121d,156);
    consolePlate(dst.x,dst.y,630*sx,573*sy,7*sy,p.dark,p.line,p.bright);
    consolePlate(dst.x+637*sx,dst.y,163*sx,583*sy,7*sy,p.base,p.line,p.bright);
    label(lobby?(roomEnabled()?"Online room":"Local network"):page==0xbc?"Host game":"Join game",BOLD,18*sy,dst.x+718*sx,dst.y+18*sy,1,0xf5f7fb,255);
    if(lobby){
        TXT("Your name",14,26,13,p.muted);
        if(roomEnabled()){
            unsigned s=roomStatus();
            char line[72];
            const char *route=(s>>28&3)?"Connecting":!(s&15)?"Waiting for players":
                (s&0xf0)?((s&0xf00)?"Mixed":"Direct"):"Relay";
            if(s&15)snprintf(line,sizeof line,"%u in room   /   %s   %u ms",(s&15)+1,route,s>>12&65535);
            else snprintf(line,sizeof line,"%s",route);
            TXT(line,323,26,12,p.bright);
        }
        TXT("Players",12,61,14,p.bright);TXT("Games",324,61,14,p.bright);
        // Preserve the original listing rows, text inputs and scrollbars,
        // including owner-drawn session names and selection colours.
        NATIVE(574,10,52,28);
    }else{
        const char *head[]={"Players","Country","Colour","Start","Team"};
        const int at[]={73,301,439,500,561};
        for(int i=0;i<5;i++)TXT(head[i],at[i],20,12,p.bright);
        TXT("Game speed",301,263,12,p.muted);
        TXT("Credits",301,290,12,p.muted);TXT("Units",301,319,12,p.muted);
        int hasPreview=0;
        for(int y=43;y<147&&!hasPreview;y+=6){
            const uint16_t *row=(const uint16_t*)(framePx+y*framePitch);
            for(int x=651;x<781;x+=6)if(row[x]){hasPreview=1;break;}
        }
        if(hasPreview){NATIVE(646,38,139,113);}
        else{
            consolePlate(dst.x+646*sx,dst.y+38*sy,139*sx,113*sy,5*sy,p.dark,p.line,p.bright);
            label("No map preview",REGULAR,13*sy,dst.x+716*sx,dst.y+95*sy,1,p.muted,255);
        }
        NATIVE(648,167,140,57);
    }
    SDL_Rect drop={0};
    SDL_Point mouse={pointerPX,pointerPY};
    for(int i=0;i<formCount;i++){
        unsigned c=formItems[i].h;
        if(!shown(c))continue;
        int id=formItems[i].id,l,t,r,b;
        if(!hle_window_screen_rect(c,&l,&t,&r,&b)||l<0||t<0||r>800||b>600||r<=l||b<=t)continue;
        const char *kind=hle_window_class(c);
        int w=r-l,h=b-t;
        SDL_Rect rect=NR(l,t,w,h);
        int on=available(c),hot=on&&SDL_PointInRect(&mouse,&rect);
        if(!strcmp(kind,"ListBox")||!strcmp(kind,"Edit")){
            consolePlate(rect.x-1,rect.y-1,rect.w+2,rect.h+2,0,p.dark,hot?p.bright:p.line,p.bright);
            NATIVE(l,t,w,h);
        }else if(!strcmp(kind,"ComboBox")){
            int height=auroraDropdownHeight(c);
            if(height>h)drop=(SDL_Rect){l,t,w,height>600-t?600-t:height};
            consolePlate(rect.x,rect.y,rect.w,rect.h,0,hot?p.lift:p.base,hot?p.bright:p.line,p.bright);
            char text[96];auroraRawText(c,text);
            if(l>=438&&l<490){
                // The game supplies the actual team swatch and random icon.
                NATIVE(l+2,t+2,w-18,h-4);
            }else{
                if(strstr(text,"???"))strcpy(text,w>80?"Random":"-");
                labelFit((w-19)*sx,text,REGULAR,13*sy,rect.x+5*sx,rect.y+rect.h/2,0,on?0xf1f7fc:p.muted,255);
            }
            if(on)label("v",MONO,11*sy,rect.x+rect.w-8*sx,rect.y+rect.h/2,1,p.bright,255);
        }else if(!strcmp(kind,"Button")&&l>630){
            const char *name=id==1740?"New game":id==1741?"Join game":id==1742?"Observe":
                id==1416?"Start game":id==1439?"Accept":id==1450?"Customize battle":id==1472?"Main menu":"Back";
            char raw[96];auroraRawText(c,raw);
            if(!strcmp(raw,"GUI:Cancel")||!strcmp(raw,"Cancel"))name="Cancel";
            if(!strcmp(raw,"GUI:NotReady")||!strcmp(raw,"Not Ready"))name="Not ready";
            int active=on&&(hot||id==1416||id==1439||id==1740);
            consolePlate(rect.x+4*sx,rect.y+3*sy,rect.w-8*sx,rect.h-6*sy,0,
                         active?p.bright:p.lift,hot?0xffffff:p.line,p.bright);
            label(name,BOLD,15*sy,rect.x+rect.w/2,rect.y+rect.h/2,1,!on?p.muted:active?p.dark:0xf1f5fc,255);
        }else if(!strcmp(kind,"Button")&&!lobby){
            const char *name=id==1000?"MCV repacks":id==1357?"Crates":id==1358?"Short game":
                             id==1690?"Superweapons":id==1693?"Build near allies":NULL;
            if(!name){NATIVE(l,t,w,h);continue;}
            int checked=hle_send(c,0xf0,0,0);
            consolePlate(rect.x,rect.y+3*sy,13*sx,13*sy,0,checked?0x64d9bf:p.lift,hot?p.bright:p.line,p.bright);
            if(checked)label("x",MONO,14*sy,rect.x+7*sx,rect.y+8*sy,1,p.dark,255);
            TXT(name,l+20,t+h/2,12,on?0xeaf5fc:p.muted);
        }else if(strstr(kind,"trackbar")){
            // The LAN sliders have a custom thumb and a 47px numeric
            // readout. Their default window range is unrelated to the
            // game's actual range (even for credits). Preserve the track.
            if(w<=47||l!=403){NATIVE(l,t,w,h);continue;}
            NATIVE(l,t,w-47,h);
            int v=hle_send(c,0x400,0,0);
            char number[16];snprintf(number,sizeof number,"%d",v);
            box(rect.x+rect.w-46*sx,rect.y,46*sx,rect.h,p.base,255);
            labelFit(42*sx,number,MONO,13*sy,rect.x+rect.w-22*sx,
                     rect.y+rect.h/2,1,on?p.bright:p.muted,255);
        }else if(id>=1746&&id<=1761){NATIVE(l,t,w,h);}
    }
    if(drop.h){
        // A native expanded list can extend beyond its control and overlap
        // the chat or rules. Keep those rows under the original pointer.
        NATIVE(drop.x,drop.y,drop.w,drop.h);
    }
    themeUI=was;
    #undef NR
    #undef NATIVE
    #undef TXT
}
