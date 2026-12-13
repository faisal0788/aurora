// Position feedback and health overlays share the camera's actual projection.
static int validSite;
static int pickHover(SDL_Rect dst,float k){
    if(mouseUI.n||!flight||k<=0)return -1;
    Hit h=readPick((pointerX-dst.x+.5f)/k,(pointerY-dst.y+.5f)/k);
    return h.kind==MODEL_HIT&&live[h.index].role!=4?h.index:-1;
}
#ifdef AU_TEST
// Hover until every cell of the original foundation has legal ink.
// Only an ordinary pointer event can issue the actual construction order.
int testPlace(int w,int h,int startEast){
    static const int step[][2]={{141,21},{-205,21},{-180,6},{-190,-24},{0,108},
        {-35,116},{0,-138},{-48,-124},{165,-54},{-150,-69},{150,82},{-200,53},
        {-65,130},{64,-118},{-86,-130},{92,108},{116,-99},{76,132}};
    static int next,x,y;
    static unsigned sent;
    unsigned now=SDL_GetTicks();
    if(!mouseUI.n)return 0;
    if(next&&now-sent<265)return 0;
    SDL_Event ev={0};
    if(next&&validSite){
        ev.type=SDL_MOUSEBUTTONDOWN;ev.button.button=1;ev.button.x=x;ev.button.y=y;
        SDL_PushEvent(&ev);ev.type=SDL_MOUSEBUTTONUP;SDL_PushEvent(&ev);
        fprintf(stderr,"[placement] %d cells at %d %d\n",mouseUI.n,x,y);
        next=0;
        return 1;
    }
    int count=sizeof step/sizeof *step;
    if(next>=count)return -1;
    for(int j=0;j<live_count;j++){
        Actor *a=live+j;
        if(a->role!=2||a->model<50||a->model>52)continue;
        WorldPoint point=actorPos(a);
        point.z+=7*a->vertical;
        WorldPoint center=project3(point);
        int offset=(next+!startEast)%count;
        x=lroundf((center.x+step[offset][0])*w/(camW+168));
        y=lroundf((center.y+step[offset][1])*h/(camH+32));
        ev.type=SDL_MOUSEMOTION;ev.motion.x=x;ev.motion.y=y;
        SDL_PushEvent(&ev);
        sent=now;next++;
        return 0;
    }
    return -1;
}
#endif
// Hidden ground has no elevation in our map snapshot. The host still
// paints a blocked footprint there. Recover its screen height from that
// overlay only. No hidden terrain or game objects are consulted.
static int blockedHeight(int x0,int y0,const uint8_t *px,int pitch){
    int left=camW,right=0,top=camH+512,bottom=-512,total=0;
    for(int j=0;j<mouseUI.n;j++){
        int x=x0+mouseUI.cells[j][0],y=y0+mouseUI.cells[j][1];
        int sx=(x-y)*30+camW/2-sceneX,sy=(x+y+1)*15+camH/2-sceneY;
        left=fminf(left,sx-30);right=fmaxf(right,sx+30);
        top=fminf(top,sy-15);bottom=fmaxf(bottom,sy+15);
        total+=sy;
    }
    int count=0,sum=0;
    for(int y=fmaxf(0,top-315);y<=bottom&&y<camH;y++){
        const uint16_t *row=(const uint16_t*)(px+y*pitch);
        for(int x=fmaxf(0,left);x<=right&&x<camW;x+=3){
            if(row[x]==(29u<<11)||row[x]==(49u<<5)){count++;sum+=y;}
        }
    }
    if(count<mouseUI.n*180)return 0;
    return (int)limit(lroundf((total/(float)mouseUI.n-sum/(float)count)/15.f),0,21);
}
static void gridTile(SDL_Rect dst,float k,int x,int y,unsigned c,int hiddenLevel){
    static const int u[]={0,1,1,0},v[]={0,0,1,1};
    SDL_Vertex vert[4];LandCell d=cellAt(x,y);
    if(!d.visibility)d.level=hiddenLevel;
    for(int j=0;j<4;j++){
        SoilVertex p=corner(x+u[j],y+v[j],d);
        WorldPoint q=project3((WorldPoint){p.x,p.y,p.z+d.span*4*RISE+.32f});
        vert[j]=(SDL_Vertex){{dst.x+k*q.x,dst.y+k*q.y},{c>>16,(c>>8)&255,c&255,255}, {0,0}};
    }
    SDL_RenderGeometry(renderer,NULL,vert,4,(int[]){0,1,2,2,3,0},6);
}
static void foundation(SDL_Rect dst,float k,const uint8_t *px,int pitch){
    if(!mouseUI.n)return;
    int x0=mouseUI.cx+mouseUI.dx,y0=mouseUI.cy+mouseUI.dy;
    if((unsigned)x0>=512||(unsigned)y0>=512)return;
    validSite=!!mouseUI.nearby;
    unsigned red[120]={0};int hiddenLevel=-1;
    for(int j=0;j<mouseUI.n;j++){
        int x=x0+mouseUI.cells[j][0],y=y0+mouseUI.cells[j][1];
        LandCell d=cellAt(x,y);
        if(!d.visibility&&hiddenLevel<0)hiddenLevel=blockedHeight(x0,y0,px,pitch);
        int sx=(x-y)*30+camW/2-sceneX,sy=(x+y+1)*15+camH/2-sceneY-(d.level+4*d.span)*15;
        // Count the actual RGB565 foundation ink in the interior of the
        // native diamond. Ignore red paint, health bars and the cursor.
        // A clipped or unrecognised tile cannot confirm a legal placement.
        int blocked=0,legal=0;
        for(int v=-11;v<=11;v+=2){
            int radius=24-2*abs(v);
            if((unsigned)(sy+v)>=(unsigned)camH)continue;
            const uint16_t *line=(const uint16_t*)(px+(sy+v)*pitch);
            for(int u=-radius;u<=radius;u+=2){
                if((unsigned)(sx+u)>=(unsigned)camW)continue;
                uint16_t pixel=line[sx+u];
                blocked+=pixel==(29u<<11);
                legal+=pixel==(49u<<5);
            }
        }
        red[j]=blocked>=legal||legal<6;
        if(red[j])validSite=0;
    }
#ifdef AU_TEST
    static int previousX,previousY,previousValid;
    if(previousX!=x0||previousY!=y0||previousValid!=validSite){
        previousX=x0;previousY=y0;previousValid=validSite;
        fprintf(stderr,"[foundation] %d %d cells %d valid %d\n",x0,y0,mouseUI.n,validSite);
    }
#endif
    for(int j=0;j<mouseUI.n;j++){
        int x=x0+mouseUI.cells[j][0],y=y0+mouseUI.cells[j][1];
        gridTile(dst,k,x,y,red[j]?0xee0000:0x00c600,hiddenLevel);
    }
    // A single-cell piece (a wall) can be laid as a line to a nearby section:
    // the game marks those cells too, so follow its marks outward.
    if(mouseUI.n==1){
        static const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
        for(int way=0;way<4;way++)for(int i=1;i<=10;i++){
            int x=x0+dx[way]*i,y=y0+dy[way]*i;
            LandCell d=cellAt(x,y);
            int sx=(x-y)*30+camW/2-sceneX,sy=(x+y+1)*15+camH/2-sceneY-(d.level+4*d.span)*15;
            int blocked=0,legal=0;
            for(int v=-11;v<=11;v+=2){
                int radius=24-2*abs(v);
                if((unsigned)(sy+v)>=(unsigned)camH)continue;
                const uint16_t *line=(const uint16_t*)(px+(sy+v)*pitch);
                for(int u=-radius;u<=radius;u+=2){
                    if((unsigned)(sx+u)>=(unsigned)camW)continue;
                    uint16_t pixel=line[sx+u];
                    blocked+=pixel==(29u<<11);
                    legal+=pixel==(49u<<5);
                }
            }
            if(blocked<6&&legal<6)break;
            gridTile(dst,k,x,y,blocked>=legal?0xee0000:0x00c600,hiddenLevel);
        }
    }
}
// A native tooltip has a black backing and a one-pixel frame in the
// house UI color. Read only a bounded box adjacent to the native hotspot.
// Native text, localization, clipping and delay all come from this frame.
static void pointerTip(const Stamp *cursor,float x,float y,float k,const uint8_t *px,int pitch){
    int cx=cursor->x,cy=cursor->y;
    if(cx<0||cx>=camW||cy<0||cy>=camH)return;
    for(int b=cy+34;b<=cy+38;b++){
        if(b>=camH)break;
        const uint16_t *line=(const uint16_t*)(px+b*pitch);
        for(int left=cx;left>=0&&left>=cx-350;left--){
            unsigned frame=line[left];
            if(!frame||frame==0xffff||frame==(29<<11)||frame==(49<<5)||line[left+1]!=frame)continue;
            int right=left+1;
            while(right+1<camW&&line[right+1]==frame&&right-left<400)right++;
            if(right-left<10||right<cx)continue;
            int top=b-20,hits=0;
            for(int t=top;t<b;t++){
                const uint16_t *row=(const uint16_t*)(px+t*pitch);
                hits+=(row[left]==frame)+(row[right]==frame);
            }
            if(hits<26)continue;
            int dark=0;
            const uint16_t *inset=(const uint16_t*)(px+(b-2)*pitch);
            for(int u=left+1;u<right;u++)dark+=!inset[u];
            if(dark<(right-left)/2)continue;
            static SDL_Texture *tool;
            if(!tool){
                tool=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,401,21);
                if(!tool)return;
                SDL_SetTextureScaleMode(tool,SDL_ScaleModeNearest);
            }
            SDL_Rect from={0,0,right-left+1,21};
            if(SDL_UpdateTexture(tool,&from,px+top*pitch+2*left,pitch)<0)return;
            SDL_FRect to={x+k*(left-cx),y+k*(top-cy),k*from.w,k*from.h};
            SDL_RenderCopyF(renderer,tool,&from,&to);
#ifdef AU_TEST
            static unsigned last;
            if(tick-last>10){last=tick;fprintf(stderr,"[tip] %d,%d width %d\n",left,top,from.w);}
#endif
            return;
        }
    }
}
static void commandPointer(SDL_Rect dst,float k,const uint8_t *px,int pitch){
    int mode=mouseUI.cursor;
    int field=pointerX<dst.x+camW*k&&pointerY<dst.y+camH*k;
    float x=pointerX,y=pointerY,s=limit(k,1,2.1f);
    if(!field)return;
    Stamp cursor;
    if(pointerStamp(&cursor,px,pitch,camW,camH)){
        // The native pointer uses integer logical pixels. Keep tooltips
        // pixel-registered when the window scale is fractional.
        float tx=dst.x+cursor.x*k,ty=dst.y+cursor.y*k;
        float allowance=(mag==1&&yaw==0&&tilt==30&&!perspective&&!shiftX&&!shiftY)?6*k:k;
        if(fabsf(tx-x)<allowance&&fabsf(ty-y)<allowance){x=tx;y=ty;}
        pointerTip(&cursor,x,y,k,px,pitch);
        paintStamp(&cursor,x,y,k);
        return;
    }
    int hoverIndex=pickHover(dst,k);
    Actor *actor=hoverIndex>=0?live+hoverIndex:NULL;
    int attack=mode==20||mode==21;
    int deny=mode==19||mode==26||mode==28||mode==32||mode==35;
    int expand=mode==27||mode==23,enter=mode==25;
    int building=actor&&actor->role==2;
    unsigned col=attack?0xff664c:deny?0xff8667:0x77f6d0;
    if(mouseUI.n)col=validSite?0x74ffbe:0xff745f;
    const char *tip=NULL;
    #define stroke(a,b,c,d) do {segment(x+s*(a),y+s*(b),x+s*(c),y+s*(d),3.6f*s,0x05111c,250);segment(x+s*(a),y+s*(b),x+s*(c),y+s*(d),1.7f*s,col,255);}while(0)
    if(pan){
        stroke(-8,0,8,0);stroke(0,-8,0,8);
        for(int d=-1;d<=1;d+=2){stroke(8*d,0,5*d,3);stroke(8*d,0,5*d,-3);}
    }else if(mouseUI.n){
        stroke(0,-7,0,7);stroke(-7,0,7,0);
    }else if(attack||deny){
        int n=28;
        for(int i=0;i<n;i++){
            float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;
            stroke(9*cosf(a),9*sinf(a),9*cosf(b),9*sinf(b));
        }
        if(deny)stroke(-6,-6,6,6);
        else for(int d=-1;d<=1;d+=2){stroke(13*d,0,5*d,0);stroke(0,13*d,0,5*d);}
        tip=deny?"Unavailable":"Attack";
    }else if(mode==33||mode==34||mouseUI.repair){
        stroke(-7,0,7,0);stroke(0,-7,0,7);tip="Repair";
    }else if(mode==30||mode==31||mouseUI.sell){
        col=0xffd484;stroke(0,-9,0,9);stroke(-5,-6,5,-6);stroke(-5,-6,-5,0);stroke(-5,0,5,0);stroke(5,0,5,6);stroke(-5,6,5,6);tip="Sell";
    }else if(expand||enter||building||actor||mode==17){
        col=building?0x98dfff:col;
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
            stroke(i*9,j*9,i*4,j*9);stroke(i*9,j*9,i*9,j*4);
        }
        if(expand||enter){stroke(0,-6,0,4);stroke(0,4,-4,0);stroke(0,4,4,0);tip=expand?"Deploy":"Enter";}
        else if(building){stroke(-5,-1,0,-5);stroke(0,-5,5,-1);stroke(-4,0,-4,4);stroke(4,0,4,4);}
    }else if(mode==18){
        for(int d=-1;d<=1;d+=2){stroke(-10*d,0,0,6*d);stroke(10*d,0,0,6*d);}
        stroke(0,-7,0,2);stroke(-4,-2,0,2);stroke(4,-2,0,2);
    }else{
        col=0xf1f7fc;stroke(0,0,2,13);stroke(0,0,10,8);stroke(10,8,5,8);stroke(5,8,2,13);stroke(5,8,9,15);
    }
    #undef stroke
    if(tip){
        int w=(strlen(tip)*6+12)*s;box(x+13*s,y+10*s,w,17*s,0x07101c,228);
        label(tip,BOLD,10*s,x+19*s,y+18*s,0,col,255);
    }
}

