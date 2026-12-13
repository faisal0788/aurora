#pragma once
// Fan-shaped fronds made from tapered leaflets. Each strip folds around
// its central vein, and the outer tips droop under their own weight.
static void palm(int seed){
    auto rng=[&](int i){double x=sin(i*57.03+seed*19.2)*63857.79;return x-floor(x);};
    double bend=seed==82?3.1:-3.7;
    auto stem=[&](double t){return V{bend*t*t,1.4*sin(t*3.),36.*t};};
    V crown=stem(1.);
    for(int j=0;j<23;j++){
        double u=j/23.;
        double r=.99-.43*u+.9*exp(-17*u);
        rod(stem(u),stem((j+1)/23.),r,BARK,9,r+.08,0);
    }
    for(int j=0;j<8;j++){
        double a=j*.25*TAU+.71*j;
        V u={cos(a),sin(a),0};
        rod(crown-Z*2+u*.41,crown+u*1.7+Z*(.3+rng(j)),.36,BARK,5,.19);
    }
    for(int j=0;j<19;j++){
        double a=j*2.4+.4*rng(3*j);
        V u={cos(a),sin(a),0},v=Z.cross(u);
        double span=7.4+6.8*rng(j+18),rise=9.8+5.5*rng(j+35),fall=rise+10.-j*.87;
        auto rib=[&](double t){return crown+u*(t*span)+Z*(t*(rise-fall*t))+v*(sin(t*3.)*.86);};
        for(int i=0;i<7;i++)rod(rib(i/7.),rib((i+1)/7.),.122-i*.013,BARK,4,-1,0);
        for(int i=0;i<20;i++)for(double k:sides){
            double t=(i+.18*rng(i+j))/20.;
            double l=(.35+.96*sin(.4+t*3.24))*(2.2+.83*rng(j*41+i));
            V b=rib(t),tip=b+v*(k*l*.81)+u*(l*.87)-Z*(l*(.61+.61*rng(i+44)));
            V ridge=b+v*(k*l*.51)+u*(l*.4)-Z*(l*.12);
            V width=(u-v*(k*.35))*(.24+.19*rng(i+14));
            int mat=rng(i+j*71)>.49?LEAF2:LEAF;
            face(b-width,b+width,ridge+width*.79,mat);face(b-width,ridge+width*.79,ridge-width*.79,mat);
            face(ridge-width*.79,ridge+width*.79,tip,mat);
        }
    }
    m.finish();
}

// Branching trunks and staggered sprays of leaves. Individual tapered
// leaf faces keep the contour open at the lit edge of the crown.
static void canopy(bool conifer){
    unsigned n=conifer?18727164u:37428u;
    auto rf=[&](){n=n*1664525u+1013904223u;return (n>>8)*(1./16777216.);};
    auto axis=[](double a){return V{cos(a),sin(a),0};};
    rod({0,0,0},{0,0,16},1.14,BARK,8,.72,0);
    rod({0,0,15.5},{.68,.14,38},.76,BARK,7,.22,0);
    for(int j=0;j<7;j++){
        V d=axis(j*.898);
        rod(d*1.96,d*.71+Z*2.78,.36,BARK,5,.68,0);
    }
    for(int j=0;j<33;j++){
        double t=(j+.5)/33.,a=j*2.399963+rf()*.51;
        double radius=(conifer?13.8*(1.-.85*t):11.5*sqrt(1.-t*t))*(.69+.38*rf());
        V d=axis(a);
        V start={.55*t,.13,conifer?9.+t*29.:10.+t*17.};
        V tip=d*radius+Z*((conifer?8.+t*32.:21.+t*19.)+2.8*rf());
        V elbow=(start+tip)*.5+Z*(conifer?1.9:1.6)+axis(a+1.5)*rf()*2.;
        rod(start,elbow,.55,BARK,6,.31,0);
        rod(elbow,tip,.35,BARK,5,.11,0);
        for(int k=0;k<6;k++){
            V side=axis(a+k*2.4+.47*rf());
            V end=tip+side*(.58+rf()*3.74)+Z*(rf()*5.-1.);
            rod(tip,end,.16,BARK,4,.058,0);
            for(int q=0;q<14;q++){
                V u=axis(6.28*rf()),v=Z.cross(u);
                double l=.66+2.24*rf(),w=.42+rf()*.87;
                V center=end+u*(2.8*rf())+Z*(rf()*4.-2.);
                V right=v*w+Z*(rf()-.5);
                V tangent=u*l+Z*(conifer?-1.33:rf()*3.-1.8);
                V p=center-u*.4;
                int c=rf()>.58?LEAF:LEAF2;
                face(p-right,p+right,p+tangent+right*.25,c);
                face(p-right,p+tangent+right*.25,p+tangent-right*.54-Z*.5,c);
                face(p-right,p-Z*.97-u*.66,p+right,c);
            }
        }
    }
    m.finish();
}
static void groundCover(int seed){
    auto rf=[&](int i){double a=sin(i*3.85+seed*1.26)*6787.;return a-floor(a);};
    for(int n=0;n<15;n++){
        double a=TAU*rf(n+27),r=1.13+5.37*rf(n+81);
        V o={cos(a)*r,sin(a)*r,.02};
        double h=.63+2.1*rf(n+401);
        for(int k=0;k<14;k++){
            double u=k*2.39;
            V d={cos(u),sin(u),0},w=Z.cross(d)*.26;
            V p=o+d*(rf(k+n*14)*1.21);
            V t=p+d*(.47+h*.45)+Z*(h*(.34+.61*rf(k*n+201)));
            face(p-w,p+w,t,k%2?LEAF:LEAF2);
        }
    }
    m.finish();
}
