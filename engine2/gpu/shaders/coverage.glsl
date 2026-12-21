// Native color targets have no MS depth resolve. Estimate silhouette
// coverage from the depth of cardinal neighbors. Only surfaces that
// separate by more than one projected pixel can contribute.
vec3 edgeResolve(vec3 c, float depth) {
    vec2 x=vec2(pixel.x,0.), y=vec2(0.,pixel.y);
    vec4 depths=vec4(texture2D(depthMap,uv+x).r,texture2D(depthMap,uv-x).r,
                     texture2D(depthMap,uv+y).r,texture2D(depthMap,uv-y).r);
    float gap=max(.008,1.33*pitch);
    vec4 sides=smoothstep(vec4(gap),vec4(gap*2.2),abs(depths-depth)*320.);
    float crossing=dot(sides,vec4(1.));
    // Axial contours retain their central value. Blend stair-step corners
    // and isolated single-pixel lines toward the opposite side.
    float blend=min(.36,.247*smoothstep(1.,2.,crossing)+.067*max(0.,crossing-2.));
    if(blend<.001)return c;
    vec3 towards=sides.x*texture2D(image,uv+x).rgb+sides.y*texture2D(image,uv-x).rgb+
                 sides.z*texture2D(image,uv+y).rgb+sides.w*texture2D(image,uv-y).rgb;
    return mix(c,towards/crossing,blend);
}
