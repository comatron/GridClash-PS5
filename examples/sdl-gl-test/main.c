/* GridClash PS5 test: OpenGL 3.3 screen through EGL, controller and sound
 * through SDL2. Left stick moves a square, Cross plays a tone, the background
 * colour cycles. Everything is logged to gc.log in the title folder. */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <unistd.h>

static volatile int g_tone = 0;
static double g_phase = 0.0;

static void audio_cb(void *user, Uint8 *stream, int len)
{
    (void)user;
    float *out = (float *)stream;
    int frames = len / (int)(sizeof(float) * 2);
    for (int i = 0; i < frames; i++) {
        float v = 0.0f;
        if (g_tone > 0) {
            v = 0.25f * (float)sin(g_phase);
            g_phase += 2.0 * M_PI * 440.0 / 48000.0;
            if (g_phase > 2.0 * M_PI) g_phase -= 2.0 * M_PI;
            g_tone--;
        }
        out[2 * i] = v;
        out[2 * i + 1] = v;
    }
}

static void idle_forever(void)
{
    fflush(stderr);
    for (;;) sleep(1);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    fprintf(stderr, "gc: main reached\n");

    EGLDisplay dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major = 0, minor = 0;
    if (dpy == EGL_NO_DISPLAY || !eglInitialize(dpy, &major, &minor)) {
        fprintf(stderr, "gc: egl no display 0x%x\n", eglGetError());
        idle_forever();
    }
    fprintf(stderr, "gc: egl %d.%d\n", major, minor);
    eglBindAPI(EGL_OPENGL_API);
    const EGLint cfg_attr[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_NONE,
    };
    EGLConfig cfg;
    EGLint n = 0;
    if (!eglChooseConfig(dpy, cfg_attr, &cfg, 1, &n) || n < 1) {
        fprintf(stderr, "gc: egl no config 0x%x\n", eglGetError());
        idle_forever();
    }
    EGLSurface surf = eglCreateWindowSurface(dpy, cfg, 0, NULL);
    const EGLint ctx_attr[] = {
        EGL_CONTEXT_MAJOR_VERSION_KHR, 3, EGL_CONTEXT_MINOR_VERSION_KHR, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR,
        EGL_NONE,
    };
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attr);
    if (surf == EGL_NO_SURFACE || ctx == EGL_NO_CONTEXT || !eglMakeCurrent(dpy, surf, surf, ctx)) {
        fprintf(stderr, "gc: egl surface/context failed 0x%x\n", eglGetError());
        idle_forever();
    }
    EGLint w = 1920, h = 1080;
    eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
    eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
    eglSwapInterval(dpy, 1);
    fprintf(stderr, "gc: GL %s | %s | %dx%d\n", (const char *)glGetString(GL_VERSION),
            (const char *)glGetString(GL_RENDERER), w, h);

    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) != 0)
        fprintf(stderr, "gc: SDL_Init failed: %s\n", SDL_GetError());
    SDL_GameController *pad = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i) && (pad = SDL_GameControllerOpen(i))) break;
    fprintf(stderr, "gc: controller %s\n", pad ? SDL_GameControllerName(pad) : "none");

    SDL_AudioSpec want = {0}, have = {0};
    want.freq = 48000;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audio_cb;
    SDL_AudioDeviceID audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    fprintf(stderr, "gc: audio %s\n", audio ? "open" : SDL_GetError());
    if (audio) SDL_PauseAudioDevice(audio, 0);

    float x = w * 0.5f, y = h * 0.5f, t = 0.0f;
    unsigned frame = 0;
    for (;;) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_CONTROLLERDEVICEADDED && !pad) {
                pad = SDL_GameControllerOpen(ev.cdevice.which);
                fprintf(stderr, "gc: controller added %s\n", pad ? SDL_GameControllerName(pad) : "?");
            }
            if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                fprintf(stderr, "gc: button %d\n", ev.cbutton.button);
                if (ev.cbutton.button == SDL_CONTROLLER_BUTTON_A) g_tone = 48000 / 4;
            }
        }
        if (pad) {
            float ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            float ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            if (fabsf(ax) > 0.15f) x += ax * 12.0f;
            if (fabsf(ay) > 0.15f) y -= ay * 12.0f;
            if (x < 60) x = 60; if (x > w - 60) x = w - 60;
            if (y < 60) y = 60; if (y > h - 60) y = h - 60;
        }
        t += 1.0f / 60.0f;
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.15f + 0.1f * sinf(t), 0.10f, 0.35f + 0.1f * cosf(t * 0.7f), 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);
        glScissor((GLint)(x - 60), (GLint)(y - 60), 120, 120);
        glClearColor(1.0f, 0.48f, 0.0f, 1.0f); /* GridClash orange */
        glClear(GL_COLOR_BUFFER_BIT);
        eglSwapBuffers(dpy, surf);
        if (++frame % 600 == 0) fprintf(stderr, "gc: frame %u\n", frame);
    }
}
