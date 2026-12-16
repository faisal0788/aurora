// Read-only view of the English 1.001 sidebar. The game owns the list,
// build clocks, balance and every command. Only trust factories in its live list.
typedef struct {int pic,design,progress,cost,busy,held,quantity,role;char label[26];} Card;
typedef struct {int side,tab,rows[4],running[4],job[4],held[4],n,valid; Card tiles[75];} Orders;
static Orders queueState,displayed;
static SDL_SpinLock queueLock;
// Slots 0 through 15 have fallback art in the portrait atlas. New
// designs use the original live cameo when their 3D mesh is unavailable.
enum { MESH_CARD = 16 };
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
    {"JUMPJET","Rocketeer",10},
    {"E2","Conscript",MESH_CARD},{"SHK","Tesla trooper",MESH_CARD},
    {"GHOST","SEAL",MESH_CARD},{"YURI","Yuri clone",MESH_CARD},{"IVAN","Crazy Ivan",MESH_CARD},
    {"DESO","Desolator",MESH_CARD},{"CLEG","Chrono",MESH_CARD},{"SPY","Spy",MESH_CARD},{"YURIPR","Yuri Prime",MESH_CARD},
    {"SNIPE","Sniper",MESH_CARD},{"TANY","Tanya",MESH_CARD},{"FLAKT","Flak trooper",MESH_CARD},{"TERROR","Terrorist",MESH_CARD},
    {"INIT","Initiate",MESH_CARD},{"BORIS","Boris",MESH_CARD},{"BRUTE","Brute",MESH_CARD},{"VIRUS","Virus",MESH_CARD},
    {"AMCV","Allied MCV",MESH_CARD},{"SMCV","Soviet MCV",MESH_CARD},{"PCV","Yuri MCV",MESH_CARD},
    {"HARV","War Miner",MESH_CARD},{"CMIN","Chrono Miner",MESH_CARD},{"SMIN","Slave Miner",MESH_CARD},
    {"APOC","Apocalypse",MESH_CARD},{"HTNK","Rhino",MESH_CARD},{"MTNK","Grizzly",MESH_CARD},{"LTNK","Lasher",MESH_CARD},
    {"FV","IFV",MESH_CARD},{"HTK","Flak Track",MESH_CARD},{"DRON","Terror Drone",MESH_CARD},{"MGTK","Mirage",MESH_CARD},
    {"SREF","Prism",MESH_CARD},{"TNKD","Tank destroyer",MESH_CARD},{"TTNK","Tesla Tank",MESH_CARD},{"BFRT","Battle Fort.",MESH_CARD},
    {"TELE","Magnetron",MESH_CARD},{"MIND","Mastermind",MESH_CARD},{"CAOS","Chaos Drone",MESH_CARD},{"YTNK","Gattling",MESH_CARD},
    {"ROBO","Robot Tank",MESH_CARD},{"V3","V3",MESH_CARD},{"DTRUCK","Demo Truck",MESH_CARD},
    {"DEST","Destroyer",MESH_CARD},{"AEGIS","Aegis",MESH_CARD},{"CARRIER","Carrier",MESH_CARD},{"DRED","Dreadnought",MESH_CARD},
    {"SUB","Typhoon",MESH_CARD},{"BSUB","Boomer",MESH_CARD},{"DLPH","Dolphin",MESH_CARD},{"SQD","Giant squid",MESH_CARD},
    {"HYD","Sea Scorpion",MESH_CARD},{"LCRF","Transport",MESH_CARD},{"SAPC","Transport",MESH_CARD},{"YHVR","Transport",MESH_CARD},
    {"ZEP","Kirov",MESH_CARD},{"SCHP","Chopper",MESH_CARD},{"SHAD","Nighthawk",MESH_CARD},{"DISK","Flying Disc",MESH_CARD},
    {"ORCA","Harrier",MESH_CARD},{"BEAG","Black Eagle",MESH_CARD},
    {"GADEPT","Service depot",MESH_CARD},{"NADEPT","Service depot",MESH_CARD},{"YADEPT","Service depot",MESH_CARD},
    {"NALASR","Sentry gun",MESH_CARD},{"NASAM","Patriot",MESH_CARD},{"NAFLAK","Flak cannon",MESH_CARD},
    {"TESLA","Tesla coil",MESH_CARD},{"GAPILL","Pillbox",MESH_CARD},{"ATESLA","Prism tower",MESH_CARD},
    {"GTGCAN","Grand cannon",MESH_CARD},{"YAGGUN","Gattling",MESH_CARD},{"YAPSYT","Psychic tower",MESH_CARD},
    {"NAIRON","Iron Curtain",MESH_CARD},{"GACSPH","Chronosphere",MESH_CARD},{"GAWEAT","Weather",MESH_CARD},
    {"NAMISL","Nuclear silo",MESH_CARD},{"YAGNTC","Mutator",MESH_CARD},{"YAPPET","Dominator",MESH_CARD},
    {"GAGAP","Gap generator",MESH_CARD},{"GAROBO","Robot control",MESH_CARD},{"NABNKR","Bunker",MESH_CARD},
    {"NACLON","Cloning vats",MESH_CARD},{"NAINDP","Industrial",MESH_CARD},{"GAOREP","Purifier",MESH_CARD},
    {"YAGRND","Grinder",MESH_CARD},{"NATBNK","Tank bunker",MESH_CARD},{NULL,NULL,0}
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
        unsigned jobs[75],jobCount=0;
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
                if(progress>54)continue;
                int held=progress<54&&(MEM8(factory+0x5c)||MEM8(factory+0x70));
                if(!q.job[j]||q.held[j]){
                    q.job[j]=1+progress;
                    q.held[j]=held;
                }
                // Keep the motion clock independent from held or ready cards.
                if(!q.running[j]&&progress<54&&!held)q.running[j]=1+progress;
                if(j==q.tab&&j>=2){
                    unsigned k=0;while(k<jobCount&&jobs[k]!=factory)k++;
                    if(k==jobCount)jobs[jobCount++]=factory;
                }
            }
        }
        unsigned ptr=MAP_INSTANCE+0x1544+0xf94*q.tab;
        int top=MEM32(ptr+0x44),n=MEM32(ptr+0x54);
        if((unsigned)n<=75 && top>=0 && top<=n){
            unsigned definitions[75]={0};
            q.valid=1;
            for(int i=top;i<n;i++){
                unsigned item=ptr+0x58+i*52;
                Card *a=&q.tiles[q.n++];a->pic=-1;
                unsigned index=MEM32(item),type=MEM32(item+4);
                // 1.001 building, infantry, vehicle and aircraft type lists.
                // A special power or an unknown cameo keeps its live native art.
                unsigned catalog=type==7?BUILDING_TYPE_ARRAY:type==16?INFANTRY_TYPE_ARRAY:
                                 type==40?UNIT_TYPE_ARRAY:type==3?0xA8B218u:0;
                if(!catalog||index>4000||index>=MEM32(catalog+DVC_COUNT))continue;
                unsigned list=MEM32(catalog+DVC_ITEMS);
                if(!list)continue;
                unsigned def=MEM32(list+4*index);
                if(!def)continue;
                definitions[i-top]=def;
                a->role=type==7?2:type==16?1:type==3?3:0;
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
                        if((unsigned)a->progress>54)a->pic=-1;
                        if(type!=7)a->quantity=1;
                    }
                    break;
                }
            }
            // The factory vector contains waiting type definitions, excluding
            // the item under construction. Compare identities without following
            // queued pointers or exposing any non-local production.
            for(unsigned j=0;j<jobCount;j++){
                unsigned vector=jobs[j]+0x40;
                unsigned entries=MEM32(vector+DVC_ITEMS),count=MEM32(vector+DVC_COUNT);
                if(count>256||count>MEM32(vector+8)||(count&&!entries)){
                    for(int k=0;k<q.n;k++)q.tiles[k].pic=-1;
                    break;
                }
                for(unsigned i=0;i<count;i++){
                    unsigned type=MEM32(entries+4*i);
                    if(!type)continue;
                    for(int k=0;k<q.n;k++)if(definitions[k]==type){
                        q.tiles[k].quantity++;break;
                    }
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
