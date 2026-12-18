#pragma once
// The PS5 OpenGL SDK links EGL statically.
#define KHRONOS_STATIC 1
#include <EGL/egl.h> // IWYU pragma: export.
#include <EGL/eglext.h> // IWYU pragma: export.
#undef KHRONOS_STATIC
