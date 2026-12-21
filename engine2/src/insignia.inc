// Shared by the detailed and distant actor materials. p is the unposed
// mesh position and serviceJoint is the rigid joint of the same triangle.
// Neither changes under recoil, skinning, banking, camera motion or zoom.
R"(
uniform vec4 servicePaint;  // rank, layout, position of first band, inverse pitch
varying float serviceJoint;
vec3 serviceBands(vec3 baseColor, vec3 p, float material, float sunlight, float top, float health){
    if(servicePaint.x<.5) return baseColor;
    float joint=floor(serviceJoint+.5);
    float layoutID=servicePaint.y;
    float at=p.x;
    bool onPart=joint==0.;
    if(layoutID==1.){
        // Primary gun, including both tubes of the twin turret.
        onPart=joint==1.;
    }else if(layoutID==2.){
        // Paired wing panels. Attachment to the wing excludes gear and rotors.
        at=abs(p.y);
    }else if(layoutID==3.){
        // Aft fuselage on helicopters and airships.
        at=-p.x;
    }else if(layoutID==4.){
        // Halo's spinning carrier has no wing or tail. Mark the annulus.
        onPart=joint==30.;
        at=length(p.xy);
    }else if(layoutID==5.){
        // Sleeve chevrons centred on the shoulder, above the forearm.
        onPart=joint==49.||joint==50.;
        at=p.z+.48*abs(p.x-.46);
    }else if(layoutID==6.){
        // Harness on a scout dog or a marine animal.
        onPart=joint==47.;
    }else if(layoutID==7. || layoutID==8.){
        // The bow is below the weapons deck. Preserve the carrier runway.
        at+=.21*abs(p.y);
        onPart=onPart && p.z<14. && (layoutID!=8. || abs(p.y)>7.);
    }else if(layoutID==9.){
        // Fixed casemate gun on the centreline.
        onPart=onPart && p.z>8. && abs(p.y)<3.;
    }else{
        // Paired hood and fender stripes. Keep the centre of the engine
        // deck, rubber and lamps in fleet colours.
        at+=.15*abs(p.y);
        onPart=onPart && abs(p.y)>servicePaint.z*.21 && p.z>3.6 &&
               material!=5. && material!=6. && material!=23.;
    }
    float lane=(servicePaint.z-at)*servicePaint.w;
    // Filter across a pixel on receding surfaces. When several bands land
    // inside a pixel, blend towards their average coverage inside one strip.
    float footprint=fwidth(lane);
    if(!onPart || material==12. || material==13. || material==14. ||
       material==19. || material==25. || material==45. || material==152.) return baseColor;
    float last=servicePaint.x-1.;
    float dx=lane-clamp(floor(lane+.5),0.,last);
    float blur=clamp(.48*footprint,.024,.29);
    float coverage=1.-smoothstep(.295-blur,.295+blur,abs(dx));
    float outer=max(-lane,lane-last);
    float undercoat=1.-smoothstep(.45-blur,.45+blur,outer);
    coverage=mix(coverage,.59*undercoat,smoothstep(.38,1.,footprint));
    float trim=(1.-smoothstep(.0,.09+blur,abs(dx+.19)))*(1.-smoothstep(.06,.43,footprint));
    vec3 pigment=mix(vec3(1.105,.694,.061),vec3(1.46,1.21,.50),trim);
    pigment*= (.58+.31*top+.42*sunlight)*(.62+.38*smoothstep(.08,.64,health));
    vec3 coat=mix(baseColor,vec3(.092,.068,.045),.91*undercoat);
    return mix(coat,pigment,coverage);
}
)"
