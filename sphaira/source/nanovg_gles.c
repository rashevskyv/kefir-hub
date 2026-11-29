// Switch 2 only: the nanovg renderer through GLES3 (OunceVK's EGL), in place of deko3d.
#include <GLES3/gl3.h>
#include "nanovg.h"
#define NANOVG_GLES3_IMPLEMENTATION
#include "nanovg_gl.h"
