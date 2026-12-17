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
// Two jagged rings around a broken concrete slab or a split trunk.
// Four vertices per face keep these in the existing attachment draw.
static void brokenCore(AttachmentView view,WorldPoint p,float yaw,float length,
                       float width,float height,unsigned pigment,unsigned seed,int wood){
    WorldPoint base[8],rim[8];
    float c=cosf(yaw),s=sinf(yaw);
    for(int j=0;j<8;j++){
        float angle=j*.78539816f;
        float x=cosf(angle)*length*(.68f+.43f*sampleSeed(&seed));
        float y=sinf(angle)*width*(.68f+.43f*sampleSeed(&seed));
        float h=height*(.62f+.81f*sampleSeed(&seed));
        float inset=wood?.85f:.52f+.49f*sampleSeed(&seed);
        float dx=c*x-s*y,dy=s*x+c*y;
        base[j]=(WorldPoint){p.x+dx,p.y+dy,p.z-height};
        rim[j]=(WorldPoint){p.x+dx*inset,p.y+dy*inset,p.z+h};
    }
    WorldPoint centre=p;centre.z+=height*.96f;
    for(int j=0;j<8;j++){
        int k=(j+1)&7;
        float facing=.52f+.48f*cosf(yaw+j*.78539816f+1.28f);
        attachTint(pigment,.44f+.45f*facing);
        attachVertex(view,base[j]);attachVertex(view,base[k]);
        attachVertex(view,rim[k]);attachVertex(view,rim[j]);
        attachTint(wood?0xb99160:pigment,.72f+.38f*sampleSeed(&seed));
        attachVertex(view,rim[j]);attachVertex(view,rim[k]);
        attachVertex(view,centre);attachVertex(view,centre);
        attachTint(pigment,.32f);
        attachVertex(view,base[k]);attachVertex(view,base[j]);
        attachVertex(view,p);attachVertex(view,p);
    }
}
static int debrisFloor(WorldPoint p){
    LandCell cell=atXY(p.x,p.y);
    return cell.exists&&cell.visibility==255&&!cell.span&&cell.material!=2&&fabsf(cellZ(cell)-p.z)<RISE*.8f;
}
// A chipped, sunlit lip surrounds a dark bowl. Pairs of sloping faces
// sit in the colour pass and leave the real terrain and depth picks alone.
static void impactRim(AttachmentView view,WorldPoint root,float span,unsigned seed){
    WorldPoint rim[3][18];
    unsigned char safe[18];
    float angle=(seed&31)*.20f;
    for(int j=0;j<18;j++){
        float a=j*.34906585f+angle;
        float r=span*(.74f+.24f*sampleSeed(&seed)),h=span*(.036f+.061f*sampleSeed(&seed));
        for(int side=0;side<3;side++){
            float radius=r*(side==0?.71f:side==1?1:1.29f);
            rim[side][j]=(WorldPoint){root.x+radius*cosf(a),root.y+radius*sinf(a)*.87f,
                                     root.z+(side==1?h:side?-.21f:.14f)};
        }
        safe[j]=debrisFloor(rim[1][j])&&debrisFloor(rim[2][j]);
    }
    for(int j=0;j<18;j++){
        int k=(j+1)%18;
        if(!safe[j]||!safe[k])continue;
        float facing=.5f+.5f*cosf(j*.34906585f+angle+.91f);
        for(int side=0;side<2;side++){
            attachTint(side?0x846448:0x3d322c,side?.58f+.54f*facing:.68f+.39f*(1-facing));
            attachVertex(view,rim[side][j]);attachVertex(view,rim[side][k]);
            attachVertex(view,rim[side+1][k]);attachVertex(view,rim[side+1][j]);
        }
    }
}
static void scatterWreckage(AttachmentView view){
    if(!motion||!ruinHead)return;
    for(int i=0;i<RUIN_LIMIT;i++){
        Ruin *r=ruins+i;
        Actor *a=&r->actor;
        int structure=a->role==2;
        int tree=a->role==4;
        unsigned age=frameStamp-r->born;
        if(!r->born||age<(tree?840u:90u))continue;
        WorldPoint root={a->sx-camW*.5f,a->sy*2-camH+1.7320508f*a->elevation,a->elevation};
        WorldPoint screen=project3(root);
        float margin=150*mag;
        if(screen.x< -margin||screen.x>camW+168+margin||screen.y< -margin||screen.y>camH+32+margin||!debrisFloor(root))continue;
        unsigned seed=(unsigned)a->id*2654435761u;
        float span=structure?limit(32*a->scale,22,53):15;
        float sink=.034f*span*limit(age/35000.f,0,1);
        glBegin(GL_QUADS);
        if(quality&&!tree&&age>260)impactRim(view,root,span,seed);
        if(tree){
            float yaw=(seed&255)*.02454f;
            WorldPoint stump=root;stump.z+=2.61f-sink;
            brokenCore(view,stump,yaw,2.61f,2.27f,3.47f,0x564331,seed,1);
            for(int n=0;n<4;n++){
                float angle=yaw+1.571f*n;
                WorldPoint chip={root.x+1.86f*cosf(angle),root.y+1.86f*sinf(angle),root.z+4.92f-sink};
                fragmentBox(view,chip,angle,.87f+.19f*n,1.49f,.26f,.13f,0xb99a6b);
            }
            for(int j=0;j<5;j++){
                float dir=yaw+j*2.4f+.91f*sampleSeed(&seed);
                WorldPoint limb={root.x+8*cosf(dir),root.y+8*sinf(dir),root.z};
                if(!debrisFloor(limb))continue;
                limb.z+=.49f-sink;
                fragmentBox(view,limb,dir+.38f,.062f,j?2+3*sampleSeed(&seed):6,.51f,.48f,0x75512e);
                limb.z+=.45f;
                fragmentBox(view,limb,dir-.52f,.10f,2.38f,.23f,.27f,0x674734);
                if(j%2)brokenCore(view,limb,dir,2.67f,1.45f,.73f,0x56612b,seed,0);
            }
            glEnd();
            continue;
        }
        if(structure&&age>560){
            float angle=.78539816f;
            for(int j=0;j<4;j++,angle+=1.5707963f){
                WorldPoint at={root.x+span*.57f*cosf(angle),root.y+span*.57f*sinf(angle),root.z};
                if(!debrisFloor(at))continue;
                at.z+=.39f-sink;
                fragmentBox(view,at,angle,0,span*.11f,span*.56f,1.02f,0x534d48);
                at.z+=1.89f;
                fragmentBox(view,at,angle+1.62f,j%2?-.37f:.13f,span*.35f,.89f,.94f,0x302b27);
            }
        }else if(!structure){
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
        int pieces=structure?26:9;
        if(!quality||margin<110)pieces/=2;
        for(int j=0;j<pieces;j++){
            float angle=j*2.399963f+sampleSeed(&seed)*.7f;
            // Follow the turret/hull heading or the failing corner.
            // Vary the throw, keeping the same direction throughout a bounce.
            float axis=structure?(.785398f+3.14159f+((a->id>>4)&31)*.20258f):a->a-.785398f;
            float range=span*(.14f+.98f*sampleSeed(&seed))*(1+.38f*cosf(angle-axis));
            float size=span*(.06f+.13f*sampleSeed(&seed));
            float yaw=sampleSeed(&seed)*6.283185f,tilt=sampleSeed(&seed)-.5f;
            // Sections break loose in waves. A common gravity sets the
            // flight time from the peak. Heavy pieces make shorter hops.
            float timing=sampleSeed(&seed);
            float weight=limit(size/(.19f*span),0.f,1.f);
            float delay=(structure?220.f:72.f)*timing*timing;
            float peak=span*(.51f+.86f*sampleSeed(&seed))*(1.f-.36f*weight);
            float duration=sqrtf(8.f*peak/360.f)*1000.f;
            float t=fmaxf(0.f,age-delay)/duration,u=fminf(t,1);
            float restitution=.34f-.13f*weight;
            float bounce=limit((t-1.f)/restitution,0,1);
            float settle=limit((t-1.f-restitution)/(.42f*restitution),0,1);
            float spin=1-u-.14f*bounce-.034f*settle;
            float second=peak*restitution*restitution;
            float rise=4.f*(peak*u*(1-u)+second*bounce*(1-bounce)
                         +.1764f*second*settle*(1-settle));
            range*=1+.114f*bounce+.033f*settle;
            WorldPoint b={root.x+range*cosf(angle)*u,root.y+range*sinf(angle)*u,root.z};
            if(!debrisFloor(b))continue;
            b.z+=size*.32f+rise-sink;
            int beam=structure&&j%5==0;
            unsigned color=beam?0x604639:j%3==0?0x99836d:j%3==1?0x514c48:0x716358;
            if(quality&&!beam&&j%3!=1)
                brokenCore(view,b,yaw+4*spin,size,size*.87f,size*.54f,color,seed,0);
            else fragmentBox(view,b,yaw+4*spin,tilt+5*spin,size*(beam?2:1),
                             size*(beam?.19f:.69f),size*.35f,color);
            if(beam&&quality){
                b.z+=.32f*size;
                fragmentBox(view,b,yaw+4*spin,tilt+5*spin,size*2,size*.31f,size*.046f,0x91654b);
            }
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
