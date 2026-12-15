#version 120
// Opposing depth samples sum to zero on an uninterrupted sloped surface.
// Scale the kernel with magnification, and fade across large depth jumps.
uniform sampler2D layer,depthField;
uniform vec2 radius,texel;
uniform float range,quality;
varying vec2 location;
float horizon(vec2 p,float z,float r){
    float dh=(z-texture2D(depthField,p).r)*range;
    return dh*inversesqrt(dh*dh+r*r)*(1.-smoothstep(3.8*r,10.*r,abs(dh)));
}
void main(){
    vec4 c=texture2D(layer,location);
    if(c.a<.02||quality<.5){gl_FragColor=c;return;}
    float z=texture2D(depthField,location).r;
    float sum=0.,edge=0.;
    if(z<.998){
        for(int j=0;j<8;j++){
            float a=float(j)*2.39996;
            float r=.76+float(j)*float(j)*.127;
            vec2 off=vec2(cos(a),sin(a))*radius*r;
            float occlusion=horizon(location+off,z,r)+horizon(location-off,z,r);
            // Weight near samples most, so shade gathers in creases and at
            // contact points and does not form a band around a silhouette.
            sum+=max(0.,occlusion-.16)*(1.8/(1.+.55*r*r));
            edge+=max(0.,-occlusion-.42)*(1.-smoothstep(1.,4.,r));
        }
        float ao=1.-exp(-.277*sum);
        // Cool indirect light remains in creases. Preserve colour in
        // very deep cavities where high-contrast contours can look inked.
        c.rgb*=1.-min(.76,ao)*vec3(.82,.797,.711);
        c.rgb+=min(.036,.026*edge)*(1.-ao);
        // Thin inside contour at a drop in depth. Never dilate an actor
        // into the terrain, the fog or another object's pick area.
        vec2 dx=vec2(texel.x,0.),dy=vec2(0.,texel.y);
        float back=max(max(texture2D(depthField,location+dx).r,texture2D(depthField,location-dx).r),
                       max(texture2D(depthField,location+dy).r,texture2D(depthField,location-dy).r));
        float contour=smoothstep(3.6,10.,(back-z)*range);
        c.rgb=mix(c.rgb,vec3(.031,.052,.084),.31*contour);
    }
    gl_FragColor=c;
}
