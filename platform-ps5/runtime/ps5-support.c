/* GridClash PS5 test: log file in the title folder and heap size.
   Pattern taken from the SuperTuxKart PS5 port (GPL-3.0-or-later). */
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

const size_t ps5_opengl_heap_size = 512u * 1024u * 1024u;
const int ps5_opengl_heap_zero_fill = 0;
int ps5_log_ready = 0;

static const char *const LOG_DIRS[] = {
    "/app0", "/system_ex/app/PPSA97303", "/mnt/sandbox/PPSA97303_000/app0",
};

__attribute__((constructor(101))) static void ps5_open_log(void)
{
    char path[256];
    for (size_t i = 0; i < sizeof(LOG_DIRS) / sizeof(LOG_DIRS[0]); i++) {
        struct stat info;
        snprintf(path, sizeof(path), "%s/eboot.bin", LOG_DIRS[i]);
        if (stat(path, &info) != 0) continue;
        snprintf(path, sizeof(path), "%s/godot.log", LOG_DIRS[i]);
        if (!freopen(path, "w", stderr)) continue;
        setvbuf(stderr, NULL, _IOLBF, 0);
        stdout = stderr;
        if (fileno(stderr) != 1) dup2(fileno(stderr), 1);
        if (fileno(stderr) != 2) dup2(fileno(stderr), 2);
        fprintf(stderr, "gc: log opened at %s\n", path);
        ps5_log_ready = 1;
        return;
    }
}

unsigned ps5_printed_lines(void);
void ps5_log_memory(void) {}
