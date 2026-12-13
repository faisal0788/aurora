    // Insert inside tint_base(Actor *a), before the legacy m<8 lookup.
    // Distinctive panels remain TEAM so alternate remap colors survive.
    if(a->role==0){
        if(!strcmp(a->name,"APOC"))return 0x505052;
        if(!strcmp(a->name,"HTNK"))return 0x5b5551;
        if(!strcmp(a->name,"SMCV"))return 0x575653;
        if(!strcmp(a->name,"TTNK"))return 0x4f5253;
        if(!strcmp(a->name,"DTRUCK"))return 0x636052;
        if(!strcmp(a->name,"HTK"))return 0x5f5e56;
        if(!strcmp(a->name,"DRON"))return 0x514e4a;
        if(!strcmp(a->name,"V3"))return 0x63635e;
        if(!strcmp(a->name,"HARV")||!strcmp(a->name,"HORV"))return 0x62574c;
    }
