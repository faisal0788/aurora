#pragma once
#include "slots.h"
#include <string.h>
static unsigned artHash(const char *s){
    unsigned h=2166136261u;
    while(*s)h=(h^(unsigned char)*s++)*16777619u;
    return h;
}
static int directSlot(const char *name){
    typedef struct {const char *id;int slot;} Route;
    static const Route routes[]={
#define AU_MESH(id,slot,builder) {#id,slot},
#include "catalog.inc"
#undef AU_MESH
    };
    // The capture and presentation threads build independent, immutable
    // indexes on first access. No renderer state enters the simulation.
    static _Thread_local const Route *index[2048];
    static _Thread_local int ready;
    if(!ready){
        for(unsigned i=0;i<sizeof(routes)/sizeof(routes[0]);i++){
            unsigned n=artHash(routes[i].id)&2047;
            while(index[n])n=(n+1)&2047;
            index[n]=routes+i;
        }
        ready=1;
    }
    unsigned n=artHash(name)&2047;
    while(index[n]){
        if(!strcmp(name,index[n]->id))return index[n]->slot;
        n=(n+1)&2047;
    }
    return -1;
}
static int artSlot(const char *name){
    int n=directSlot(name);
    if(n>=0)return n;
#define AU_ALIAS(id,base) if(!strcmp(name,#id))return directSlot(#base);
#include "civil_aliases.inc"
#undef AU_ALIAS
    return -1;
}
