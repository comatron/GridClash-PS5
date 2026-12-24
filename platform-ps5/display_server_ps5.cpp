/**************************************************************************/
/*  display_server_ps5.cpp                                                */
/*  GridClash PS5 port: fullscreen OpenGL 3.3 display through EGL.       */
/*  Based on Godot's headless display server (MIT).                      */
/**************************************************************************/

#include "display_server_ps5.h"

#include "core/input/input.h"
#include "core/os/os.h"
#include "core/input/input_event.h"
#ifdef GLES3_ENABLED
#include "drivers/gles3/rasterizer_gles3.h"
#endif
#ifdef VULKAN_ENABLED
extern "C" int sceSystemServiceHideSplashScreen(void);
#include "rendering_context_driver_vulkan_ps5.h"
#include "servers/rendering/renderer_rd/renderer_compositor_rd.h"
#include "servers/rendering/rendering_device.h"
#endif
#include "servers/display/native_menu.h"

#include <cstdio>
#include <cstring>

DisplayServer *DisplayServerPS5::create_func(const String &p_rendering_driver, DisplayServerEnums::WindowMode p_mode, DisplayServerEnums::VSyncMode p_vsync_mode, uint32_t p_flags, const Vector2i *p_position, const Vector2i &p_resolution, int p_screen, DisplayServerEnums::Context p_context, int64_t p_parent_window, Error &r_error) {
	DisplayServerPS5 *ds = memnew(DisplayServerPS5(p_rendering_driver, p_vsync_mode, r_error));
	if (r_error != OK) {
		memdelete(ds);
		return nullptr;
	}
	return ds;
}

void DisplayServerPS5::register_ps5_driver() {
	register_create_function("PS5", create_func, get_rendering_drivers_func);
}

bool DisplayServerPS5::_init_egl() {
#ifndef GLES3_ENABLED
	return false;
#else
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
#endif
}

void DisplayServerPS5::window_set_vsync_mode(DisplayServerEnums::VSyncMode p_vsync_mode, DisplayServerEnums::WindowID p_window) {
#ifdef VULKAN_ENABLED
	if (rendering_context) {
		rendering_context->window_set_vsync_mode(p_window, p_vsync_mode);
		return;
	}
#endif
#ifdef GLES3_ENABLED
	if (egl_display != EGL_NO_DISPLAY) {
		eglSwapInterval(egl_display, p_vsync_mode == DisplayServerEnums::VSYNC_DISABLED ? 0 : 1);
	}
#endif
}

uint64_t ps5_swap_usec = 0;

void DisplayServerPS5::swap_buffers() {
#ifdef GLES3_ENABLED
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
#endif
}

void DisplayServerPS5::_dispatch_input_events(const Ref<InputEvent> &p_event) {
	static_cast<DisplayServerPS5 *>(get_singleton())->_dispatch_input_event(p_event);
}

void DisplayServerPS5::_dispatch_input_event(const Ref<InputEvent> &p_event) {
	if (input_event_callback.is_valid()) {
		input_event_callback.call(p_event);
	}
}

// ---------------------------------------------------------------- System keyboard (IME dialog)
// Struct layout and call order as in ProsperoStore's ime.cpp (tested on PS5).
struct PS5ImeParam {
	int32_t user_id, type;
	uint64_t supported_languages;
	int32_t enter_label, input_method;
	void *filter;
	uint32_t option, max_text_length;
	char16_t *input_text_buffer;
	float pos_x, pos_y;
	int32_t horizontal_alignment, vertical_alignment;
	const char16_t *placeholder, *title;
	int8_t reserved[16];
};
struct PS5ImeResult {
	int32_t outcome;
	int8_t reserved[12];
};
static_assert(sizeof(PS5ImeParam) == 96, "IME param layout");

