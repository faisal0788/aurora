#version 120
#ifdef GL_ARB_draw_instanced
#extension GL_ARB_draw_instanced : enable
uniform bool treeBatch;
uniform vec4 canopy[24];
#endif
varying vec3 treePick,treeRoot;
uniform vec2 view,mapScroll;
uniform mat4 auPerson[20];
uniform vec4 origin,pose;
// Shared by the field, portrait and shadow passes. Many mesh slots
// use the same animation kind, but only some use the new finishes.
uniform vec2 modelKey;
uniform vec2 detailWeights; // distant, close
#define kind modelKey.x
#define modelSlot modelKey.y
uniform float clockTime,shadow,waterZ;
attribute vec3 info,axle;
uniform vec4 drive,ride;
uniform vec4 climate;
uniform vec2 cargo,operation,aloft;
uniform vec3 action;
uniform float integrity;
varying float buildCut;
uniform vec3 lens;
uniform vec4 pivot3,basis;
uniform float invDistance;
uniform vec2 window3;
uniform vec3 worldAnchor;
uniform float inspection,variation;
uniform vec4 airPlane,sunWindow;
varying vec3 airCoord;
varying vec2 shadowUV;
varying vec3 N,L;
varying float mat,edge,height;
mat2 rot(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
// Start and end coordinates of a limb are given in the sagittal plane.
mat2 aimSegment(vec2 from,vec2 to){
    vec2 u=normalize(from),v=normalize(to);
    float c=dot(u,v),s=u.x*v.y-u.y*v.x;
    return mat2(c,s,-s,c);
}
void stride(inout vec3 q,inout vec3 n,float part,float material){
    float side=(part==2.||part==4.||part==7.)?1.:-1.;
    float speed=smoothstep(.018,.39,drive.y);
    float phase=fract(drive.x/(20.*origin.z)+.58*variation);
    float breath=sin(clockTime*2.17+variation*6.28);
    float swing=sin(phase*6.2831853)*speed;
    float drop=.15+.185*variation+speed*(.98+.34*cos(12.56637*phase));
    if(part<=5.){
        vec2 hip=vec2(0.,11.4),knee=vec2(.83+.70*side,6.13),heel=vec2(-.32+1.51*side,1.54);
        float cycle=fract(phase+(side<0.?.5:0.));
        // The supporting foot travels back at the exact speed of the actor.
        // The free foot sweeps forward with a smooth heel lift.
        float u=clamp(2.*cycle-1.,0.,1.),lift=sin(3.14159*u);
        float advance=5.-20.*cycle+20.*smoothstep(0.,1.,u);
        vec2 planted=heel+vec2((variation-.5)*side*.87,0.);
        vec2 target=mix(planted,vec2(advance,1.54+lift*1.93),speed);
        vec2 pelvis=hip-vec2(0.,drop);
        // Two-link inverse kinematics, bending the knee toward local +X.
        vec2 d=target-pelvis;
        float reach=length(d),thigh=length(knee-hip),shin=length(heel-knee);
        float along=(thigh*thigh-shin*shin+reach*reach)/(2.*reach);
        vec2 bend=pelvis+along*d/reach+normalize(vec2(-d.y,d.x))*sqrt(max(0.,thigh*thigh-along*along));
        mat2 r;
        if(part<=3.){
            r=aimSegment(knee-hip,bend-pelvis);
            q.xz=pelvis+r*(q.xz-hip);
        }else if(q.z<2.8 && (material==23.||material==5.||material==6.)){
            r=rot(-.32*speed*lift*cos(3.14*u));
            q.xz=target+r*(q.xz-heel);
        }else{
            r=aimSegment(heel-knee,target-bend);
            q.xz=bend+r*(q.xz-knee);
        }
        n.xz=r*n.xz;
        q.y-=side*speed*.35*(1.-smoothstep(1.5,11.4,q.z));
    }else{
        if(part>=7.){
            mat2 arm=rot(side*.114*speed*cos(6.283185*phase));
            q.xz=arm*(q.xz-vec2(.51,17.66))+vec2(.51,17.66);
            n.xz=arm*n.xz;
        }
        mat2 chest=rot((variation-.5)*.39+.092*swing+.017*breath);
        q.xy=chest*q.xy;n.xy=chest*n.xy;
        q.x+=max(0.,q.z-11.)*(.081+variation*.056+.095*speed+.009*breath);
        q.y+=max(0.,q.z-11.)*((variation-.5)*.092+.03*swing);
        q.z+=.053*breath-drop;
    }
    if(action.x>.5&&part>=6.){
        float kick=exp(-action.y*18.);
        if(part>=7.){
            mat2 raise=rot(.48+.07*kick);
            q.xz=raise*(q.xz-vec2(.51,17.66))+vec2(.51,17.66);
            n.xz=raise*n.xz;
        }
        q.x+=.07*(q.z-11.)-.65*kick;
    }
    if(pose.w>.5){q.z*=.68;q.x+=.27*q.z;}
}
// Rigged personnel share one small vertex path across the three passes.
void animateAssembly(inout vec3 q,float part,inout float angle){
#ifdef TIDELINE_RIG
    if(part>=97. && part<=99. && kind==56.)loadingBay(q,part);
#endif
    if(part==90.||part==96.){
        vec3 hinge=axle/256.;
#ifdef TIDELINE_RIG
        // The main gear stows before the nose strut. Preserve the rolling
        // wheel's local axle before rotating the bogie into its bay.
        float t=smoothstep(0.,.87,pose.z-(hinge.x>0.?.13:0.));
        if(part==96. && t<.996){
            vec2 hub=vec2(hinge.x+(hinge.x>0.?.32:-.95),1.);
            mat2 spin=rot(-drive.x);
            q.xz=hub+spin*(q.xz-hub);N.xz=spin*N.xz;
        }
#else
        float t=smoothstep(2.2,14.,aloft.x+(hinge.x>0.?0.:1.3));
#endif
        // Absorb suspension travel above the contact patch. The low end
        // moves as one rigid wheel. Only the strut telescopes.
        float takeup=(1.-t)*max(0.,-ride.z);
        q.z+=takeup*(part==96.?1.:1.-smoothstep(1.97,hinge.z,q.z));
        if(t>.995)buildCut=-1.;
        mat2 fold=rot((hinge.x>0.?1.:-1.)*t*1.53);
        q.xz=hinge.xz+fold*(q.xz-hinge.xz);N.xz=fold*N.xz;
    }
    if(part==91.||part==92.){
        float busy=sin(3.14159*operation.x),h=axle.z/256.;
        float cycle=clockTime*1.53+variation*6.28;
        if(part==91.)q.x+=.56*busy*sin((q.y+q.z)*.41+cycle)*clamp((h+1.-q.z)*.45,0.,1.);
        else q.y+=2.65*sin(cycle)*(.23+.77*busy);
        q.z-=25.*(1.-smoothstep(.54,.95,drive.w));
        buildCut=q.z-.15;
    }
    if(part==89.){
        // The floor, local centre and crystal threshold are per vertex.
        vec3 bed=axle/256.;
        float fill=sqrt(cargo.x);
        if(cargo.x<=0.)buildCut=-1.;
        q.xy=vec2(bed.x,0.)+(q.xy-vec2(bed.x,0.))*(.26+.74*fill);
        q.z=mix(bed.y,q.z,fill);
        if(bed.z<cargo.y)mat+=3.;
    }
    // These are cosmetic pose groups. All distances are local to the mesh.
    if(part>=20. && part<=24.){
        vec3 pivot=axle/256.;
        float moving=smoothstep(.018,.4,drive.y);
        float pulse=drive.x*.34+variation*6.283185;
        if(part==20.){
            float t=clamp((q.x-pivot.x)/8.6,0.,1.);
            float middle=sin(3.141593*t);
            q.y+=middle*moving*.43*sin(pulse*1.41+pivot.y);
            q.z+=middle*moving*.20*cos(pulse*1.64+pivot.y);
        }else if(part==21.){
            float pair=sign(pivot.x*pivot.y);
            float cycle=fract(drive.x/max(9.*origin.z,.1)+(pair<0.?.5:0.));
            float lift=max(0.,-sin(cycle*6.283185)); lift*=lift;
            float stepForward=2.25-9.*cycle+9.*smoothstep(.5,1.,cycle);
            vec3 relative=q-pivot;
            float foot=smoothstep(0.,8.1,length(relative.xy));
            float lateral=smoothstep(0.,3.3,length(relative.xy));
            q.x+=moving*stepForward*foot;
            q.y+=moving*sign(pivot.y)*.52*lift*lateral;
            q.z+=moving*lift*(1.56*foot+.42*lateral);
            // Cancel the subsequent body bounce on planted toes.
            q.z-=foot*(drive.y*(.21*sin(drive.x*.21)+.008*q.x*cos(drive.x*.32))+.09*drive.z*q.y);
        }else if(part==23.){
            angle=pose.y;
            float tip=smoothstep(0.,6.,q.z-pivot.z);
            q.x+=tip*(.095*sin(clockTime*2.67+variation*6.283185)+moving*.48*cos(pulse));
            q.y+=tip*.52*drive.z;
        }else if(part==24.){
            mat2 sway=rot(.078*moving*sin(pulse)+.062*drive.z);
            q.xz=pivot.xz+sway*(q.xz-pivot.xz);
            N.xz=sway*N.xz;
        }
    }
    // Keep legacy kinds for placement, selection, shadows and facing.
    bool architecture=kind>=50.&&kind<80.&&((part>=60.&&part<=75.)||part==95.);
    if(architecture){
        vec3 hinge=axle/256.;
        float stage=clamp(drive.w,0.,1.);
        // scene.inc supplies one normalized phase in either direction.
        float seed=6.2831853*variation;
        float activeStage=smoothstep(.76,1.,stage);
        float t=clockTime;
        // A vertical roller shutter retracts behind its lintel.
        if(part==74.){
#ifdef TIDELINE_RIG
            hangarLift(q,N,hinge);
#else
            float progress=smoothstep(.0,1.,drive.x);
            // The slats follow an overhead rail, then travel back under the roof.
            q.z+=(hinge.z-3.)*progress;
            float excess=max(0.,q.z-hinge.z);
            if(excess>0.){
                q.x-=excess*.78;
                q.z=hinge.z+min(excess*.16,.51);
            }
            buildCut=hinge.z-q.z;
#endif
        }
        if(part==95.){
            float work=drive.y*activeStage*(1.-operation.y)*smoothstep(.06,.42,integrity);
            float scan=.5-.5*cos(t*3.86+seed);
            q.y-=sign(hinge.y)*5.65*scan*work*(1.-smoothstep(.12,.94,drive.x));
            if(mat==15.&&work<.2)mat=49.;
        }
        if(part==75.){
            // Alternate the two workshop lamps while the queue is moving.
            float side=sign(q.y-hinge.y);
            float run=max(drive.x,drive.y)*activeStage*smoothstep(.06,.42,integrity);
            if(run<.16||side*sin(7.4*t+seed)<-.15)mat=49.;
        }
        if(part==65.||part==67.||part==68.||part==70.){
            // Change cadence under load, never the checked clearance
            // envelope. The Allied hangar leaves only .125 units of margin.
            float cranePhase=.48*t+seed+.86*drive.y*sin(1.86*t+seed);
            float yaw=.127*sin(cranePhase)-.82*(1.-smoothstep(.43,.97,stage));
            if(modelSlot==300.&&part==65.){
                // Park over the apron during deployment. A backwards swing
                // would pass through the folding hangar. The sheave stays
                // fixed while the long cable ends travel with the hook.
                yaw=.127*sin(cranePhase)+.16*(1.-smoothstep(.43,.97,stage));
                if(q.x-hinge.x>29.&&q.z<hinge.z-4.)
                    q.z+=3.15*activeStage*sin(.86*t+seed+.72*drive.y*sin(1.89*t+seed));
            }
            if(part==67.){
                float wear=smoothstep(.1,.69,integrity);
                yaw=seed+(inspection>.5?t*2.95:ride.w)+.63*(drive.y+operation.x)*sin(t*2.3+seed);
                yaw+=.39*(1.-wear)*sin(t*7.+seed);
            }
            if(part==68.)yaw=.91*sin(.34*t+seed);
            if(part==70.)yaw=.49*t+seed;
            mat2 sweep=rot(yaw);
            q.xy=hinge.xy+sweep*(q.xy-hinge.xy);
            N.xy=sweep*N.xy;
        }else if(part==66.){
            float span=length(q.xy-hinge.xy);
            float wind=smoothstep(0.,8.1,span)*activeStage;
            float wave=sin(2.64*t+seed-.59*span)+.32*sin(4.2*t+seed-.97*span);
            q.y+=wind*.83*wave;
            q.z+=wind*.31*cos(2.44*t+seed-.56*span);
        }else if(part==69.){
            mat2 sweep=rot(.19*sin(t*1.41+seed));
            q.xz=hinge.xz+sweep*(q.xz-hinge.xz);
            N.xz=sweep*N.xz;
        }else if(part==71.)angle=pose.y;
        else if(part==72.)q.z+=.48*activeStage*sin(1.49*t+seed);
        else if(part==73.){
            mat2 spin=rot(sign(hinge.x)*1.71*t);
            q.xz=hinge.xz+spin*(q.xz-hinge.xz);
            N.xz=spin*N.xz;
        }
        // Raise the bays in passes, keeping the slab and view-space anchor fixed.
        // The sell mission reverses this same sequence.
        if(stage<1.)q.xy*=mix(vec2(.36,.31),vec2(1.),smoothstep(.046,.311,stage));
        if(part!=60.&&stage<1.){
            float start=part==61.?.0:part==62.?.047:part==63.?.245:part==64.?.352:part==65.?.128:.452;
            float end=part==61.?.301:part==62.?.711:part==63.?.847:part==64.?.905:part==65.?.696:1.;
            // A yard first swings its shutter upright at the sill. The
            // curved front follows, then the hall unfolds toward the rear.
            // All three parts use explicit model-space hinges.
            if(kind==50.&&hinge.x>9.&&hinge.z>2.9&&(part==62.||part==63.)){
                float depth=.27+.73*smoothstep(.692,.975,stage);
                float angleUp=1.49*(1.-smoothstep(.33,.72,stage));
                if(part==62.&&hinge.y>0.){
                    mat2 lift=rot(-angleUp);
                    // Keep the shutter retracted while it is horizontal.
                    // The crane and hook can move over the apron at any phase.
                    float lengthScale=modelSlot==300.?.22+.78*smoothstep(.50,.79,stage):1.;
                    q.yz=hinge.yz+lift*((q.yz-hinge.yz)*vec2(1.,lengthScale));
                    N.yz=lift*vec2(N.y,N.z/lengthScale);
                    start=.19;end=.34;
                }else{
                    float front=part==62.?hinge.y+20.:hinge.y;
                    q.y=front+(q.y-front)*depth;
                    N.y/=depth;
                    if(part==63.){
                        float h=smoothstep(.34,.682,stage);
                        q.z=3.+(q.z-3.)*(.035+.965*h);
                        start=.27;end=.365;
                    }else{
                        start=.658;end=.795;
                    }
                }
            }
            float ready=smoothstep(start,end,stage);
            // Doors, cranes and the slab keep their authored anchors.
            // Stagger heavy steel sections and turn floating shells into place.
            if(part>=62.&&part<=64.&&modelSlot>=323.&&modelSlot<=340.){
                float delay=.078*fract(part*.62+variation);
                ready=smoothstep(start+delay,end,stage);
                q.z+=1.38*sin(ready*6.283185)*ready;
            }else if((modelSlot>=341.&&modelSlot<=362.)||(modelSlot>=374.&&modelSlot<=376.)){
                mat2 turn=rot((1.-ready)*.53);
                q.xy=turn*q.xy;N.xy=turn*N.xy;
                q.z+=3.7*sin(ready*3.141593);
            }
            // Preserve relief while concealing inactive sections beneath the pad.
            q.z=q.z*(.11+.89*ready)-9.*(1.-ready);
            buildCut=q.z-.09;
        }
    }

    if(part==9.)angle+=inspection>.5?clockTime*21.:ride.w;
    if(part==10.){
        mat2 r=rot(.19*sin(clockTime*.68));
        vec2 pin=vec2(-17.,15.);
        q.xy=r*(q.xy-pin)+pin;N.xy=r*N.xy;
    }
    float walk=pose.z;
    float travel=drive.x/max(.05,origin.z);
#ifdef TIDELINE_RIG
    // The outside track covers a longer arc than the inside track.
    travel-=sign(q.y)*pose.z;
#endif
    if(part==11.){
        vec3 hub=axle/256.;
        mat2 r=rot(-travel/max(hub.z,.1));
        q.xz=hub.xy+r*(q.xz-hub.xy);N.xz=r*N.xz;
    }else if(part==12.){
        vec3 linkData=axle/256.;
        q.xz+=linkData.xy*(mod(-travel+linkData.z*.5,linkData.z)-.5*linkData.z);
    }
#ifdef TIDELINE_RIG
    if(part==11. || part==12.)runningGear(q,part,axle/256.,travel);
#endif
    if(!architecture&&kind>=50.&&kind<80.&&drive.w<1.){
        // Expose the slab, crane housing, towers and side pieces before
        // the hall. On sale remove the shell in sections in reverse.
        float t=drive.w;
        bool yard=kind>=50.&&kind<=52.;
        bool tower=yard&&(q.x< -8.||part==10.);
        float stage=tower?smoothstep(.11,.56,t):smoothstep(.25,.95,t);
        float level=tower?3.+stage*42.:3.+stage*37.;
        if(!tower&&yard&&q.z>18.)level-=max(0.,q.y+9.)*(1.-stage)*.86;
        buildCut=level-q.z;
        if(q.z>3.&&tower)q.z-=7.*(1.-stage);
        q.xy*=mix(vec2(.48,.51),vec2(1.),smoothstep(.02,.38,t));
    }
    if(kind>=50.&&kind<80.&&integrity<.50){
        // Buckle warm roof panels inward around a torn seam. The same
        // displacement is used for shading, occlusion and picking.
        float tear=length((q.xy-vec2(15.,-5.))*vec2(.82,1.));
        float sag=(1.-smoothstep(5.,17.,tear))*smoothstep(13.,24.,q.z);
        sag*=smoothstep(0.,.36,.50-integrity);
        q.z-=sag*(7.+3.*sin(q.y*2.6));
        q.x-=sag*1.9;
    }
    if(kind>=50.&&kind<80.&&drive.z>0.){
        // The support fails first. Roof and machinery tilt and sink through
        // the foundation a few frames later. Clip below the local floor.
        float fall=drive.z;
        // Delay the far side and let the upper sections shear towards
        // the failed corner. Keep a continuous base under the sections.
        vec2 direction=vec2(cos(variation*6.28),sin(variation*6.28));
        float side=smoothstep(-27.,27.,dot(q.xy,direction));
        // Vary failure by structure: central implosion, asymmetric
        // shear or two-stage folding along the lower deck.
        float style=fract(modelSlot*.61803+variation*.27);
        float start=.21*side+.116*fract(part*.382+variation);
        if(style<.33)start=.15*smoothstep(3.,39.,length(q.xy));
        if(style>.69)start+=.14*smoothstep(14.,33.,q.z);
        float u=smoothstep(start,.92+.08*side,fall);
        if(style<.33)q.xy*=1.-.45*u*u*smoothstep(0.,17.,q.z);
        if(style>.69)q.z-=3.8*smoothstep(.12,.38,fall)*smoothstep(1.,20.,q.z);
        q.xy-=direction*(u*u*(6.+.18*max(0.,q.z)))*smoothstep(1.,8.,q.z);
        bool psi=(modelSlot>=341.&&modelSlot<=362.)||(modelSlot>=374.&&modelSlot<=376.);
        if(psi){
            mat2 twist=rot(.77*u*u);
            q.xy=twist*q.xy*(1.-.73*u*u);N.xy=twist*N.xy;
        }
        float lean=(modelSlot>=323.&&modelSlot<=340.)?.24:0.;
        mat2 pitch=rot(((variation-.5)*.68+lean)*u*u);
        q.xz=pitch*q.xz;N.xz=pitch*N.xz;
        q.z-=u*u*(8.+max(0.,q.z)*1.16);
        buildCut=min(buildCut,q.z-.1);
    }
    if(part==93.||part==94.){
        float phase=action.z;
        float extend=smoothstep(.015,.24,phase);
        float lift=smoothstep(.13,.32,phase);
        float pack=smoothstep(.53,.93,phase);
        vec3 socket=axle/256.;
        // Slide from the inner rail to 30 units outboard. A load-bearing
        // pad must clear the open wheelbase (16.6 + 8 on the widest rig).
        float reach=extend*(1.-pack);
        if(part==93.)q.y=socket.y+(q.y-socket.y)*(.4+1.64*reach)
                               +sign(socket.y)*(2.+8.5*reach);
        else q.y+=sign(socket.y)*(4.+17.*reach);
        if(part==94.)q.z-=2.51*lift;
        q.z-=8.*pack;
        buildCut=phase<=.002?-1.:q.z+.05;
    }else if(kind>=4.&&kind<=6.&&action.z>0.){
        float t=action.z;
        float side=sign(q.y);
        float extension=smoothstep(.03,.45,t);
        float retract=smoothstep(.41,.99,t);
        if(part==11.||part==12.){
            q.y+=side*8.*extension;
            q.z-=retract*17.;
        }else{
            float upper=smoothstep(5.,14.,q.z);
            float slide=smoothstep(-8.,12.,-q.x);
            float rise=sin(3.14159*smoothstep(.07,.94,t));
            q.x-=slide*extension*7.;
            q.y+=side*(5.+12.*upper)*extension;
            q.z+=rise*upper*(6.+slide*8.)-retract*46.;
        }
        buildCut=min(buildCut,q.z+.05);
    }
    if(kind>=30.&&kind<43.&&part>=2.&&part<=8.)stride(q,N,part,mat);
    else if(part>=2.&&part<=8.){
        float signL=(part==2.||part==4.||part==7.)?1.:-1.;
        if(part==4.||part==5.){
            mat2 k=rot(-max(0.,signL*walk)*.67);
            q.xz=k*(q.xz-vec2(.58,6.13))+vec2(.58,6.13);N.xz=k*N.xz;
        }
        if(part<=5.){
            mat2 k=rot(signL*walk*.49);
            q.xz=k*(q.xz-vec2(0,11.4))+vec2(0,11.4);N.xz=k*N.xz;
        }else if(part>=7.){
            mat2 k=rot(-signL*walk*.22);
            q.xz=k*(q.xz-vec2(.51,17.66))+vec2(.51,17.66);N.xz=k*N.xz;
        }
        q.z+=.66*abs(walk);
        if(pose.w>.5){q.z*=.68;q.x+=.27*q.z;}
    }
    // Rigid assemblies in fleet models. Transform local normals with their
    // surfaces before applying the shared heading and world projection.
    if(part==25.||part==28.||part==30.) {
        vec2 pin=axle.xy/256.;
        float speed=part==25.?1.94:part==28.?18.7:2.65;
        mat2 r=rot(part==28.&&inspection<.5?ride.w:clockTime*speed);
        q.xy=pin+r*(q.xy-pin);N.xy=r*N.xy;
    }
    if(part==26.){
        vec2 pin=axle.yz/256.;
        mat2 r=rot(inspection>.5?clockTime*24.8:ride.w*2.);
        q.yz=pin+r*(q.yz-pin);N.yz=r*N.yz;
    }
    if(part==27.){
        vec2 pin=axle.xz/256.;
        mat2 r=rot((kind==21.||kind==22.)&&inspection<.5?ride.w*2.:clockTime*29.1);
        q.xz=pin+r*(q.xz-pin);N.xz=r*N.xz;
    }
    // Local rigid joints and fabric. Insert before the shared turn.
    if(part==80.){
        vec3 pin=axle/256.;
        float t=max(0.,q.x-pin.x),phase=clockTime*3.16-.51*t+.17*q.z;
        q.y+=t*(.092*sin(phase)+.038*sin(phase*1.89));
        q.z+=.039*t*cos(phase*.68);
        N.xy=rot(.068*t*cos(phase))*N.xy;
    }else if(part==81.||part==82.||part==87.){
        vec2 pin=axle.xy/256.;
        float theta=part==81.?clockTime*1.3:part==82.?clockTime*.68:1.08*sin(clockTime*.77);
        mat2 r=rot(theta);
        q.xy=pin+r*(q.xy-pin);N.xy=r*N.xy;
    }else if(part==83.||part==84.){
        vec2 pin=axle.xz/256.;
        mat2 r=rot(clockTime*(part==83.?.49:-.072));
        q.xz=pin+r*(q.xz-pin);N.xz=r*N.xz;
    }else if(part==85.){
        q.z+=.14*sin(3.8*clockTime+.79*length(q.xy));
    }else if(part==86.){
        vec2 pin=axle.yz/256.;
        mat2 r=rot(.31*sin(1.68*clockTime+axle.x/218.));
        q.yz=pin+r*(q.yz-pin);N.yz=r*N.yz;
    }else if(part==88.){
        float h=max(0.,q.z-axle.z/256.);
        q.z+=h*.18*sin(13.7*clockTime+1.66*q.x);
        q.y+=h*.104*sin(11.*clockTime+.66*q.z);
    }
}
void main(){
    vec4 frame=origin;
    vec3 anchor=worldAnchor;
    float bodyYaw=pose.x;
    treePick=vec3(0.);treeRoot=anchor;
#ifdef GL_ARB_draw_instanced
    if(treeBatch){
        int j=gl_InstanceIDARB*3;
        frame=canopy[j];anchor=canopy[j+1].xyz;bodyYaw=canopy[j+1].w;
        treePick=canopy[j+2].xyz;treeRoot=anchor;
    }
#endif
#define origin frame
#define worldAnchor anchor
    buildCut=1.;
    vec3 q=gl_Vertex.xyz/128.;
    L=q;N=gl_Normal;edge=info.y/255.;mat=info.x;
    float part=info.z;
    float angle=part==1.?pose.y:bodyYaw;
    // L remains in bind space for texture stability.
    if(part>=40. && part<60.){
        // The model's bind pose includes its final proportions. Use the
        // same rig for the field, silhouette, shadows and portrait.
        mat4 rig=auPerson[int(part)-40];
        q=(rig*vec4(q,1.)).xyz;
        N=mat3(rig[0].xyz,rig[1].xyz,rig[2].xyz)*N;
    }else if(kind<80.)animateAssembly(q,part,angle);
    // Thicken the posed silhouette at tactical scale. Keep the foot
    // plane and root unchanged, including during a fall or a jump.
    if(part>=40.&&part<60.)q.xy*=1.+.12*detailWeights.x;
    if(action.z<0.){
        float u=smoothstep(0.,1.,-action.z);
        // Bend the knees and roll the torso back about the hips.
        float leg=1.-smoothstep(6.,12.,q.z);
        q.x+=leg*2.45*sin(3.14159*u);
        mat2 fall=rot(u*(1.54+.07*variation));
        q.xz=fall*vec2(q.x,q.z-9.)+vec2(-1.3*u,mix(9.,2.05,u));
        N.xz=fall*N.xz;
        q.z=max(.29,q.z);
        q.y+=u*leg*(variation-.5)*2.;
        q.xy*=vec2(1.+.11*u,1.+.21*u);
    }
    // Recoil stays in turret space, including in the shadow pass.
    // The hull, tracks and stationary accessories retain the body frame.
    if(kind<4.&&part==1.)q.x-=action.x*(kind==3.?1.22:.84);
    if(kind<30. && (kind>=20. || (part!=11.&&part!=12.))){
        // Apply the same body frame to independently yawing parts.
        mat2 relative=rot(angle-pose.x);
        q.xy=relative*q.xy;N.xy=relative*N.xy;
        float fulcrum=kind<20.?4.:kind<26.?6.:0.;
        q.z-=fulcrum;
        mat2 pitch=rot(ride.x),bank=rot(ride.y);
        q.xz=pitch*q.xz;N.xz=pitch*N.xz;
        q.yz=bank*q.yz;N.yz=bank*N.yz;
        q.z+=fulcrum+ride.z;
        angle=pose.x;
    }
    mat2 turn=rot(angle);
    q.xy=turn*q.xy*origin.z;
    q.z*=origin.w;
    N.xy=turn*N.xy;
    if(kind>=80.){
        // A coherent gust crosses the map. Keep the roots fixed and move
        // the lighter frond tips independently of the trunk and branches.
#ifdef TIDELINE_RIG
        float bend=smoothstep(0.,39.,q.z);
        canopyWind(q,N,worldAnchor.xy,bend);
#else
        vec2 patch=origin.xy+mapScroll;
        float gust=.5+.5*sin(clockTime*1.37+dot(patch,vec2(.018,-.016)));
        float air=sin(clockTime*2.09+patch.x*.008+q.z*.057)+.51*sin(clockTime*.89+patch.y*.037);
        float bend=smoothstep(0.,39.,q.z);
        vec2 wind=vec2(-.91,.42)*(1.+.47*climate.y);
        q.xy+=wind*(.74+.96*gust)*bend*(air+.54);
        float tip=smoothstep(1.,12.,length(q.xy));
        float flutter=sin(clockTime*3.51+q.y*.32+patch.x*.057)+.31*sin(clockTime*6.13+q.x*.69);
        float response=(.41+.67*gust)*(kind>=82.?1.35:.57)*tip*bend;
        q.xy+=wind*(flutter-.4)*response;
        q.z+=response*(.55*flutter-.42*gust);
        N.xy+=wind*response*.115*flutter;
#endif
        if(drive.z>0.){
            float t=min(1.,drive.z*3.7);
            float angle=1.53*t*t-.24*abs(sin(max(0.,drive.z-.27)*40.))*exp(-14.*max(0.,drive.z-.27));
            mat2 hinge=rot(angle);
            q.xz=hinge*q.xz;N.xz=hinge*N.xz;
            q.z-=18.*smoothstep(.72,1.,drive.z);
        }
    }
    if(kind>=50.&&kind<80.&&kind!=60.&&kind!=61.&&kind!=62.&&kind!=63.)q.z=max(-.10,q.z-2.58*origin.w);
    vec2 pos=vec2(q.x,q.y*.50-.866*q.z);
    float depth=origin.y+.50*q.y+.288675*q.z;
    // Keep a compact canopy shadow over paved ground.
    float reach=kind>=80.?.28:.54;
    vec2 shadePoint=origin.xy+vec2(q.x-1.30*reach*q.z,q.y*.5+.826*reach*q.z);
    shadowUV=.5+(shadePoint-sunWindow.xy)*sunWindow.zw*vec2(1.,-1.);
    vec3 caster=worldAnchor+q;
    airCoord=vec3((caster.xy+caster.z*airPlane.zw-airPlane.xy)*vec2(1.,-1.)/3072.+.5,caster.z);
    if(shadow>2.5)caster.z=2.*waterZ-caster.z;
    else if(shadow>1.5){
        gl_Position=vec4(airCoord.xy*2.-1.,0.,1.);
        height=q.z;return;
    }
    else if(shadow>.5){
        gl_Position=vec4(shadowUV*2.-1.,.99-max(q.z,0.)/200.,1.);
        height=q.z;return;
    }
    if(pivot3.w>0.&&inspection<.5){
        vec3 d=caster-pivot3.xyz;
        float along=dot(d.xy,basis.yx);
        pos=window3+pivot3.w*vec2(basis.x*d.x-basis.y*d.y,basis.z*along-basis.w*d.z);
        float distance3=basis.w*along+basis.z*d.z;
        float w=1.-distance3*invDistance;
        vec2 ndc=(2.*(pos-window3)/view+w*(2.*window3/view-1.))*vec2(1.,-1.);
        gl_Position=vec4(ndc,-distance3/4096.,w);
        height=q.z;return;
    }
    pos+=origin.xy;
    if(inspection<.5)pos=(pos-lens.xy)*lens.z;
    gl_Position=vec4((pos/view*2.-1.)*vec2(1.,-1.),.85-1.65*depth/(view.y+180.),1.);
    height=q.z;
}
