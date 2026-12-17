// A rotated field can expose a selectable object beyond the current sprite
// rectangle. Move the underlying tactical camera on the game frame callback.
// Never send a synthetic order or write the game's map / visibility fields.
typedef struct {
    unsigned player,tac,when;
    int x,y,u,v,z;
} ViewRequest;
static ViewRequest viewRequest;
static unsigned viewMoved,viewObserved;
static SDL_SpinLock viewLock;
static void syncView(unsigned player,unsigned tac){
    SDL_AtomicLock(&viewLock);
    ViewRequest q=viewRequest;
    viewRequest.tac=0;
    SDL_AtomicUnlock(&viewLock);
    if(!q.tac||q.tac!=tac||q.player!=player||SDL_GetTicks()-q.when>240||
       !SDL_AtomicGet(&requested)||referenceView||!enabled||
       abs((int)MEM32(tac+0xd64)-q.x)>32||abs((int)MEM32(tac+0xd68)-q.y)>24)return;
    int beforeX=MEM32(tac+0xd64),beforeY=MEM32(tac+0xd68);
    // The host's view command uses TacticalClass::SetTacticalPosition.
    // Call only this camera operation, preserving the host frame context.
    recomp_func_t position=recomp_lookup_manual(0x006D6070u);
    if(!position)position=recomp_lookup(0x006D6070u);
    if(!position)return;
    RECOMP_REGS_LOCALS
    uint32_t caller=g_cur_func,k=g_flag_k,a=g_flag_a,b=g_flag_b,cf=g_flag_cf;
    double stack[8];memcpy(stack,g_st,sizeof stack);
    int top=g_fp_top;uint16_t cw=g_fpu_cw;
    g_esp=(g_esp-16)&~15u;
    uint32_t point=g_esp;
    MEM32(point)=q.u;MEM32(point+4)=q.v;MEM32(point+8)=q.z;
    PUSH32(g_esp,point);g_ecx=tac;PUSH32(g_esp,0u);
    position();
    RECOMP_REGS_OUT();
    g_cur_func=caller;g_flag_k=k;g_flag_a=a;g_flag_b=b;g_flag_cf=cf;
    g_fp_top=top;g_fpu_cw=cw;memcpy(g_st,stack,sizeof stack);
    if((int)MEM32(tac+0xd64)==beforeX&&(int)MEM32(tac+0xd68)==beforeY)return;
    SDL_AtomicLock(&viewLock);
    viewMoved++;
    SDL_AtomicUnlock(&viewLock);
#ifdef AU_TEST
    fprintf(stderr,"[view-sync] %d %d to %d %d at %d %d\n",q.x,q.y,
        (int)MEM32(tac+0xd64),(int)MEM32(tac+0xd68),q.u,q.v);
#endif
}