// Selection markings sit on the horizontal plane above the building.
// Native y deltas are half a world unit at 30 degrees. Recover that
// plane before applying the camera so the bar follows its footprint.
static void buildingAdornments(Stamp *tag,const Actor *a,SDL_Rect dst,float k,
                               const uint8_t *px,int pitch){
    int l=0,r=0,t=0;
    for(int i=0;i<tag->n;i++){
        Ink p=tag->ink[i];
        if(p.dx<l)l=p.dx;
        if(p.dx>r)r=p.dx;
        if(p.dy<t)t=p.dy;
    }
    if(r-l<36){
        WorldPoint q=project3(actorPos(a));
        paintStamp(tag,dst.x+k*(q.x+mag*(tag->x-a->x)),dst.y+k*(q.y+mag*(tag->y-a->y)),k*mag);
        return;
    }
    int top=t-2;
    // The back bracket is a separate, earlier draw in the game. Include
    // only its visible white strokes from the displayed surface.
    int mid=(l+r)/2;
    for(int j=top-4;j<top+20;j++){
        int y=tag->y+j;
        if((unsigned)y>=(unsigned)camH)continue;
        const uint16_t *line=(const uint16_t*)(px+y*pitch);
        for(int i=mid-32;i<=mid+32;i++){
            int x=tag->x+i;
            if((unsigned)x>=(unsigned)camW||line[x]!=0xffff||tag->n>=MAX_INK)continue;
            if(abs(j-top-abs(i-mid)/2)<=4||abs(i-mid)<=1)
                tag->ink[tag->n++]=(Ink){i,j,line[x]};
        }
    }
    WorldPoint center=actorPos(a);
    if(fabsf(yaw)<.001f&&fabsf(tilt-30)<.001f&&!perspective){
        WorldPoint q=project3(center);
        paintStamp(tag,dst.x+k*(q.x+mag*(tag->x-a->x)),dst.y+k*(q.y+mag*(tag->y-a->y)),k*mag);
        return;
    }
    // Project a nearest-filtered transparent plane instead of scattering
    // individual pixels, which leaves gaps at non-integer magnification.
    static uint16_t colors[300*300];
    static uint8_t alpha[300*300];
    static uint32_t bits[300*300];
    static SDL_Texture *texture;
    if(!texture){
        texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,300,300);
        if(!texture)return;
        SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(texture,SDL_ScaleModeNearest);
    }
    memset(alpha,0,sizeof alpha);
    int minX=300,minY=300,maxX=0,maxY=0;
    for(int i=0;i<tag->n;i++){
        int x=tag->ink[i].dx+150,y=tag->ink[i].dy+192;
        if((unsigned)x>=300||(unsigned)y>=300)continue;
        colors[y*300+x]=tag->ink[i].rgb;alpha[y*300+x]=1;
        if(x<minX)minX=x;
        if(y<minY)minY=y;
        if(x>=maxX)maxX=x+1;
        if(y>=maxY)maxY=y+1;
    }
    if(maxY<=minY||maxX<=minX)return;
    for(int y=minY;y<maxY;y++)for(int x=minX;x<maxX;x++){
        int i=y*300+x;unsigned c=colors[i];
        bits[i]=alpha[i]?0xff000000u|((c>>11)*255/31)<<16|(((c>>5)&63)*255/63)<<8|(c&31)*255/31:0;
    }
    SDL_Rect sub={minX,minY,maxX-minX,maxY-minY};
    if(SDL_UpdateTexture(texture,&sub,bits+minY*300+minX,300*4))return;
    float plane=tag->y-a->y+top+(r-l)*.25f;
    SDL_Vertex v[4];
    for(int i=0;i<4;i++){
        int u=(i==0||i==3)?minX:maxX,b=i<2?minY:maxY;
        WorldPoint q=project3((WorldPoint){center.x+tag->x-a->x+u-150,
            center.y+2*(tag->y-a->y+b-192-plane),center.z-plane/.8660254f});
        v[i]=(SDL_Vertex){{dst.x+k*q.x,dst.y+k*q.y},{255,255,255,255},{u/300.f,b/300.f}};
    }
    SDL_RenderGeometry(renderer,texture,v,4,(int[]){0,1,2,2,3,0},6);
}
