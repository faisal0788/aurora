// Optional replacement for the structural stretch branch in actors.inc,
// immediately after the existing small-footprint rejection. Keep that
// rejection for unverified tiny props. Follow with the original else branch.
if (a.mesh>=400 && a.mesh<=700) {
    static const struct {float span,center,bottom,xy,z;} cvFit[]={
        #include "civil_fit.inc"
    };
    int slot=a.mesh-400;
    float s=cvFit[slot].xy;
    float relative=dx/(s*cvFit[slot].span);
    if(relative<.58f)continue;
    a.scale=s;
    a.vertical=cvFit[slot].z;
    a.x=(int)lroundf((a.x0+a.x1)*.5f-s*cvFit[slot].center);
    a.y=(int)lroundf(a.y1-s*cvFit[slot].bottom);
} else
