/**************************************************************************/
/*  godot_ps5.cpp                                                         */
/*  GridClash PS5 port: entry point of the native title.                 */
/**************************************************************************/

#include "os_ps5.h"

#include "main/main.h"

#include <cstdio>
#include <unistd.h>

int main(int argc, char *argv[]) {
	fprintf(stderr, "ps5: godot main reached\n");
	OS_PS5 os;

	// A title gets no useful argv; the game data always sits next to eboot.bin.
	char arg0[] = "/app0/eboot.bin";
	char arg1[] = "--main-pack";
	char arg2[] = "/app0/game.pck";
	char *args[] = { arg1, arg2 };
	Error err = Main::setup(arg0, 2, args);
	fprintf(stderr, "ps5: Main::setup -> %d\n", (int)err);
	if (err == OK && Main::start() == EXIT_SUCCESS) {
		fprintf(stderr, "ps5: running\n");
		os.run();
	}
	Main::cleanup();
	fprintf(stderr, "ps5: finished, idling\n");
	fflush(stderr);
	// Returning from main ends a title badly; wait for the system to close it.
	for (;;) {
		sleep(1);
	}
}
