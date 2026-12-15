// Read-only view of the English 1.001 sidebar. The game owns the list,
// build clocks, balance and every command. Only trust factories in its live list.
typedef struct {int pic,design,progress,cost,busy,held;char label[26];} Card;
typedef struct {int side,tab,rows[4],running[4],n,valid; Card tiles[75];} Orders;
static Orders queueState,displayed;
static SDL_SpinLock queueLock;
static const struct { const char *id,*label; int pic; } cardMap[]={
    {"GAPOWR","Power plant",0},{"NAPOWR","Reactor",12},{"NANRCT","Reactor",0},{"YAPOWR","Bio reactor",13},
    {"GAPILE","Barracks",1},{"NAHAND","Barracks",15},{"YABRCK","Barracks",1},
    {"GAREFN","Refinery",2},{"NAREFN","Refinery",2},{"YAREFN","Refinery",2},
    {"GAWEAP","Factory",3},{"NAWEAP","Factory",15},{"YAWEAP","Factory",3},
    {"GAAIRC","Air command",6},{"AMRADR","Air command",6},{"NARADR","Radar",4},
    {"GASPYSAT","Satellite",4},{"YAPSIS","Sensor",4},{"GATECH","Tech lab",5},
    {"NATECH","Lab",5},{"YATECH","Lab",5},{"GAYARD","Shipyard",7},{"NAYARD","Shipyard",7},{"YAYARD","Shipyard",7},
    {"GAWALL","Wall",14},{"NAWALL","Wall",14},{"GAFWLL","Wall",14},
    {"E1","GI",8},{"GGI","Guardian",8},{"ENGINEER","Engineer",9},
    {"SENGINEER","Engineer",9},{"YENGINEER","Engineer",9},{"DOG","Dog",11},{"ADOG","Dog",11},
    {"JUMPJET","Rocketeer",10},{NULL,NULL,0}
};
// The cameo timer wraps back to zero at completion. Use the production
// timer on the local player's live factory until placement or cancellation.
static int ownedFactory(unsigned obj,unsigned me){
    const unsigned registry=0xA83E30;
    unsigned list=MEM32(registry+DVC_ITEMS),n=MEM32(registry+DVC_COUNT);
    if(!obj||!list||n>4096)return 0;
    for(unsigned j=0;j<n;j++)if(MEM32(list+4*j)==obj)
        return MEM32(obj)==0x7e88d0 && MEM32(obj+0x6c)==me;
    return 0;
}
static void readOrders(unsigned me){
    Orders q={0};
    unsigned ht=MEM32(me+HOUSE_TYPE);
    if(ht)q.side=MEM32(ht+0xbc);
    if(q.side<0||q.side>2)q.side=0;
    q.tab=MEM32(MAP_INSTANCE+0x539c);
    if((unsigned)q.tab<4){
        for(int j=0;j<4;j++){
            unsigned offset=MAP_INSTANCE+0x1544+0xf94*j;
            int n=MEM32(offset+0x54);
            if((unsigned)n>75)continue;
            q.rows[j]=n;
            // Production continues when the player changes sidebar tabs.
            // Read only our own verified factory, never an opponent's queue.
            for(int r=0;r<n;r++){
                unsigned factory=MEM32(offset+0x58+52*r+12);
                if(!factory||!ownedFactory(factory,me))continue;
                unsigned progress=MEM32(factory+0x24);
                if(progress<54&&!MEM8(factory+0x5c)&&!MEM8(factory+0x70)){
                    q.running[j]=1+progress;
                    break;
                }
            }
        }
        unsigned ptr=MAP_INSTANCE+0x1544+0xf94*q.tab;
        int top=MEM32(ptr+0x44),n=MEM32(ptr+0x54);
        if((unsigned)n<=75 && top>=0 && top<=n){
            q.valid=1;
            for(int i=top;i<n;i++){
                unsigned item=ptr+0x58+i*52;
                Card *a=&q.tiles[q.n++];a->pic=-1;
                unsigned index=MEM32(item),type=MEM32(item+4);
                unsigned catalog=type==7?BUILDING_TYPE_ARRAY:q.tab==2?INFANTRY_TYPE_ARRAY:0;
                if(!catalog||index>4000||index>=MEM32(catalog+DVC_COUNT))continue;
                unsigned list=MEM32(catalog+DVC_ITEMS);
                if(!list)continue;
                unsigned def=MEM32(list+4*index);
                if(!def)continue;
                const char *name=(char*)hle_ptr(def+TYPE_ID);
                for(int j=0;cardMap[j].id;j++)if(!strncmp(name,cardMap[j].id,24)){
                    a->pic=cardMap[j].pic;a->design=j;
                    snprintf(a->label,sizeof a->label,"%s",cardMap[j].label);
                    a->cost=MEM32(def+TYPE_COST);
                    unsigned factory=MEM32(item+12);
                    a->busy=factory!=0;
                    if(factory){
                        if(!ownedFactory(factory,me)){a->pic=-1;break;}
                        a->progress=MEM32(factory+0x24);
                        a->held=a->progress<54 && (MEM8(factory+0x5c)||MEM8(factory+0x70));
                        // Keep native queued counts for multi-unit orders.
                        if((unsigned)a->progress>54||type!=7)a->pic=-1;
                    }
                    break;
                }
            }
        }
    }
    SDL_AtomicLock(&queueLock);queueState=q;SDL_AtomicUnlock(&queueLock);
}

#ifdef AU_TEST
int isReady(void){
    SDL_AtomicLock(&queueLock);
    int ready=0;
    for(int i=0;i<queueState.n;i++)
        if(queueState.tiles[i].busy&&queueState.tiles[i].progress==54){ready=1;break;}
    SDL_AtomicUnlock(&queueLock);
    return ready;
}
#endif
