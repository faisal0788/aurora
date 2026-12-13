// 256 by 144 quads with an indexed, shared grid for relief and wave normals.
// Four corners form the flat fallback on the economy preset.
static void drawSurface(void){
    static GLuint terrainVAO;
    enum { cols=256,rows=144,triangles=cols*rows*2 };
    GLint oldArray,oldVAO;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&oldArray);
    if(!terrainVAO){
        static float v[(cols+1)*(rows+1)][2];
        static GLushort idx[triangles*3];
        int i=0;
        for(int y=0;y<=rows;y++)for(int x=0;x<=cols;x++){
            int a=y*(cols+1)+x,b=a+cols+1;
            v[a][0]=x/(float)cols;v[a][1]=y/(float)rows;
            if(x==cols||y==rows)continue;
            idx[i++]=a;idx[i++]=b;idx[i++]=b+1;
            idx[i++]=a;idx[i++]=b+1;idx[i++]=a+1;
        }
        GLuint buffers[2];
        glGenVertexArrays(1,&terrainVAO);glBindVertexArray(terrainVAO);
        glGenBuffers(2,buffers);
        glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);glBufferData(GL_ARRAY_BUFFER,sizeof v,v,GL_STATIC_DRAW);
        glEnableClientState(GL_VERTEX_ARRAY);glVertexPointer(2,GL_FLOAT,0,0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffers[1]);glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof idx,idx,GL_STATIC_DRAW);
    }
    glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);
    if(quality&&mesh_ready){
        glBindVertexArray(terrainVAO);glDrawElements(GL_TRIANGLES,triangles*3,GL_UNSIGNED_SHORT,0);
    }else{
        glBegin(GL_QUADS);glVertex2f(0,0);glVertex2f(1,0);glVertex2f(1,1);glVertex2f(0,1);glEnd();
    }
    glBindVertexArray(oldVAO);glBindBuffer(GL_ARRAY_BUFFER,oldArray);
}
