/**************************************************************************/
/*  display_server_ps5.cpp                                                */
/*  GridClash PS5 port: fullscreen OpenGL 3.3 display through EGL.       */
/*  Based on Godot's headless display server (MIT).                      */
/**************************************************************************/

#include "display_server_ps5.h"

#include "core/input/input.h"
#include "core/os/os.h"
#include "core/input/input_event.h"
#include "drivers/gles3/rasterizer_gles3.h"
#include "servers/display/native_menu.h"

#include <cstdio>
#include <cstring>

DisplayServer *DisplayServerPS5::create_func(const String &p_rendering_driver, DisplayServerEnums::WindowMode p_mode, DisplayServerEnums::VSyncMode p_vsync_mode, uint32_t p_flags, const Vector2i *p_position, const Vector2i &p_resolution, int p_screen, DisplayServerEnums::Context p_context, int64_t p_parent_window, Error &r_error) {
	DisplayServerPS5 *ds = memnew(DisplayServerPS5(r_error));
	if (r_error != OK) {
		memdelete(ds);
		return nullptr;
	}
	RasterizerGLES3::make_current(true);
	return ds;
}

void DisplayServerPS5::register_ps5_driver() {
	register_create_function("PS5", create_func, get_rendering_drivers_func);
}

bool DisplayServerPS5::_init_egl() {
	egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	EGLint major = 0, minor = 0;
	if (egl_display == EGL_NO_DISPLAY || !eglInitialize(egl_display, &major, &minor)) {
		fprintf(stderr, "ps5: egl no display 0x%x\n", eglGetError());
		return false;
	}
	eglBindAPI(EGL_OPENGL_API);
	const EGLint with_depth[] = {
		EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
		EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE
	};
	const EGLint without_depth[] = {
		EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE
	};
	EGLConfig config;
	EGLint count = 0;
	if (!eglChooseConfig(egl_display, with_depth, &config, 1, &count) || count < 1) {
		if (!eglChooseConfig(egl_display, without_depth, &config, 1, &count) || count < 1) {
			fprintf(stderr, "ps5: egl no config 0x%x\n", eglGetError());
			return false;
		}
	}
	egl_surface = eglCreateWindowSurface(egl_display, config, 0, nullptr);
	const EGLint ctx_attr[] = {
		EGL_CONTEXT_MAJOR_VERSION_KHR, 3, EGL_CONTEXT_MINOR_VERSION_KHR, 3,
		EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR, EGL_NONE
	};
	egl_context = eglCreateContext(egl_display, config, EGL_NO_CONTEXT, ctx_attr);
	if (egl_surface == EGL_NO_SURFACE || egl_context == EGL_NO_CONTEXT ||
			!eglMakeCurrent(egl_display, egl_surface, egl_surface, egl_context)) {
		fprintf(stderr, "ps5: egl surface/context failed 0x%x\n", eglGetError());
		return false;
	}
	EGLint w = 1920, h = 1080;
	eglQuerySurface(egl_display, egl_surface, EGL_WIDTH, &w);
	eglQuerySurface(egl_display, egl_surface, EGL_HEIGHT, &h);
	screen_size = Size2i(w, h);
	eglSwapInterval(egl_display, 1);
	fprintf(stderr, "ps5: EGL %d.%d, surface %dx%d\n", major, minor, w, h);
	return true;
}

void DisplayServerPS5::window_set_vsync_mode(DisplayServerEnums::VSyncMode p_vsync_mode, DisplayServerEnums::WindowID p_window) {
	if (egl_display != EGL_NO_DISPLAY) {
		eglSwapInterval(egl_display, p_vsync_mode == DisplayServerEnums::VSYNC_DISABLED ? 0 : 1);
	}
}

uint64_t ps5_swap_usec = 0;

void DisplayServerPS5::swap_buffers() {
	if (egl_surface != EGL_NO_SURFACE) {
		uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		eglSwapBuffers(egl_display, egl_surface);
		ps5_swap_usec += OS::get_singleton()->get_ticks_usec() - t0;
		static bool ext_logged = false;
		if (!ext_logged) {
			ext_logged = true;
			// Which compressed texture formats the driver offers (diagnostics).
			typedef const unsigned char *(*GetStringi)(unsigned int, unsigned int);
			typedef void (*GetIntegerv)(unsigned int, int *);
			GetStringi gsi = (GetStringi)eglGetProcAddress("glGetStringi");
			GetIntegerv giv = (GetIntegerv)eglGetProcAddress("glGetIntegerv");
			int n = 0;
			if (giv) {
				giv(0x821D /* GL_NUM_EXTENSIONS */, &n);
			}
			fprintf(stderr, "ps5: %d GL extensions:", n);
			for (int i = 0; gsi && i < n; i++) {
				const char *e = (const char *)gsi(0x1F03 /* GL_EXTENSIONS */, i);
				if (e && (strstr(e, "compression") || strstr(e, "s3tc") || strstr(e, "rgtc") || strstr(e, "bptc") || strstr(e, "etc") || strstr(e, "astc") || strstr(e, "buffer_storage") || strstr(e, "map_buffer"))) {
					fprintf(stderr, " %s", e);
				}
			}
			fprintf(stderr, "\n");
		}
	}
}

void DisplayServerPS5::_dispatch_input_events(const Ref<InputEvent> &p_event) {
	static_cast<DisplayServerPS5 *>(get_singleton())->_dispatch_input_event(p_event);
}

void DisplayServerPS5::_dispatch_input_event(const Ref<InputEvent> &p_event) {
	if (input_event_callback.is_valid()) {
		input_event_callback.call(p_event);
	}
}

void DisplayServerPS5::process_events() {
	Input::get_singleton()->flush_buffered_events();
}

DisplayServerPS5::DisplayServerPS5(Error &r_error) {
	r_error = _init_egl() ? OK : ERR_UNAVAILABLE;
	native_menu = memnew(NativeMenu);
	Input::get_singleton()->set_event_dispatch_function(_dispatch_input_events);
}

DisplayServerPS5::~DisplayServerPS5() {
	if (native_menu) {
		memdelete(native_menu);
		native_menu = nullptr;
	}
}
