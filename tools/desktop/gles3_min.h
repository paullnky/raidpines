// Minimaler GLES3-Header für die Desktop-Testumgebung (Linux, Mesa).
// Wird im Android-Build NICHT verwendet.
#pragma once
#include <cstdint>
#include <cstddef>
typedef unsigned int GLenum; typedef unsigned char GLboolean; typedef unsigned int GLbitfield;
typedef int GLint; typedef int GLsizei; typedef unsigned int GLuint; typedef float GLfloat;
typedef char GLchar; typedef unsigned char GLubyte; typedef intptr_t GLintptr; typedef intptr_t GLsizeiptr;
typedef void GLvoid; typedef int64_t GLint64; typedef uint64_t GLuint64;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NO_ERROR 0
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_LINES 0x0001
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_STRIP 0x0005
#define GL_ZERO 0
#define GL_ONE 1
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_FRONT 0x0404
#define GL_BACK 0x0405
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_SCISSOR_TEST 0x0C11
#define GL_POLYGON_OFFSET_FILL 0x8037
#define GL_CCW 0x0901
#define GL_LESS 0x0201
#define GL_LEQUAL 0x0203
#define GL_BYTE 0x1400
#define GL_UNSIGNED_BYTE 0x1401
#define GL_SHORT 0x1402
#define GL_UNSIGNED_SHORT 0x1403
#define GL_INT 0x1404
#define GL_UNSIGNED_INT 0x1405
#define GL_FLOAT 0x1406
#define GL_RED 0x1903
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_R8 0x8229
#define GL_RGBA8 0x8058
#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_REPEAT 0x2901
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_PACK_ALIGNMENT 0x0D05
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STREAM_DRAW 0x88E0
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_FRAMEBUFFER 0x8D40
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_RENDERBUFFER 0x8D41
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_DEPTH_COMPONENT16 0x81A5
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_DEPTH24_STENCIL8 0x88F0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_COLOR 0x1800
#define GL_DEPTH 0x1801
#define GL_MAX_TEXTURE_SIZE 0x0D33
#define GL_DEPTH_COMPONENT 0x1902
#define GL_TEXTURE_COMPARE_MODE 0x884C
#define GL_TEXTURE_COMPARE_FUNC 0x884D
#define GL_COMPARE_REF_TO_TEXTURE 0x884E
#define GL_NONE 0
#define GL_TEXTURE2 0x84C2
#define GL_TEXTURE3 0x84C3
#define GL_TEXTURE4 0x84C4
#define GL_UNPACK_ROW_LENGTH 0x0CF2

extern "C" {
const GLubyte* glGetString(GLenum);
void glGetIntegerv(GLenum, GLint*);
GLenum glGetError(void);
void glViewport(GLint,GLint,GLsizei,GLsizei);
void glScissor(GLint,GLint,GLsizei,GLsizei);
void glClear(GLbitfield);
void glClearColor(GLfloat,GLfloat,GLfloat,GLfloat);
void glEnable(GLenum); void glDisable(GLenum);
void glBlendFunc(GLenum,GLenum);
void glDepthFunc(GLenum); void glDepthMask(GLboolean);
void glCullFace(GLenum); void glFrontFace(GLenum);
void glPolygonOffset(GLfloat,GLfloat);
void glColorMask(GLboolean,GLboolean,GLboolean,GLboolean);
GLuint glCreateShader(GLenum);
void glShaderSource(GLuint,GLsizei,const GLchar*const*,const GLint*);
void glCompileShader(GLuint);
void glGetShaderiv(GLuint,GLenum,GLint*);
void glGetShaderInfoLog(GLuint,GLsizei,GLsizei*,GLchar*);
GLuint glCreateProgram(void);
void glAttachShader(GLuint,GLuint);
void glLinkProgram(GLuint);
void glGetProgramiv(GLuint,GLenum,GLint*);
void glGetProgramInfoLog(GLuint,GLsizei,GLsizei*,GLchar*);
void glUseProgram(GLuint);
void glDeleteShader(GLuint); void glDeleteProgram(GLuint);
void glBindAttribLocation(GLuint,GLuint,const GLchar*);
GLint glGetUniformLocation(GLuint,const GLchar*);
void glUniform1i(GLint,GLint);
void glUniform1f(GLint,GLfloat);
void glUniform2f(GLint,GLfloat,GLfloat);
void glUniform3f(GLint,GLfloat,GLfloat,GLfloat);
void glUniform4f(GLint,GLfloat,GLfloat,GLfloat,GLfloat);
void glUniform3fv(GLint,GLsizei,const GLfloat*);
void glUniform4fv(GLint,GLsizei,const GLfloat*);
void glUniformMatrix4fv(GLint,GLsizei,GLboolean,const GLfloat*);
void glGenBuffers(GLsizei,GLuint*); void glDeleteBuffers(GLsizei,const GLuint*);
void glBindBuffer(GLenum,GLuint);
void glBufferData(GLenum,GLsizeiptr,const void*,GLenum);
void glBufferSubData(GLenum,GLintptr,GLsizeiptr,const void*);
void glGenVertexArrays(GLsizei,GLuint*); void glDeleteVertexArrays(GLsizei,const GLuint*);
void glBindVertexArray(GLuint);
void glVertexAttribPointer(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*);
void glEnableVertexAttribArray(GLuint); void glDisableVertexAttribArray(GLuint);
void glVertexAttribDivisor(GLuint,GLuint);
void glVertexAttrib4f(GLuint,GLfloat,GLfloat,GLfloat,GLfloat);
void glDrawArrays(GLenum,GLint,GLsizei);
void glDrawElements(GLenum,GLsizei,GLenum,const void*);
void glDrawElementsInstanced(GLenum,GLsizei,GLenum,const void*,GLsizei);
void glDrawArraysInstanced(GLenum,GLint,GLsizei,GLsizei);
void glGenTextures(GLsizei,GLuint*); void glDeleteTextures(GLsizei,const GLuint*);
void glBindTexture(GLenum,GLuint);
void glActiveTexture(GLenum);
void glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);
void glTexSubImage2D(GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,const void*);
void glTexParameteri(GLenum,GLenum,GLint);
void glGenerateMipmap(GLenum);
void glPixelStorei(GLenum,GLint);
void glGenFramebuffers(GLsizei,GLuint*); void glDeleteFramebuffers(GLsizei,const GLuint*);
void glBindFramebuffer(GLenum,GLuint);
void glFramebufferTexture2D(GLenum,GLenum,GLenum,GLuint,GLint);
void glGenRenderbuffers(GLsizei,GLuint*); void glDeleteRenderbuffers(GLsizei,const GLuint*);
void glBindRenderbuffer(GLenum,GLuint);
void glRenderbufferStorage(GLenum,GLenum,GLsizei,GLsizei);
void glFramebufferRenderbuffer(GLenum,GLenum,GLenum,GLuint);
GLenum glCheckFramebufferStatus(GLenum);
void glBlitFramebuffer(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum);
void glInvalidateFramebuffer(GLenum,GLsizei,const GLenum*);
void glFinish(void); void glFlush(void);
void glDrawBuffers(GLsizei,const GLenum*); void glReadBuffer(GLenum);
void glReadPixels(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*);
}
