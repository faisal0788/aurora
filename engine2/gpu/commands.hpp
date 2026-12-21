#pragma once
// The scene authoring code can target the new backend without keeping a
// second copy of camera math, mesh construction, or material binding code.
// Only scalar declarations from the compatibility headers are used here.
#include <SDL3/SDL_opengl.h>

namespace tide::gpu {
void viewportSize(int w, int h);
void resetCommands();
GLuint createShader(const char *vertex, const char *fragment);

namespace cmd {
using Proc = void (*)();
Proc getProcAddress(const char *name);
bool extensionSupported(const char *name);
void Enable(GLenum);
void Disable(GLenum);
void EnableClientState(GLenum);
void DisableClientState(GLenum);
void DrawArrays(GLenum, GLint, GLsizei);
void DrawElements(GLenum, GLsizei, GLenum, const void *);
void VertexPointer(GLint, GLenum, GLsizei, const void *);
void NormalPointer(GLenum, GLsizei, const void *);
void ColorPointer(GLint, GLenum, GLsizei, const void *);
void Begin(GLenum);
void End();
void TexCoord2i(GLint, GLint);
void Vertex2f(GLfloat, GLfloat);
void Vertex2i(GLint, GLint);
void Color4f(GLfloat, GLfloat, GLfloat, GLfloat);
void MatrixMode(GLenum);
void LoadIdentity();
void MultMatrixf(const GLfloat *);
void LoadMatrixf(const GLfloat *);
void Ortho(GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble);
void Rotatef(GLfloat, GLfloat, GLfloat, GLfloat);
void Translatef(GLfloat, GLfloat, GLfloat);
void Scalef(GLfloat, GLfloat, GLfloat);
void PushMatrix();
void PopMatrix();
void PushAttrib(GLbitfield);
void PopAttrib();
void Viewport(GLint, GLint, GLsizei, GLsizei);
void Scissor(GLint, GLint, GLsizei, GLsizei);
void BlendFunc(GLenum, GLenum);
void DepthFunc(GLenum);
void DepthMask(GLboolean);
void DepthRange(GLdouble, GLdouble);
void PolygonOffset(GLfloat, GLfloat);
void AlphaFunc(GLenum, GLclampf);
void ColorMask(GLboolean, GLboolean, GLboolean, GLboolean);
void StencilFunc(GLenum, GLint, GLuint);
void StencilOp(GLenum, GLenum, GLenum);
void ClipPlane(GLenum, const GLdouble *);
void ClearColor(GLfloat, GLfloat, GLfloat, GLfloat);
void ClearDepth(GLclampd);
void Clear(GLbitfield);
void Finish();
void GenTextures(GLsizei, GLuint *);
void DeleteTextures(GLsizei, const GLuint *);
void BindTexture(GLenum, GLuint);
void TexParameteri(GLenum, GLenum, GLint);
void TexParameterf(GLenum, GLenum, GLfloat);
void TexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
void TexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
void CopyTexImage2D(GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLsizei, GLint);
void DrawBuffer(GLenum);
void ReadBuffer(GLenum);
void ReadPixels(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
GLuint GenLists(GLsizei);
void NewList(GLuint, GLenum);
void EndList();
void CallList(GLuint);
void DeleteLists(GLuint, GLsizei);
void GetIntegerv(GLenum, GLint *);
void GetFloatv(GLenum, GLfloat *);
const GLubyte *GetString(GLenum);
GLenum GetError();
} // namespace cmd
} // namespace tide::gpu

#ifndef TIDE_COMMAND_IMPLEMENTATION
#define SDL_GL_GetProcAddress ::tide::gpu::cmd::getProcAddress
#define SDL_GL_ExtensionSupported ::tide::gpu::cmd::extensionSupported
#define glEnable ::tide::gpu::cmd::Enable
#define glDisable ::tide::gpu::cmd::Disable
#define glEnableClientState ::tide::gpu::cmd::EnableClientState
#define glDisableClientState ::tide::gpu::cmd::DisableClientState
#define glDrawArrays ::tide::gpu::cmd::DrawArrays
#define glDrawElements ::tide::gpu::cmd::DrawElements
#define glVertexPointer ::tide::gpu::cmd::VertexPointer
#define glNormalPointer ::tide::gpu::cmd::NormalPointer
#define glColorPointer ::tide::gpu::cmd::ColorPointer
#define glBegin ::tide::gpu::cmd::Begin
#define glEnd ::tide::gpu::cmd::End
#define glTexCoord2i ::tide::gpu::cmd::TexCoord2i
#define glVertex2f ::tide::gpu::cmd::Vertex2f
#define glVertex2i ::tide::gpu::cmd::Vertex2i
#define glColor4f ::tide::gpu::cmd::Color4f
#define glMatrixMode ::tide::gpu::cmd::MatrixMode
#define glLoadIdentity ::tide::gpu::cmd::LoadIdentity
#define glMultMatrixf ::tide::gpu::cmd::MultMatrixf
#define glLoadMatrixf ::tide::gpu::cmd::LoadMatrixf
#define glOrtho ::tide::gpu::cmd::Ortho
#define glRotatef ::tide::gpu::cmd::Rotatef
#define glTranslatef ::tide::gpu::cmd::Translatef
#define glScalef ::tide::gpu::cmd::Scalef
#define glPushMatrix ::tide::gpu::cmd::PushMatrix
#define glPopMatrix ::tide::gpu::cmd::PopMatrix
#define glPushAttrib ::tide::gpu::cmd::PushAttrib
#define glPopAttrib ::tide::gpu::cmd::PopAttrib
#define glViewport ::tide::gpu::cmd::Viewport
#define glScissor ::tide::gpu::cmd::Scissor
#define glBlendFunc ::tide::gpu::cmd::BlendFunc
#define glDepthFunc ::tide::gpu::cmd::DepthFunc
#define glDepthMask ::tide::gpu::cmd::DepthMask
#define glDepthRange ::tide::gpu::cmd::DepthRange
#define glPolygonOffset ::tide::gpu::cmd::PolygonOffset
#define glAlphaFunc ::tide::gpu::cmd::AlphaFunc
#define glColorMask ::tide::gpu::cmd::ColorMask
#define glStencilFunc ::tide::gpu::cmd::StencilFunc
#define glStencilOp ::tide::gpu::cmd::StencilOp
#define glClipPlane ::tide::gpu::cmd::ClipPlane
#define glClearColor ::tide::gpu::cmd::ClearColor
#define glClearDepth ::tide::gpu::cmd::ClearDepth
#define glClear ::tide::gpu::cmd::Clear
#define glFinish ::tide::gpu::cmd::Finish
#define glGenTextures ::tide::gpu::cmd::GenTextures
#define glDeleteTextures ::tide::gpu::cmd::DeleteTextures
#define glBindTexture ::tide::gpu::cmd::BindTexture
#define glTexParameteri ::tide::gpu::cmd::TexParameteri
#define glTexParameterf ::tide::gpu::cmd::TexParameterf
#define glTexImage2D ::tide::gpu::cmd::TexImage2D
#define glTexSubImage2D ::tide::gpu::cmd::TexSubImage2D
#define glCopyTexImage2D ::tide::gpu::cmd::CopyTexImage2D
#define glDrawBuffer ::tide::gpu::cmd::DrawBuffer
#define glReadBuffer ::tide::gpu::cmd::ReadBuffer
#define glReadPixels ::tide::gpu::cmd::ReadPixels
#define glGenLists ::tide::gpu::cmd::GenLists
#define glNewList ::tide::gpu::cmd::NewList
#define glEndList ::tide::gpu::cmd::EndList
#define glCallList ::tide::gpu::cmd::CallList
#define glDeleteLists ::tide::gpu::cmd::DeleteLists
#define glGetIntegerv ::tide::gpu::cmd::GetIntegerv
#define glGetFloatv ::tide::gpu::cmd::GetFloatv
#define glGetString ::tide::gpu::cmd::GetString
#define glGetError ::tide::gpu::cmd::GetError
#endif
