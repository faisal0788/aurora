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
        c+=combatLight(fieldPoint,n)*(.52+.74*min(c,vec3(1.)));
        c=airlight(c,fieldPoint);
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