extern "C" {
int sceCommonDialogInitialize();
int sceImeDialogAbort();
int sceImeDialogGetResult(PS5ImeResult *result);
int sceImeDialogGetStatus();
int sceImeDialogInit(const PS5ImeParam *param, const void *extended);
int sceImeDialogTerm();
int sceSysmoduleLoadModule(uint16_t module_id);
int sceUserServiceGetForegroundUser(int32_t *user_id);
}

void DisplayServerPS5::virtual_keyboard_show(const String &p_existing_text, const Rect2 &p_screen_rect, DisplayServerEnums::VirtualKeyboardType p_type, int p_max_length, int p_cursor_start, int p_cursor_end) {
	if (ime_active) {
		return;
	}
	if (!ime_loaded) {
		const int init = sceCommonDialogInitialize();
		if (init < 0 && (uint32_t)init != 0x80b80002u) {
			fprintf(stderr, "ps5: CommonDialog init failed 0x%x\n", (unsigned)init);
			return;
		}
		if (sceSysmoduleLoadModule(0x0096) < 0) {
			fprintf(stderr, "ps5: IME module load failed\n");
			return;
		}
		ime_loaded = true;
	}
	PS5ImeParam param = {};
	if (sceUserServiceGetForegroundUser(&param.user_id) < 0) {
		return;
	}
	const int cap = int(sizeof(ime_buffer) / sizeof(ime_buffer[0])) - 1;
	const int max_len = (p_max_length > 0 && p_max_length < cap) ? p_max_length : cap;
	Char16String text = p_existing_text.utf16();
	memset(ime_buffer, 0, sizeof(ime_buffer));
	for (int i = 0; i < text.length() && i < max_len; i++) {
		ime_buffer[i] = text[i];
	}
	const char *title = "GridClash";
	for (int i = 0; title[i]; i++) {
		ime_title[i] = title[i];
	}
	param.enter_label = 0;
	param.max_text_length = (uint32_t)max_len;
	param.input_text_buffer = ime_buffer;
	param.horizontal_alignment = 1;
	param.vertical_alignment = 1;
	param.placeholder = ime_title;
	param.title = ime_title;
	const int r = sceImeDialogInit(&param, nullptr);
	if (r != 0) {
		fprintf(stderr, "ps5: IME open failed 0x%x\n", (unsigned)r);
		return;
	}
	ime_active = true;
	ime_started = OS::get_singleton()->get_ticks_msec();
}

void DisplayServerPS5::virtual_keyboard_hide() {
	// The dialog closes itself on OK/Cancel; aborting here would also fire when the
	// text field merely loses focus while the system keyboard is up.
}

void DisplayServerPS5::_send_key(Key p_key, bool p_ctrl) {
	for (int pressed = 1; pressed >= 0; pressed--) {
		Ref<InputEventKey> ev;
		ev.instantiate();
		ev->set_keycode(p_key);
		ev->set_physical_keycode(p_key);
		ev->set_ctrl_pressed(p_ctrl);
		ev->set_pressed(pressed == 1);
		Input::get_singleton()->parse_input_event(ev);
	}
}

void DisplayServerPS5::_ime_poll() {
	if (!ime_active) {
		return;
	}
	const int status = sceImeDialogGetStatus();
	if (status == 1 || (status == 0 && OS::get_singleton()->get_ticks_msec() - ime_started < 1000)) {
		return; // still open
	}
	bool accepted = false;
	if (status == 2) {
		PS5ImeResult result = {};
		if (sceImeDialogGetResult(&result) >= 0) {
			accepted = result.outcome == 0;
		}
	}
	if (sceImeDialogTerm() < 0) {
		return; // the system still owns the dialog
	}
	ime_active = false;
	if (!accepted) {
		return;
	}
	String text = String::utf16(ime_buffer);
	// The focused LineEdit takes the whole text (_set_text), then Enter confirms it.
	if (input_text_callback.is_valid()) {
		input_text_callback.call(text, true);
	}
	_send_key(Key::ENTER);
}

