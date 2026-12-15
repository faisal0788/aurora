    // Insert inside tint_base(Actor *a), before the legacy m<8 lookup.
    // Distinctive panels remain TEAM so alternate remap colors survive.
    if(a->role==0){
        if(!strcmp(a->name,"APOC"))return 0x32373d;
        if(!strcmp(a->name,"HTNK"))return 0x91725b;
        if(!strcmp(a->name,"SMCV"))return 0x92705c;
        if(!strcmp(a->name,"TTNK"))return 0x607b93;
        if(!strcmp(a->name,"DTRUCK"))return 0x868069;
        if(!strcmp(a->name,"HTK"))return 0x86735b;
        if(!strcmp(a->name,"DRON"))return 0x6d6771;
        if(!strcmp(a->name,"V3"))return 0x8a8773;
        if(!strcmp(a->name,"HARV")||!strcmp(a->name,"HORV"))return 0xb6814f;
    }
