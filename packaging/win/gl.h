#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#undef near
#undef far
#define glActiveTexture auActiveTexture
#define glBlendEquation auBlendEquation
/* Windows exports GL 1.1. Resolve the remaining entry points for the
 * current SDL context, including after a fullscreen mode change. */
static PFNGLUNIFORMMATRIX4FVPROC auMatrix;
#define glUniformMatrix4fv auMatrix
static PFNGLACTIVETEXTUREPROC glActiveTexture;
static PFNGLBLENDEQUATIONPROC glBlendEquation;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLBINDATTRIBLOCATIONPROC glBindAttribLocation;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer;
static PFNGLBINDRENDERBUFFERPROC glBindRenderbuffer;
static PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLBUFFERSUBDATAPROC glBufferSubData;
static PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLDELETEPROGRAMPROC glDeleteProgram;
static PFNGLDELETESHADERPROC glDeleteShader;
static PFNGLDRAWBUFFERSPROC glDrawBuffers;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
static PFNGLFRAMEBUFFERRENDERBUFFERPROC glFramebufferRenderbuffer;
static PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D;
static PFNGLGENBUFFERSPROC glGenBuffers;
static PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers;
static PFNGLGENRENDERBUFFERSPROC glGenRenderbuffers;
static PFNGLGENVERTEXARRAYSPROC glGenVertexArrays;
static PFNGLGENERATEMIPMAPPROC glGenerateMipmap;
static PFNGLGETBUFFERPARAMETERIVPROC glGetBufferParameteriv;
static PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLRENDERBUFFERSTORAGEPROC glRenderbufferStorage;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLUNIFORM1FPROC glUniform1f;
static PFNGLUNIFORM1IPROC glUniform1i;
static PFNGLUNIFORM2FPROC glUniform2f;
static PFNGLUNIFORM3FPROC glUniform3f;
static PFNGLUNIFORM4FPROC glUniform4f;
static PFNGLUNIFORM4FVPROC glUniform4fv;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
static int auroraGL(void) {
    static SDL_GLContext loaded;
    SDL_GLContext now=SDL_GL_GetCurrentContext();
    if (!now) return 0;
    if (loaded==now) return 1;
#define LOAD(name) if (!(name=(__typeof__(name))SDL_GL_GetProcAddress(#name))) { SDL_Log("Missing OpenGL function " #name); return 0; }
    if (!(auMatrix=(PFNGLUNIFORMMATRIX4FVPROC)SDL_GL_GetProcAddress("glUniformMatrix4fv"))) return 0;
    LOAD(glActiveTexture)
    LOAD(glBlendEquation)
    LOAD(glAttachShader)
    LOAD(glBindAttribLocation)
    LOAD(glBindBuffer)
    LOAD(glBindFramebuffer)
    LOAD(glBindRenderbuffer)
    LOAD(glBindVertexArray)
    LOAD(glBufferData)
    LOAD(glBufferSubData)
    LOAD(glCheckFramebufferStatus)
    LOAD(glCompileShader)
    LOAD(glCreateProgram)
    LOAD(glCreateShader)
    LOAD(glDeleteProgram)
    LOAD(glDeleteShader)
    LOAD(glDrawBuffers)
    LOAD(glEnableVertexAttribArray)
    LOAD(glFramebufferRenderbuffer)
    LOAD(glFramebufferTexture2D)
    LOAD(glGenBuffers)
    LOAD(glGenFramebuffers)
    LOAD(glGenRenderbuffers)
    LOAD(glGenVertexArrays)
    LOAD(glGenerateMipmap)
    LOAD(glGetBufferParameteriv)
    LOAD(glGetProgramInfoLog)
    LOAD(glGetProgramiv)
    LOAD(glGetShaderInfoLog)
    LOAD(glGetShaderiv)
    LOAD(glGetUniformLocation)
    LOAD(glLinkProgram)
    LOAD(glRenderbufferStorage)
    LOAD(glShaderSource)
    LOAD(glUniform1f)
    LOAD(glUniform1i)
    LOAD(glUniform2f)
    LOAD(glUniform3f)
    LOAD(glUniform4f)
    LOAD(glUniform4fv)
    LOAD(glUseProgram)
    LOAD(glVertexAttribPointer)
#undef LOAD
    loaded=now;
    return 1;
}
