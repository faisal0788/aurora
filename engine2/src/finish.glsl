    // Late material response after team paint, damage, distance filtering
    // and rig-specific decals. Keep highlights above white for the HDR pass.
    // Powered coil bands travel up the emitter in model space. The beacon
    // on a monument only responds to an actual firing cycle.
    if(operation.y<.5 && drive.w>.98 && integrity>.15){
        if(modelSlot==314. && (m==10.||m==116.)){
            float pulse=.5+.5*cos(.26*L.z-clockTime*3.7+variation*6.28);
            c+=vec3(.064,.33,.43)*pulse*pulse*smoothstep(8.,19.,L.z);
        }
        if(modelSlot==363. && m==126.)
            c+=vec3(.29,.55,.82)*(1.-smoothstep(.0,.4,action.y))*smoothstep(35.,43.,L.z);
    }
    if(skyField.w>.5){
        float face=smoothstep(-.20,.88,dot(n,sun));
        float grit=(patch-.5)*.67+(mottling-.5)*.33;
        float detail=1.-smoothstep(.43,1.38,pixelSpan);
        bool lamp=m==13.||m==19.||(site&&(m==15.||m==122.||m==124.||m==128.));
        bool energy=site&&m>=150.&&m<=152.;
        bool mineral=site&&(m==37.||m==33.||m==117.||m==46.);
        vec3 sunTint=vec3(1.0,.887,.667);
        vec3 steelTint=vec3(.68,.817,1.);
        float lit=face*shade;
        if(energy||lamp){
            float watts=site?1.-operation.y:1.;
            c*=1.+watts*(energy?.33:.41)*smoothstep(.38,1.,max(c.r,max(c.g,c.b)));
        }else{
            // A cooler sky fills shaded faces. Directional light makes
            // curved plates readable without washing out team patches.
            c*=mix(vec3(.84,.902,1.003),vec3(1.19,1.106,.995),lit);
            if(kind>=80.){
                c*=vec3(.96,1.01,.91)*(.94+.08*shade);
            }else if(mineral){
                c*=.963+grit*.20+detail*.077*(grain-.5);
            }else if(glass){
                // A clear hard outer surface over the tinted pane.
                float skyBand=smoothstep(-.28,.46,refl.z);
                float fresnel=.09+.91*pow(1.-clamp(NoV,0.,1.),4.);
                vec3 env=mix(vec3(.24,.183,.115),vec3(.43,.722,1.),skyBand);
                c=mix(c,env,.41*fresnel+.13*skyBand);
                c+=sunTint*shade*(.62*pow(NoH,68.)+.85*pow(NoH,190.))*(.55+.45*detail);
            }else if(tyre){
                // Rubber absorbs most of the sun. Only the sidewall rim
                // gets a broad, low-energy highlight.
                c=c*vec3(.76,.78,.82)+steelTint*(.021+.052*grazing)*shade;
            }else if(!human&&(plateMetal||clad||marked||m==116.||m==120.||m==154.)){
                bool bare=plateMetal&&!marked;
                float micro=clamp(rough+.22*grit,.22,.9);
                float facing=clamp(NoH,0.,1.);
                float spot=pow(facing,mix(134.,19.,micro));
                float sheen=pow(facing,12.);
                float sunGlint=(bare?.42:marked?.105:.175)*(.51+.49*detail);
                c+=sunTint*shade*sunGlint*(.72*spot+.24*sheen);
                float belt=1.-smoothstep(.018,.095+micro*.28,abs(refl.z-.09+grit*.13));
                c+=steelTint*(.46+.54*shade)*(.18+.82*grazing)*belt*(bare?.35:.13);
                if(bare)c*=.928+.23*grit+.041*detail*(grain-.5);
                // Exposed primer at chipped edges, salt tracks on hulls
                // and rust streaks below roof fittings. Follow the bind
                // coordinates through recoil, banking and site collapse.
                if(detail>0. && (hull||structure)){
                    float wear=clamp(edge*.51+(bare?.22:0.)+.66*(1.-integrity),0.,1.);
                    float speck=smoothstep(.71,.93,.47*mottling+.53*grain+.18*wear);
                    float exposed=detail*wear*speck*(marked?.42:.81);
                    vec3 primer=mix(vec3(.264,.128,.059),vec3(.692,.676,.566),grain);
                    c=mix(c,primer*(.59+.56*lit),exposed);
                    float run=noise3(L*vec3(1.17,1.07,.066)+variation*7.);
                    float low=1.-smoothstep(2.,site?21.:8.,L.z+3.*grit);
                    float stain=smoothstep(.64,.89,run)*low*(1.-abs(n.z));
                    vec3 film=kind>=26.&&kind<30.?vec3(.61,.741,.72):vec3(.297,.167,.083);
                    c=mix(c,film*(.68+.41*lit),detail*stain*(marked?.16:.39));
                }
            }
        }
        // A dielectric top layer over the existing rough metallic BRDF. Keep
        // the clear film separate from the colored substrate (team paint).
        // Surface coordinates stay attached to the part as its joints move.
        if(skyField.w>1.5 && kind<80. && !lamp && !energy){
            float chip=clamp(1.-integrity,0.,1.);
            float edgeWear=clamp(.36*edge+.61*chip,0.,1.);
            float facing=clamp(NoV,0.,1.);
            float incidence=1.-clamp(dot(H,v),0.,1.);
            float fres=.04+.96*incidence*incidence*incidence*incidence*incidence;
            float worldHeight=max(0.,fieldPoint.z);
            float grime=(1.-smoothstep(.01,site?.42:.17,worldHeight))*clamp(.40+.67*mottling+.32*grit,0.,1.);
            vec3 energyRGB=max(vec3(.0001),c*c);
            if(glass){
                // A warm deck below the horizon and a cloud bank above.
                float streak=smoothstep(.49,.59,abs(refl.z)+.13*refl.x);
                vec3 deck=mix(vec3(.065,.117,.134),vec3(.10,.45,.82),smoothstep(-.14,.25,refl.z));
                float stripe=1.-smoothstep(.0,.125,abs(.13+.19*refl.x-refl.z));
                deck+=vec3(.55,.71,.92)*(stripe+.20*streak);
                energyRGB=mix(energyRGB*.76,deck,.16+.50*grazing);
            }else if(tyre){
                energyRGB*=vec3(.77,.81,.91);
                energyRGB+=vec3(.055,.034,.015)*grime*(.44+grit);
            }else if(plateMetal||clad||marked||m==116.||m==120.||m==154.){
                vec2 finishXY=L.xy+L.z*vec2(.29,1.49);
                float grainBand=surfaceNoise(vec3(finishXY*vec2(.18,2.4),variation*5.));
                float score=detail*smoothstep(.76,.94,grainBand+.14*grit)*smoothstep(.16,.62,mottling);
                float roughFilm=clamp(.19+.39*rough+.12*grit+.23*chip+.14*grime+.16*score,.23,.84);
                // Broaden glints whose footprint is too small to resolve.
                float aFilm=max(roughFilm*roughFilm,.105+.17*smoothstep(.16,1.0,pixelSpan));
                float aSq=aFilm*aFilm;
                float denom=1.+(aSq-1.)*NoH*NoH;
                float filmD=aSq/(3.14159*denom*denom);
                float smith=1./max(.15,4.*mix(facing,1.,.12)*mix(NoL,1.,.12));
                float varnish=marked?.85:clad?.61:.34;
                float strength=varnish*(1.-.56*edgeWear)*(1.-.48*grime);
                float glimmer=fres*filmD*smith*NoL*shade*strength;
                vec3 undercoat=mix(vec3(.28,.241,.181),vec3(.68,.74,.79),grainBand);
                energyRGB=mix(energyRGB,undercoat*(.13+.46*lit),score*(.15+.48*edgeWear));
                energyRGB*=1.-fres*strength;
                energyRGB+=sunTint*min(glimmer,1.25)*.81;
                energyRGB+=steelTint*(.006+.058*grazing)*strength*(.55+.45*shade);
                if(marked) energyRGB*=1.13;
                // Soft dirt only at the ground line. Aircraft in flight and
                // machinery above the foundation keep their original color.
                energyRGB=mix(energyRGB,vec3(.097,.064,.029)*(.45+.7*lit),.19*grime);
            }else if(mineral||site){
                float aggregate=(grain-.50)*detail;
                energyRGB*=max(.4,.99+.29*aggregate+.18*grit-.32*grime);
            }
            // A broad environment lobe shares its horizon and nearby
            // ground colors with indirect light. Change the sample direction
            // as the plates rotate, not as a function of screen position.
            bool enamel=plateMetal||marked||clad||m==116.||m==120.||m==154.;
            if(!human && (glass||enamel||tyre)){
                float film=weather.x*smoothstep(-.34,.84,n.z+.34*grit)
                           *(1.-.48*edgeWear)*(1.-.32*grime);
                float matte=clamp(rough+.25*grit-.36*film,.16,.89);
                float horizon=smoothstep(-.11-.29*matte,.11+.29*matte,refl.z);
                vec3 deck=vec3(.14,.116,.094);
                if(skyField.w>2.5){
                    vec2 strike=fieldPoint.xy+refl.xy*clamp((.61+worldHeight)/max(.31,-refl.z),.64,3.6);
                    vec4 ground=texture2D(bounceGrid,strike/vec2(64.,44.));
                    deck=ground.rgb*(.31+.24*shade)*(1.-.48*ground.a);
                }
                float rim=1.-smoothstep(.018,.09+.41*matte,abs(refl.z-.085));
                float toward=max(0.,dot(refl,sun));
                vec3 dome=mix(vec3(.59,.78,.93),vec3(.081,.277,.543),max(0.,refl.z));
                dome=mix(dome,vec3(.465,.561,.708),overcast()*.84);
                dome+=sunTint*pow(toward,6.)*(.49+.54*film)*shade;
                vec3 env=mix(deck,dome,horizon)+vec3(.31,.39,.47)*rim*(1.-.45*matte);
                float bare=plateMetal&&!marked?1.:0.;
                float silver=glass?.29:tyre?.001:.043+.184*bare;
                float coat=(silver+.29*film+.35*grazing)*(1.-.59*matte);
                coat*=1.-.58*float(marked)-.53*float(tyre);
                energyRGB=mix(energyRGB*(1.-.23*film),env*(.31+.75*shade),coat);
                // A wider lobe on rough steel, and wet panel edges.
                float brushed=pow(max(0.,toward),mix(74.,11.,matte));
                energyRGB+=sunTint*brushed*shade*(.24*bare+.53*film)*(1.-.54*matte);
                energyRGB+=steelTint*edge*detail*(.091*bare+.112*film)*lit;
            }
            c=sqrt(max(vec3(0.),energyRGB));
        }
        if(integrity<0.){
            // Heat-stripped, oxidized hull. Material chips remain fixed in
            // bind space when a dying vehicle tips and settles.
            float ash=surfaceNoise(L*vec3(.39,.27,.22)+variation*18.);
            float scalePatch=smoothstep(.26,.80,.46*ash+.41*patch+.13*grain);
            float metalEdge=smoothstep(.25,.86,edge)*(.29+.71*ash);
            vec3 carbon=mix(vec3(.041,.05,.064),vec3(.256,.166,.117),scalePatch);
            carbon=mix(carbon,vec3(.374,.348,.301),metalEdge);
            c=carbon*(.64+.76*lit)+steelTint*(.038+.19*metalEdge)*grazing;
            c+=vec3(.51,.085,.012)*smoothstep(.78,.94,.4*ash+.6*mottling)*(1.-metalEdge);
        }
        c=serviceBands(c,L,m,lit,smoothstep(-.18,.87,n.z),integrity);
        c=diffuseBounce(c,fieldPoint,n,shade);
        c=fieldLight(c,fieldPoint,n,shade,kind>=80.?0.:1.);
        if(kind<80. && integrity>.0)
            c=fixture(c,L,m,variation,site,marked,team,
                      (1.-operation.y)*smoothstep(.74,1.,drive.w)*smoothstep(.05,.5,integrity),lit);
        c+=combatLight(fieldPoint,n)*(.52+.74*min(c,vec3(1.)));
        c=airlight(c,fieldPoint);
    }

    if(skyField.w<.5){
        c=serviceBands(c,L,m,shade*NoL,smoothstep(-.18,.87,n.z),integrity);
        c=fieldLight(c,fieldPoint,n,shade,kind>=80.?0.:1.);
    }
    // Warm backlight from the open bay and a blue fill on the near edges.
    // Keep this separate from sunlight, visibility and team colors in play.
    if(studioLight>.5) {
        float rim=pow(1.-clamp(dot(n,v),0.,1.),2.4);
        float key=smoothstep(.10,.82,dot(n,normalize(vec3(.42,-.79,.56))));
        float cool=max(0.,dot(n,vec3(-.83,.45,.26)));
        c=mix(vec3(dot(c,vec3(.22,.70,.08))),c,1.21);
        if(studioLight<1.5){
            float deck=smoothstep(.02,1.18,fieldPoint.z);
            float horizon=exp(-abs(refl.z-.10)*7.);
            float overhead=smoothstep(.62,1.,n.z);
            c=max(c,vec3(0.));
            c=c/(1.+.44*c)*vec3(.68,.77,.92);
            c*=.4+.6*deck;
            c+=vec3(.013,.023,.041);
            c+=vec3(1.,.48,.14)*key*(.22+.77*rim)*deck;
            c+=vec3(.065,.40,1.)*cool*(.05+.36*rim);
            if(!tyre) {
                c+=vec3(.075,.139,.24)*horizon*(.4+rim);
                c+=vec3(.24,.13,.052)*overhead*deck;
                c+=vec3(.16,.082,.02)*smoothstep(.72,1.,dot(refl,normalize(vec3(.4,-.82,.18))));
            }
        } else {
            c=c*1.19+vec3(.12,.38,.58)*rim+.035;
        }
    }
