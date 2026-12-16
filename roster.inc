#pragma once
#include "studio/lookup.h"
// Legacy categories select motion, footprint and fallback art only.
static int in_list(const char *name,const char *list){
    size_t len=strlen(name);
    if(!len)return 0;
    for(const char *s=list;(s=strstr(s,name));s+=len)
        if((s==list || s[-1]==' ') && (!s[len] || s[len]==' '))return 1;
    return 0;
}
#define IS(s) in_list(n,s)
#define HAS(s) strstr(n,s)
static int category(const Actor *a){
    const char *n=a->name;
    if(a->role==0||a->role==3){
        if(IS("MTNK"))return 0;
        if(IS("HTNK"))return 1;
        if(IS("LTNK"))return 2;
        if(IS("APOC"))return 3;
        if(IS("AMCV"))return 4;
        if(IS("SMCV"))return 5;
        if(IS("PCV"))return 6;
        if(IS("BFRT"))return 7;
        if(IS("HARV HORV SMIN SMON"))return 8;
        if(IS("CMIN CMON"))return 9;
        if(IS("HTK SAPC FV"))return 10;
        if(IS("TTNK CAOS YTNK"))return 11;
        if(IS("SREF MIND TELE"))return 12;
        if(IS("TNKD DRON ROBO"))return 13;
        if(IS("BUS TRUCKA TRUCKB WINI PROPA FTRK AMBU DDBX PTRUCK DOLY CBLC"))return 14;
        if(IS("DTRUCK"))return 15;
        if(IS("V3 HOWI"))return 16;
        if(IS("MGTK"))return 17;
        if(IS("CAR PICK CONA COP EUROC LIMO STANG SUVB SUVW TAXI YCAB BCAB JEEP"))return 18;
        if(IS("HIND SHAD SCHP SCHD APACHE"))return IS("SHAD")?21:22;
        if(IS("ZEP"))return 24;
        if(IS("DISK"))return 25;
        if(IS("AEGIS DEST CDEST DRED VLAD CRUISE"))return 26;
        if(IS("CARRIER"))return 27;
        if(IS("LCRF YHVR HYD TUG"))return 28;
        if(IS("SUB BSUB"))return 29;
        if(IS("DLPH SQD"))return 44;
        if(IS("DeathDummy XCOMET YDUM VISC_LRG VISC_SML V3ROCKET DMISL CMISL"))return -1;
        if(IS("PDPLANE CARGOPLANE"))return 23;
        return a->role==3||IS("CIVP")?20:19;
    }
    if(a->role==1){
        if(IS("DOG ADOG YDOG YADOG"))return 43;
        if(IS("COW POLARB CAML DNOA DNOB WWLF"))return 45;
        if(HAS("ENGINEER")||IS("CTECH"))return 32;
        if(IS("SPY PRES SSRV CLNT STLN VLADIMIR EINS"))return 33;
        if(IS("SHK BRUTE DESO"))return 34;
        if(IS("JUMPJET LUNR"))return 35;
        if(IS("E2 FLAKT IVAN CIVAN"))return 31;
        if(IS("GGI PTROOP"))return 39;
        if(IS("GHOST BORIS TANY"))return 40;
        if(IS("YURI YURIPR INIT"))return 36;
        if(IS("SNIPE VIRUS"))return 37;
        if(IS("CLEG"))return 38;
        if(HAS("CIV")||IS("ALL JOSH RMNV SLAV"))return 41;
        return IS("E1")?30:42;
    }
    if(a->role==4)return HAS("TREE")||HAS("TIBTREE")?80+(a->id>>4&1):-1;
    if(IS("GACNST"))return 50;
    if(IS("NACNST"))return 51;
    if(IS("YACNST"))return 52;
    if(IS("GAPOWR"))return 53;
    if(IS("NAPOWR NANRCT"))return 54;
    if(IS("YAPOWR"))return 55;
    if(HAS("WEAP"))return 56;
    if(HAS("REFN")||IS("YAGRND GAOREP"))return 57;
    if(IS("GAPILE NAHAND YABRCK"))return 58;
    if(IS("NARADR NAPSIS YAPSIS GASPYSAT GAGAP AMRADR"))return 59;
    if(IS("GAPILL NABNKR YABRCK YABNKR"))return 60;
    if(IS("TESLA ATESLA YAPSYT"))return 61;
    if(IS("NALASR NASAM NAFLAK GTGCAN YAGGUN"))return 62;
    if(IS("GAWEAT YAPPET"))return 63;
    if(IS("GAAIRC CAAIRP"))return 64;
    if(HAS("TECH")||IS("NACLON YACVLT"))return 65;
    if(IS("GACSPH NAMISL NAIRON YAGNTC"))return 66;
    if(HAS("DEPT"))return 67;
    if(HAS("YARD"))return 68;
    if(HAS("WALL")||IS("GASAND"))return 69;
    if(HAS("GAS0"))return 70;
    if(HAS("BUNK")||IS("CAOUTP"))return 74;
    if(HAS("OILD")||HAS("DERR"))return 75;
    if(HAS("HOSP"))return 76;
    if(HAS("BARN")||HAS("WHSE")||HAS("ARMY"))return 77;
    if(HAS("HSE")||HAS("FARM")||HAS("FRM")||HAS("BHUT"))return 73;
    if(IS("CATIME GADUMY GAGREEN INBLULMP INGRNLMP INREDLMP INGALITE"))return -1;
    if(HAS("LAMP")||HAS("MISC")||HAS("MSC")||HAS("SIGN")||HAS("LIT")||HAS("POL")||HAS("FLAG")||HAS("GARD")||HAS("DUM")||HAS("CRAT")||HAS("BRID")||HAS("TRAN"))return -1;
    if(!strncmp(n,"CA",2)||HAS("CITY"))return 71;
    return 78;
}
#undef HAS
#undef IS
static void routeActor(Actor *a){
    a->model=category(a);
    a->mesh=a->role==4?-1:artSlot(a->name);
    if(a->mesh>=0&&a->model<0){
        if(a->role==2)a->model=71;
        else if(a->role==0||a->role==3)a->model=20;
    }
    if(a->mesh<0)a->mesh=a->model;
}
