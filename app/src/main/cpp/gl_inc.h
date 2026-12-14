// Raidpines - OpenGL ES 3.0 Einbindung
#pragma once
#ifdef __ANDROID__
  #include <GLES3/gl3.h>
  #include <GLES2/gl2ext.h>
  #include <EGL/egl.h>
#else
  // Desktop-Testumgebung (nur für Entwicklung / Screenshots)
  #include "gles3_min.h"   // liegt in tools/desktop (Include-Pfad im Desktop-Build)
#endif

#ifndef GL_TIME_ELAPSED_EXT
#define GL_TIME_ELAPSED_EXT 0x88BF
#endif
#ifndef GL_QUERY_RESULT_EXT
#define GL_QUERY_RESULT_EXT 0x8866
#endif
#ifndef GL_QUERY_RESULT_AVAILABLE_EXT
#define GL_QUERY_RESULT_AVAILABLE_EXT 0x8867
#endif
#ifndef GL_GPU_DISJOINT_EXT
#define GL_GPU_DISJOINT_EXT 0x8FBB
#endif
