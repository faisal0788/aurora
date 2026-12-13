// Offscreen turntable for the pre-bake surfaces. Requires SDL2, OpenGL 3.3.
#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL.h>
#include <GL/gl.h>
#include <fstream>
#include <random>
#include "fleet.hpp"
const char *vs=R"(#version 330
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec3 info;
uniform vec3 axisX,axisY,axisZ,focus;
uniform vec2 span;
uniform float turn;
out vec3 point,local,normal;
out float material,edge;
void main(){
    float a=turn*info.z;
    mat2 r=mat2(cos(a),sin(a),-sin(a),cos(a));
    point=vec3(r*p.xy,p.z);
    normal=vec3(r*n.xy,n.z);
    material=info.x; edge=info.y; local=p;
    vec3 d=point-focus;
    gl_Position=vec4(2.*vec2(dot(d,axisX),dot(d,axisY))/span,-dot(d,axisZ)/(length(focus)>1.?350.:90.),1.);
})";
GLuint linkShader(const char* fs){
    GLuint p=glCreateProgram();
    for(int i=0;i<2;i++){
        GLuint s=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
        const char *source=i?fs:vs;
        glShaderSource(s,1,&source,0);glCompileShader(s);
        int ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok){char msg[2048];glGetShaderInfoLog(s,sizeof msg,0,msg);fprintf(stderr,"%s\n",msg);exit(2);}
        glAttachShader(p,s);
    }
    glLinkProgram(p);
    int ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok)exit(3);
    return p;
}
V rgb(unsigned c){return V{double(c>>16),double((c>>8)&255),double(c&255)}*(1./255);}
unsigned base[]={0x68716d,0x717154,0x58596b,0x817056,0x66737a,0x757351,0x5f5d70,0x69706a};
unsigned team[]={0x285ca4,0xa32c1f,0x69419c,0xaf3826,0x275c96,0xb34424,0x674598,0x335985};
int main(int argc,char**argv){
    if(argc<7){fprintf(stderr,"scene ID width height frames angle pitch [span]\n");return 1;}
    int id=atoi(argv[1]),W=atoi(argv[2]),H=atoi(argv[3]),frames=atoi(argv[4]);
    double start=atof(argv[5]),pitch=atof(argv[6]),span=argc>7?atof(argv[7]):(id<4?84:89);
    const int lights=frames==1?24:14,R=frames==1?1792:1024;
    SDL_Init(SDL_INIT_VIDEO);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_Window *w=SDL_CreateWindow("Aurora",0,0,W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!w||!SDL_GL_CreateContext(w)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    ifstream f("livery.frag");string fs((istreambuf_iterator<char>(f)),istreambuf_iterator<char>());
    auto depth=linkShader("#version 330\nvoid main(){}"),prog=linkShader(fs.c_str());
    unsigned vao,vbo,fb,maps,grain;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    for(int j=0;j<3;j++){glEnableVertexAttribArray(j);glVertexAttribPointer(j,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(uintptr_t)(12*j));}
    build(id);
    auto count=m.v.size();
    face({-265,-265,-.08},{265,-265,-.08},{265,265,-.08},0);
    face({-265,-265,-.08},{265,265,-.08},{-265,265,-.08},0);
    fprintf(stderr,"%s  %zu triangles\n",names[id],count/3);
    glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(Vertex),m.v.data(),GL_STATIC_DRAW);
    glGenTextures(1,&maps);glBindTexture(GL_TEXTURE_2D_ARRAY,maps);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_DEPTH_COMPONENT24,R,R,lights,0,GL_DEPTH_COMPONENT,GL_FLOAT,0);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1,&fb);glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
    glActiveTexture(GL_TEXTURE1);
    glGenTextures(1,&grain);glBindTexture(GL_TEXTURE_3D,grain);
    mt19937 gen(421);vector<uint8_t> noise(64*64*64);
    for(auto& e:noise)e=gen()%256;
    glTexImage3D(GL_TEXTURE_3D,0,GL_R8,64,64,64,0,GL_RED,GL_UNSIGNED_BYTE,noise.data());
    glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glActiveTexture(GL_TEXTURE0);
    glEnable(GL_DEPTH_TEST);glPixelStorei(GL_PACK_ALIGNMENT,1);
    vector<uint8_t> result(W*H*3);
    for(int frame=0;frame<frames;frame++){
        double t=double(frame)/frames,a=(start/360.-t)*TAU,h=pitch*TAU/360;
        double turn=frames>1?.324*sin(TAU*t):0;
        V cam={cos(a)*cos(h),sin(a)*cos(h),sin(h)},hor=Z.cross(cam).unit(),up=cam.cross(hor);
        auto vec=[](unsigned p,string k,V v){glUniform3f(glGetUniformLocation(p,k.c_str()),v.x,v.y,v.z);};
        auto axes=[&](unsigned p,V x,V y,V z,V focus,double width,double height){
            vec(p,"axisX",x);vec(p,"axisY",y);vec(p,"axisZ",z);vec(p,"focus",focus);
            glUniform1f(glGetUniformLocation(p,"turn"),turn);
            glUniform2f(glGetUniformLocation(p,"span"),width,height);
        };
        glBindFramebuffer(GL_FRAMEBUFFER,fb);glViewport(0,0,R,R);
        V l[24],x[24],y[24];
        glUseProgram(depth);
        V dir={cos(a),sin(a),0};
        for(int j=0;j<lights;j++){
            double phi=j*2.39996,b=(j-5.72)/(lights-6),s=sqrt(max(0.,1.-b*b));
            V off=hor*(cos(phi)*.14)+dir*(sin(phi)*.14);
            if(j<4)l[j]=(dir*.38-hor*.79+Z*.91+off).unit();
            else if(j<6)l[j]=(dir*(-.93)+hor*.48+Z*.64+off).unit();
            else l[j]=(dir*(cos(phi)*s)+hor*(sin(phi)*s)+Z*b).unit();
            x[j]=Z.cross(l[j]).unit();y[j]=l[j].cross(x[j]);
            axes(depth,x[j],y[j],l[j],{0,0,0},110,110);
            glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,maps,0,j);
            glClear(GL_DEPTH_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,count);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glViewport(0,0,W,H);glUseProgram(prog);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        V focus={id<4?3.:0,0,id<4?(id==3?10.:8.8):(id==6?15.:13.)};
        axes(prog,hor,up,cam,focus,span,span*H/W);
        vec(prog,"viewDir",cam);vec(prog,"paint",rgb(base[id]));vec(prog,"team",rgb(team[id]));
        glUniform1i(glGetUniformLocation(prog,"style"),id);
        glUniform1i(glGetUniformLocation(prog,"lights"),lights);
        glUniform1i(glGetUniformLocation(prog,"shadows"),0);
        glUniform1i(glGetUniformLocation(prog,"grain"),1);
        for(int j=0;j<lights;j++){
            string s="["+to_string(j)+"]";
            vec(prog,"lamp"+s,l[j]);vec(prog,"rightL"+s,x[j]);vec(prog,"upL"+s,y[j]);
        }
        glDrawArrays(GL_TRIANGLES,0,m.v.size());
        glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,result.data());
        fwrite(result.data(),1,result.size(),stdout);
    }
    return glGetError()!=GL_NO_ERROR;
}
