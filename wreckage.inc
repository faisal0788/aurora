// Cosmetic debris shares the land depth buffer. The game owns collision,
// visibility and construction. No shard has a selection or command ID.
static void fragmentBox(AttachmentView view,WorldPoint p,float yaw,float pitch,
                        float length,float width,float height,unsigned pigment){
    float c=cosf(yaw),s=sinf(yaw),u=cosf(pitch),v=sinf(pitch);
    WorldPoint corners[8];
    for(int i=0;i<8;i++){
        float x=(i&1?1:-1)*length,y=(i&2?1:-1)*width,z=(i&4?1:-1)*height;
        float dx=x*u-z*v;
        corners[i]=(WorldPoint){p.x+c*dx-s*y,p.y+s*dx+c*y,p.z+x*v+z*u};
    }
    static const unsigned char faces[6][4]={
        {4,5,7,6},{0,2,3,1},{1,3,7,5},{0,4,6,2},{0,1,5,4},{2,6,7,3}
    };
    float along=.54f*c-.69f*s,across=-.54f*s-.69f*c;
    float up=.49f*u-along*v,front=along*u+.49f*v;
    float light[]={up,-up,front,-front,-across,across};
    for(int i=0;i<6;i++){
        attachTint(pigment,.47f+.69f*fmaxf(0,light[i]));
        for(int j=0;j<4;j++)attachVertex(view,corners[faces[i][j]]);
    }
}
static int debrisFloor(WorldPoint p){
    LandCell cell=atXY(p.x,p.y);
    return cell.exists&&cell.visibility==255&&!cell.span&&cell.material!=2&&fabsf(cellZ(cell)-p.z)<RISE*.8f;
}
static void scatterWreckage(AttachmentView view){
    if(!motion||!ruinHead)return;
    for(int i=0;i<RUIN_LIMIT;i++){
        Ruin *r=ruins+i;
        Actor *a=&r->actor;
        int structure=a->role==2;
        unsigned age=frameStamp-r->born,life=structure?32000:14000;
        if(!r->born||age>=life||age<90)continue;
        WorldPoint root={a->sx-camW*.5f,a->sy*2-camH+1.7320508f*a->elevation,a->elevation};
        WorldPoint screen=project3(root);
        float margin=150*mag;
        if(screen.x< -margin||screen.x>camW+168+margin||screen.y< -margin||screen.y>camH+32+margin||!debrisFloor(root))continue;
        // A replacement on the same site clears the rubble permanently.
        for(int j=0;j<live_count;j++){
            const Actor *newSite=live+j;
            if(!newSite->submitted||newSite->role!=2||newSite->id==a->id)continue;
            WorldPoint at=actorPos(newSite);
            float x=at.x-root.x,y=at.y-root.y;
            if(x*x+y*y<29*29&&fabsf(at.z-root.z)<RISE){r->born=0;break;}
        }
        if(!r->born)continue;
        unsigned seed=(unsigned)a->id*2654435761u;
        float span=structure?limit(32*a->scale,22,53):15;
        float sink=limit((age+2400.f-life)/2400.f,0,1)*span;
        glBegin(GL_QUADS);
        if(!structure){
            // A sunken chassis, one side buckled, with exposed running gear.
            float c=cosf(a->a),s=sinf(a->a);
            WorldPoint b=root;b.z+=1.8f-sink;
            fragmentBox(view,b,a->a,-.11f,9,5,2,0x484345);
            for(int side=-1;side<=1;side+=2){
                WorldPoint rail={b.x-s*side*6,b.y+c*side*6,b.z-.6f};
                fragmentBox(view,rail,a->a,.09f*side,8,1.4f,1.7f,0x302f30);
            }
            b.z+=2.2f;
            fragmentBox(view,b,a->a+.33f,.26f,5,4,1.1f,0x65564c);
        }
        for(int j=0;j<(structure?26:9);j++){
            float angle=j*2.399963f+sampleSeed(&seed)*.7f;
            float range=span*(.14f+.98f*sampleSeed(&seed));
            float size=span*(.06f+.13f*sampleSeed(&seed));
            float yaw=sampleSeed(&seed)*6.283185f,tilt=sampleSeed(&seed)-.5f;
            float duration=390+sampleSeed(&seed)*720;
            float t=age/duration,u=fminf(t,1),bounce=limit((t-1)*3,0,1);
            float rise=span*(.6f+sampleSeed(&seed))*(4*u*(1-u)+.4f*bounce*(1-bounce));
            WorldPoint b={root.x+range*cosf(angle)*u,root.y+range*sinf(angle)*u,root.z};
            if(!debrisFloor(b))continue;
            b.z+=size*.32f+rise-sink;
            int beam=structure&&j%5==0;
            unsigned color=beam?0x604639:j%3==0?0x99836d:j%3==1?0x514c48:0x716358;
            fragmentBox(view,b,yaw+4*(1-u),tilt+5*(1-u),size*(beam?2:1),
                        size*(beam?.19f:.69f),size*.35f,color);
        }
        glEnd();
#ifdef AU_TEST
        if(!r->reported){
            fprintf(stderr,"[wreckage] %x role %d at %.2f %.2f %.2f\n",a->id,a->role,root.x,root.y,root.z);
            r->reported=1;
        }
#endif
    }
}
