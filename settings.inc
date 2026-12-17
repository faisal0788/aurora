// The options dialogs use owner-drawn sliders. They answer TBM_GETPOS,
// but both range messages return zero. Keep the game's native step counts
// here and use the same rail geometry for painting and pointer input.
enum { OPTION_SLIDE=20, OPTION_PAGE, OPTION_KEY, OPTION_SCROLL, OPTION_ROWS=8 };
static const char *const detailSteps[]={"Low","High"};
static const char *const difficultySteps[]={"Easy","Normal","Hard"};
static const char *const speedSteps[]={"Slowest","Slower","Slow","Medium","Fast","Faster","Fastest"};
static Choice dragging;
static int recordingKey,dragValue;
static char pendingKey[96];
static int optionCombo(void){return page==0xa3?1223:1773;}
static int optionListId(void){return page==0xa3?1224:1328;}
static int optionFocus,optionPress,comboFirst,listFirst;

static int settingsPage(int p){return p==0xd5||p==0xbbb||p==0xb8||p==0xa3;}
static void settingsReset(void){
    recordingKey=0;pendingKey[0]=0;
    dragging.id=optionFocus=optionPress=comboFirst=listFirst=0;
    popup.id=spotCount=0;
}
static int bounded(int n,int hi){return n<0||hi<0?0:n>hi?hi:n;}
static void settingPanel(int x,int y,int w,int h){
    consolePlate(ux+x*ui,uy+y*ui,w*ui,h*ui,10*ui,0x0c1721,0x486072,0xffc568);
}
static int optionSpot(int id,int item,int x,int y,int w,int h,int kind){
    if(!available(control(id)))return 0;
    int hot=hotspot(id,item,x,y,w,h,kind);
    return hot||(!popup.id&&optionFocus==id);
}
static void settingButton(int id,const char *name,int x,int y,int width,int primary){
    int hot=optionSpot(id,0,x,y,width,46,COMMAND);
    int ok=available(control(id));
    unsigned fill=primary?(hot?0xffdc99:0xffc568):hot?0x34546a:0x1c3041;
    consolePlate(ux+x*ui,uy+y*ui,width*ui,46*ui,0,ok?fill:0x19222c,
                 primary||hot?0xffc568:0x4e6576,0xffc568);
    uiText(name,BOLD,20,x+width/2,y+23,1,!ok?0x728393:primary?0x101923:0xf0f6fa);
}
static void settingSlider(int id,const char *name,int x,int y,int w,int steps,const char *const *names){
    if(!shown(control(id)))return;
    int active=available(control(id));
    int hot=optionSpot(id,steps,x-10,y-20,w+20,40,OPTION_SLIDE)||dragging.id==id;
    int value=bounded(query(id,0x400),steps);
    char percent[16];snprintf(percent,sizeof percent,"%d%%",100*value/steps);
    unsigned ink=active?0xf0f6fa:0x738697,accent=active?0xffc568:0x738697;
    uiText(name,REGULAR,19,x,y-30,0,hot?accent:ink);
    uiText(names?names[value]:percent,BOLD,19,x+w,y-30,2,accent);
    int at=w*value/steps;
    uiRect(x,y-3,w,6,hot?0x4d6d86:0x304657,255);
    uiRect(x,y-3,at,6,accent,255);
    for(int n=0;n<=steps;n++)uiRect(x+n*w/steps-1,y+7,2,4,0x6a8296,195);
    uiRect(x+at-8,y-12,16,24,0x081219,255);
    uiRect(x+at-6,y-10,12,20,hot?accent:ink,255);
}
static void volumeSliders(int x,int y,int w){
    settingSlider(1327,"Music",x,y,w,10,NULL);
    settingSlider(1330,"Sound effects",x,y+78,w,10,NULL);
    settingSlider(1334,"Voice",x,y+156,w,10,NULL);
}
static void settingToggle(int id,const char *name,int x,int y,int w){
    if(!shown(control(id)))return;
    int hot=optionSpot(id,0,x,y-18,w,36,TOGGLE),on=query(id,0xf0)&1;
    uiRect(x,y-9,34,18,on?0x69d7c8:0x374b59,255);
    uiRect(x+(on?19:3),y-6,12,12,on?0x0a2029:0xceccde,255);
    uiText(name,REGULAR,18,x+46,y,0,!available(control(id))?0x738697:hot?0xffc568:0xf0f6fa);
}
static void interfaceOptions(int x,int y){
    panelTitle(x,y,"Interface");
    settingToggle(1538,"Tooltips",x,y+46,190);
    settingToggle(1537,"Target lines",x+222,y+46,219);
    settingToggle(1540,"Show hidden objects",x,y+90,304);
}
static void choiceText(int item,char *name){
    auroraItemText(control(optionCombo()),item,name);
    if(page==0xa3)return;
    // The last component is the legacy framebuffer depth.
    int w,h,bits;
    if(sscanf(name,"%d x %d x %d",&w,&h,&bits)==3&&bits==16)snprintf(name,96,"%d x %d",w,h);
}
static void settingsDropdown(int x,int y,int w){
    int hot=optionSpot(optionCombo(),0,x,y,w,44,COMBO);
    char text[96];choiceText(query(optionCombo(),0x147),text);
    uiRect(x,y,w,44,hot?0x34536a:0x1b2f3e,255);
    uiText(page==0xa3?"Category":"Game resolution",REGULAR,18,x+14,y+22,0,0xcbdce7);
    uiText(text,BOLD,18,x+w-43,y+22,2,0xf0f6fa);
    int cx=ux+(x+w-21)*ui,cy=uy+(y+22)*ui;
    for(int s=-1;s<=1;s+=2)segment(cx+s*6*ui,cy-3*ui,cx,cy+3*ui,2*ui,0xffc568,255);
}
static void optionList(int combo,int x,int y,int w){
    int id=combo?optionCombo():optionListId(),limit=OPTION_ROWS;
    int count=query(id,combo?0x146:0x18b),current=query(id,combo?0x147:0x188);
    int first=combo?comboFirst:listFirst;
    int row=combo?33:page==0xa3?36:38;
    if(combo&&count>0&&count<limit)limit=count;
    int h=limit*row,width=count>limit?w-36:w;
    uiRect(x-2,y-2,w+4,h+4,0x536f84,255);
    uiRect(x,y,w,h,0x07121d,255);
    if(count<=0)uiText("No entries available",REGULAR,17,x+w/2,y+h/2,1,0xb6c7d1);
    for(int i=0;i<limit&&i+first<count;i++){
        int n=i+first,ry=y+row*i;
        int hot=available(control(id))&&hotspot(id,n,x,ry,width,row,combo?POP:LIST);
        int focus=combo?n==navKey:optionFocus==id&&n==current;
        uiRect(x,ry,width,row,hot?0x395972:focus?0x29506c:n==current?0x223746:0x0c1b28,255);
        char text[96];
        if(combo)choiceText(n,text);else auroraItemText(control(id),n,text);
        if(n==current)uiRect(x,ry,4,row,0xffc568,255);
        labelFit((width-23)*ui,text,REGULAR,17*ui,ux+(x+13)*ui,uy+(ry+row/2)*ui,0,n==current?0xffcf81:0xf0f6fa,255);
    }
    if(count<=limit)return;
    int sx=x+w-36;
    for(int s=-1;s<=1;s+=2){
        int sy=y+(s>0?h-36:0);
        int hot=hotspot(id,s,sx,sy,36,36,OPTION_PAGE)&&!combo;
        if(combo)hot=insideUI(sx,sy,36,36);
        uiRect(sx,sy,36,36,hot?0x34536a:0x1b2f3e,255);
        for(int k=-1;k<=1;k+=2)segment(ux+(sx+18+6*k)*ui,uy+(sy+18-3*s)*ui,
                                      ux+(sx+18)*ui,uy+(sy+18+3*s)*ui,2*ui,0xffc568,255);
    }
    int bar=h-72;
    hotspot(id,count,sx,y+36,36,bar,OPTION_SCROLL);
    uiRect(sx+15,y+36+first*bar/count,6,limit*bar/count,0x8daabd,255);
}
extern int auroraVirtualKey(SDL_Scancode sc);
static void captureBinding(const SDL_Keysym *key){
    int vk=auroraVirtualKey(key->scancode);
    if(key->scancode==SDL_SCANCODE_ESCAPE){recordingKey=0;return;}
    if(!vk||(vk>=0xa0&&vk<=0xa5)||(vk>=0x10&&vk<=0x12))return;
    int shift=!!(key->mod&KMOD_SHIFT),ctrl=!!(key->mod&KMOD_CTRL),alt=!!(key->mod&KMOD_ALT);
    int hotkey=vk|(shift<<8)|(ctrl<<9)|(alt<<10);
    unsigned c=control(1229);
    // The host implements HKM_SETHOTKEY and HKM_GETHOTKEY but has no
    // built-in keyboard capture. The game still validates on Assign.
    hle_post_message(c,0x401,hotkey,0);
    hle_post_message(menuHandle,0x111,1229|(0x300<<16),c);
    snprintf(pendingKey,sizeof pendingKey,"%s%s%s%.55s",ctrl?"Ctrl + ":"",alt?"Alt + ":"",
             shift?"Shift + ":"",SDL_GetScancodeName(key->scancode));
    recordingKey=0;
}
static void keyboardSettings(void){
    settingPanel(76,133,550,439);
    panelTitle(110,167,"Commands");
    settingsDropdown(110,194,482);
    optionList(0,110,260,482);
    settingPanel(654,133,550,439);
    panelTitle(688,167,"Key binding");
    int n=query(1224,0x188),valid=n>=0;
    char name[96]="Select a command";
    if(valid)auroraItemText(control(1224),n,name);
    uiText(name,BOLD,21,688,211,0,0xf0f6fa);
    if(valid)dialogLettering(1227,ux+688*ui,uy+235*ui,ui*.79f);
    uiText("Current key",REGULAR,18,688,352,0,0xcbdce7);
    if(valid)dialogLettering(1596,ux+846*ui,uy+339*ui,ui*.78f);
    int hot=valid&&optionSpot(1229,0,688,382,302,46,OPTION_KEY);
    uiRect(688,382,302,46,recordingKey||hot?0x34536a:0x1b2f3e,255);
    int hasKey=query(1229,0x402)>0;
    uiText(recordingKey?"Press a key...":hasKey&&pendingKey[0]?pendingKey:"Set new key",
           BOLD,18,839,405,1,!valid?0x738697:recordingKey?0xffc568:0xf0f6fa);
    if(valid&&hasKey&&!recordingKey)settingButton(1231,"Assign",1004,382,166,1);
    else {uiRect(1004,382,166,46,0x192632,255);uiText("Assign",BOLD,20,1087,405,1,0x728393);}
    if(hasKey){
        uiText("Assigned to",REGULAR,18,688,460,0,0xcbdce7);
        dialogLettering(1595,ux+846*ui,uy+447*ui,ui*.78f);
    }
    dialogLettering(1597,ux+688*ui,uy+493*ui,ui*.78f);
    settingButton(1232,"Reset all keys",76,605,192,0);
}
static void settingsDraw(void){
    unsigned h=top().handle;
    if(!h)return;
    if(menuHandle!=h){settingsReset();menuHandle=h;}
    int was=themeUI;themeUI=0;
    spotCount=0;mxUI=(pointerPX-ux)/ui;myUI=(pointerPY-uy)/ui;
    atmosphere();box(0,0,sw,sh,0x040e19,137);
    uiRect(76,50,5,43,0xffc568,255);
    uiText(page==0xd5?"Options":page==0xbbb?"Game controls":page==0xa3?"Keyboard":"Sound",BOLD,40,96,70,0,0xf0f6fa);
    const char *path=page==0xd5?"MAIN MENU    /    OPTIONS":page==0xa3?"OPTIONS    /    KEYBOARD":"MISSION PAUSED    /    OPTIONS";
    uiText(path,MONO,15,1204,75,2,0xffc568);
    uiRect(76,110,1128,1,0xffc568,190);
    if(page==0xa3)keyboardSettings();
    else if(page==0xd5){
        settingPanel(76,133,550,439);
        panelTitle(110,167,"Display");
        settingSlider(1323,"Visual detail",110,234,482,1,detailSteps);
        settingsDropdown(110,270,482);
        uiRect(110,343,482,1,0x395064,255);
        panelTitle(110,372,"Gameplay");
        settingSlider(1295,"Difficulty",110,439,482,2,difficultySteps);
        settingSlider(1322,"Scroll speed",110,521,482,6,speedSteps);
        settingPanel(654,133,550,439);
        panelTitle(688,167,"Audio");
        volumeSliders(688,234,482);
        uiRect(688,423,482,1,0x395064,255);
        interfaceOptions(688,453);
        settingButton(1486,"Keyboard",76,605,192,0);
        settingButton(1485,"Network",282,605,192,0);
    }else if(page==0xbbb){
        settingPanel(76,133,550,278);
        panelTitle(110,175,"Gameplay");
        settingSlider(1321,"Game speed",110,252,482,6,speedSteps);
        settingSlider(1322,"Scroll speed",110,351,482,6,speedSteps);
        settingPanel(654,133,550,278);
        interfaceOptions(688,175);
        if(shown(control(1323)))settingSlider(1323,"Visual detail",688,351,482,1,detailSteps);
        settingButton(1324,"Keyboard",76,449,192,0);
        settingButton(1325,"Sound",282,449,192,0);
    }else{
        settingPanel(76,133,550,439);
        panelTitle(110,167,"Volume");
        volumeSliders(110,234,482);
        uiRect(110,423,482,1,0x395064,255);
        panelTitle(110,464,"Playback");
        settingToggle(1331,"Shuffle",110,520,205);
        settingToggle(1332,"Repeat",332,520,205);
        settingPanel(654,133,550,439);
        panelTitle(688,167,"Music tracks");
        optionList(0,688,195,482);
        settingButton(1329,"Play",688,514,154,0);
        settingButton(1333,"Stop",856,514,154,0);
    }
    int y=page==0xbbb?449:605;
    settingButton(1670,page==0xd5?"Main menu":"Back",1004,y,200,1);
    if(popup.id)optionList(1,popup.x,popup.y+popup.h+3,popup.w);
    themeUI=was;
}
static void moveSetting(Choice q,int value){
    unsigned c=control(q.id);
    if(!available(c))return;
    value=bounded(value,q.item);
    // Like the skirmish controls, let the game apply, preview and save
    // each change. Never write profile values from the overlay.
    hle_post_message(c,0x405,1,value);
    hle_post_message(menuHandle,0x114,8,c);
}
static void dragSetting(int x){
    if(dragging.action==OPTION_SCROLL){
        int first=lroundf((myUI-dragging.y)*dragging.item/(float)dragging.h)-OPTION_ROWS/2;
        int *offset=popup.id?&comboFirst:&listFirst;
        *offset=bounded(first,dragging.item-OPTION_ROWS);
        return;
    }
    int value=bounded(lroundf((x-dragging.x-10)*dragging.item/(float)(dragging.w-20)),dragging.item);
    if(value!=dragValue)moveSetting(dragging,value);
    dragValue=value;
}
static void scrollOptions(int amount){
    if(popup.id)comboFirst=bounded(comboFirst+amount,query(optionCombo(),0x146)-OPTION_ROWS);
    else listFirst=bounded(listFirst+amount,query(optionListId(),0x18b)-OPTION_ROWS);
}
static void activateSetting(Choice q){
    unsigned c=control(q.id);
    if(!available(c))return;
    switch(q.action){
        case COMMAND:lobbyCommand(q.id);break;
        case TOGGLE:
            hle_post_message(c,0x201,1,0x80008);
            hle_post_message(c,0x202,0,0x80008);break;
        case COMBO:
            popup=q;navKey=query(q.id,0x147);
            comboFirst=bounded(navKey-OPTION_ROWS/2,query(q.id,0x146)-OPTION_ROWS);
            break;
        case OPTION_KEY:recordingKey=1;break;
        case POP:listFirst=0;selectRow(q.id,q.item,1);popup.id=0;break;
        case LIST:selectRow(q.id,q.item,0);break;
        case OPTION_PAGE:scrollOptions(q.item);break;
    }
}
static Choice optionAtPointer(void){
    for(int i=spotCount-1;i>=0;i--){
        Choice q=hotspots[i];
        if(popup.id&&(q.id!=popup.id||q.action==COMBO))continue;
        if(!popup.id&&q.action==POP)continue;
        if(insideUI(q.x,q.y,q.w,q.h))return q;
    }
    return (Choice){0};
}
static int settingsKey(const SDL_Event *e){
    int key=e->key.keysym.scancode;
    if(key==SDL_SCANCODE_F4&&e->key.keysym.mod&KMOD_ALT)return 0;
    if(recordingKey&&!(key>=SDL_SCANCODE_F9&&key<=SDL_SCANCODE_F12)&&!(e->key.keysym.mod&KMOD_GUI)){
        if(e->type==SDL_KEYDOWN&&!e->key.repeat)captureBinding(&e->key.keysym);
        return 1;
    }
    if((key>=SDL_SCANCODE_F8&&key<=SDL_SCANCODE_F12)||e->key.keysym.mod&KMOD_ALT)return 0;
    if(e->type==SDL_KEYUP)return 1;
    int enter=key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_KP_ENTER||key==SDL_SCANCODE_SPACE;
    if((enter||key==SDL_SCANCODE_ESCAPE)&&e->key.repeat)return 1;
    if(key==SDL_SCANCODE_ESCAPE){
        if(popup.id)popup.id=0;else lobbyCommand(1670);
        return 1;
    }
    int step=key==SDL_SCANCODE_LEFT?-1:key==SDL_SCANCODE_RIGHT?1:0;
    int arrow=key==SDL_SCANCODE_UP?-1:key==SDL_SCANCODE_DOWN?1:0;
    int home=key==SDL_SCANCODE_HOME,end=key==SDL_SCANCODE_END;
    if(popup.id||((arrow||home||end)&&optionFocus==optionListId())){
        int combo=!!popup.id,id=combo?optionCombo():optionListId(),n=query(id,combo?0x146:0x18b);
        if(n<=0)return 1;
        if(combo&&enter){listFirst=0;selectRow(id,navKey,1);popup.id=0;return 1;}
        if(arrow||home||end){
            int next=combo?navKey:query(id,0x188);
            next=bounded(home?0:end?n-1:next+arrow,n-1);
            int first=combo?comboFirst:listFirst,size=OPTION_ROWS;
            if(next<first)scrollOptions(next-first);
            else if(next>=first+size)scrollOptions(next-first-size+1);
            if(combo)navKey=next;else selectRow(id,next,0);
        }
        return 1;
    }
    int at=-1;
    for(int i=0;i<spotCount;i++)if(hotspots[i].id==optionFocus){at=i;break;}
    if(key==SDL_SCANCODE_TAB&&spotCount){
        int delta=(e->key.keysym.mod&KMOD_SHIFT)?-1:1;
        if(at<0&&delta<0)at=0;
        for(int i=0;i<spotCount;i++){
            at=(at+delta+spotCount)%spotCount;
            if(hotspots[at].id!=optionFocus&&hotspots[at].action!=POP&&hotspots[at].action!=OPTION_PAGE&&hotspots[at].action!=OPTION_SCROLL)break;
        }
        optionFocus=hotspots[at].id;
    }else if(at>=0){
        Choice q=hotspots[at];
        if(q.action==OPTION_SLIDE&&(step||arrow||home||end))
            moveSetting(q,home?0:end?q.item:query(q.id,0x400)+step-arrow);
        else if(enter&&q.action==LIST){if(page==0xb8)lobbyCommand(1329);else if(query(1224,0x188)>=0)recordingKey=1;}
        else if(enter||(q.action==COMBO&&arrow))activateSetting(q);
    }
    return 1;
}
static int settingsEvent(const SDL_Event *e,int x,int y){
    struct Dialog dialog=top();
    if(!ui||dialog.id!=(unsigned)page||menuHandle!=dialog.handle)return 0;
    if(e->type==SDL_WINDOWEVENT&&e->window.event==SDL_WINDOWEVENT_FOCUS_LOST)
        recordingKey=dragging.id=optionPress=popup.id=0;
    if(e->type==SDL_KEYDOWN||e->type==SDL_KEYUP){
        if(e->type==SDL_KEYDOWN)dragging.id=optionPress=0;
        return settingsKey(e);
    }
    if(e->type==SDL_MOUSEWHEEL){
        Choice q=optionAtPointer();
        int amount=e->wheel.y*(e->wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-1:1);
        if(popup.id||q.action==LIST||q.action==OPTION_PAGE||q.action==OPTION_SCROLL)scrollOptions(-amount);
        else if(q.action==OPTION_SLIDE)moveSetting(q,query(q.id,0x400)+amount);
        return 1;
    }
    if(e->type!=SDL_MOUSEBUTTONDOWN&&e->type!=SDL_MOUSEBUTTONUP&&e->type!=SDL_MOUSEMOTION)return 0;
    mxUI=(x-ux)/ui;myUI=(y-uy)/ui;
    if(e->type==SDL_MOUSEMOTION){
        if(dragging.id)dragSetting(mxUI);
        return 1;
    }
    if(e->button.button==SDL_BUTTON_RIGHT&&e->type==SDL_MOUSEBUTTONUP){
        dragging.id=optionPress=recordingKey=0;
        if(popup.id)popup.id=0;else lobbyCommand(1670);
        return 1;
    }
    if(e->button.button!=SDL_BUTTON_LEFT)return 1;
    Choice q=optionAtPointer();
    if(e->type==SDL_MOUSEBUTTONDOWN){
        recordingKey=0;optionPress=q.id;
        if(!popup.id)optionFocus=q.id;
        if(q.action==OPTION_SLIDE||q.action==OPTION_SCROLL){
            dragging=q;dragValue=-1;dragSetting(mxUI);
        }
    }else{
        if(dragging.id){dragSetting(mxUI);dragging.id=0;}
        else if(q.id&&q.id==optionPress)activateSetting(q);
        else if(popup.id)popup.id=0;
        optionPress=0;
    }
    return 1;
}
