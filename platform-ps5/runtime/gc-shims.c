/* Shims the PS5 OpenGL SDK expects (from ps5-opengl native-app/runtime_shims.c, GPL-3.0-or-later). */
void ps5_opengl_glapi_tls_context_init(void) __asm__("_ZTH23_mesa_glapi_tls_Context");
void ps5_opengl_glapi_tls_context_init(void) {}

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>

/* getentropy for Godot's random seeding: hardware RNG (RDRAND on Zen 2). */
int getentropy(void *buffer, size_t length) {
	if (length > 256) {
		errno = EIO;
		return -1;
	}
	unsigned char *out = (unsigned char *)buffer;
	size_t done = 0;
	while (done < length) {
		unsigned long long value = 0;
		int ok = 0;
		for (int tries = 0; tries < 10 && !ok; tries++) {
			ok = __builtin_ia32_rdrand64_step(&value);
		}
		if (!ok) {
			struct timespec ts;
			clock_gettime(CLOCK_MONOTONIC, &ts);
			value ^= (unsigned long long)ts.tv_nsec * 0x9E3779B97F4A7C15ull ^ (unsigned long long)ts.tv_sec;
		}
		for (int i = 0; i < 8 && done < length; i++) {
			out[done++] = (unsigned char)(value >> (8 * i));
		}
	}
	return 0;
}

/* FreeBSD kvm (swap statistics) does not exist for a title. */
void *kvm_openfiles(const char *a, const char *b, const char *c, int d, char *e) { (void)a; (void)b; (void)c; (void)d; (void)e; return NULL; }
int kvm_getswapinfo(void *k, void *s, int n, int f) { (void)k; (void)s; (void)n; (void)f; return -1; }
int kvm_close(void *k) { (void)k; return 0; }

/* Weak hooks the title must define itself (no provider among the system modules). */
void *ZSTD_trace_compress_begin(const void *c) { (void)c; return 0; }
void ZSTD_trace_compress_end(void *c, const void *t) { (void)c; (void)t; }
void *ZSTD_trace_decompress_begin(const void *d) { (void)d; return 0; }
void ZSTD_trace_decompress_end(void *c, const void *t) { (void)c; (void)t; }
/* Thread-local destructors at thread exit are skipped (registered nowhere). */
int __cxa_thread_atexit_impl(void (*dtor)(void *), void *obj, void *dso) { (void)dtor; (void)obj; (void)dso; return 0; }