void DisplayServerPS5::process_events() {
	// Hide the system splash only after a few frames are on screen (the loading screen),
	// so the player never sees a black screen while shaders compile.
	static int frames_seen = 0;
	if (frames_seen < 4 && ++frames_seen == 4) {
		unsigned r = (unsigned)sceSystemServiceHideSplashScreen();
		fprintf(stderr, "ps5-vk: splash hidden at %llu ms (%08x)\n", (unsigned long long)OS::get_singleton()->get_ticks_msec(), r);
	}
	_ime_poll();
	Input::get_singleton()->flush_buffered_events();
}

bool DisplayServerPS5::_init_vulkan(DisplayServerEnums::VSyncMode p_vsync_mode) {
#ifdef VULKAN_ENABLED
	rendering_context = memnew(RenderingContextDriverVulkanPS5);
	if (rendering_context->initialize() != OK) {
		fprintf(stderr, "ps5-vk: context initialize failed\n");
		memdelete(rendering_context);
		rendering_context = nullptr;
		return false;
	}
	int dummy = 0;
	if (rendering_context->window_create(DisplayServerEnums::MAIN_WINDOW_ID, &dummy) != OK) {
		fprintf(stderr, "ps5-vk: window_create failed\n");
		memdelete(rendering_context);
		rendering_context = nullptr;
		return false;
	}
	rendering_context->window_set_size(DisplayServerEnums::MAIN_WINDOW_ID, screen_size.width, screen_size.height);
	rendering_context->window_set_vsync_mode(DisplayServerEnums::MAIN_WINDOW_ID, p_vsync_mode);
	rendering_device = memnew(RenderingDevice);
	if (rendering_device->initialize(rendering_context, DisplayServerEnums::MAIN_WINDOW_ID) != OK) {
		fprintf(stderr, "ps5-vk: rendering device initialize failed\n");
		memdelete(rendering_device);
		rendering_device = nullptr;
		memdelete(rendering_context);
		rendering_context = nullptr;
		return false;
	}
	rendering_device->screen_create(DisplayServerEnums::MAIN_WINDOW_ID);
	RendererCompositorRD::make_current();
	// The system splash stays up while Godot compiles its shaders (slow on the very first start);
	// it is hidden in process_events() once the first frames have been drawn.
	fprintf(stderr, "ps5-vk: Vulkan rendering device ready at %llu ms\n", (unsigned long long)OS::get_singleton()->get_ticks_msec());
	return true;
#else
	return false;
#endif
}

DisplayServerPS5::DisplayServerPS5(const String &p_rendering_driver, DisplayServerEnums::VSyncMode p_vsync_mode, Error &r_error) {
	use_vulkan = false;
	if (p_rendering_driver == "vulkan") {
		use_vulkan = _init_vulkan(p_vsync_mode);
		if (!use_vulkan) {
			fprintf(stderr, "ps5: Vulkan failed, falling back to OpenGL\n");
		}
	}
	if (use_vulkan) {
		r_error = OK;
	} else {
		r_error = _init_egl() ? OK : ERR_UNAVAILABLE;
#ifdef GLES3_ENABLED
		if (r_error == OK) {
			RasterizerGLES3::make_current(true);
		}
#endif
	}
	native_menu = memnew(NativeMenu);
	Input::get_singleton()->set_event_dispatch_function(_dispatch_input_events);
}

DisplayServerPS5::~DisplayServerPS5() {
#ifdef VULKAN_ENABLED
	if (rendering_device) {
		rendering_device->screen_free(DisplayServerEnums::MAIN_WINDOW_ID);
		memdelete(rendering_device);
		rendering_device = nullptr;
	}
	if (rendering_context) {
		rendering_context->window_destroy(DisplayServerEnums::MAIN_WINDOW_ID);
		memdelete(rendering_context);
		rendering_context = nullptr;
	}
#endif
	if (native_menu) {
		memdelete(native_menu);
		native_menu = nullptr;
	}
}
