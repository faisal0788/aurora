    // Late material response after team paint, damage, distance filtering
    // and rig-specific decals. Keep highlights above white for the HDR pass.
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
            }
        }
        c+=combatLight(fieldPoint,n)*(.52+.74*min(c,vec3(1.)));
        c=airlight(c,fieldPoint);
    }
