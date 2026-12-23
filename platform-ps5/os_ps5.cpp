/**************************************************************************/
/*  os_ps5.cpp                                                            */
/*  GridClash PS5 port: OS layer for a native PS5 homebrew title.        */
/**************************************************************************/

#include "os_ps5.h"

#include <cstdio>

#include "display_server_ps5.h"

#include "core/config/project_settings.h"
#include "core/os/main_loop.h"
#include "main/main.h"

#include <sys/stat.h>
#include <unistd.h>

void OS_PS5::initialize() {
	OS_Unix::initialize_core();

	// The title folder can be written to (logs, settings); /download0 is the
	// per-title download area when param.json grants one.
	static const char *candidates[] = { "/download0", "/app0" };
	for (const char *dir : candidates) {
		struct stat info;
		if (stat(dir, &info) == 0 && S_ISDIR(info.st_mode)) {
			data_dir = String(dir) + "/godot";
			mkdir(data_dir.utf8().get_data(), 0777);
			break;
		}
	}
	if (data_dir.is_empty()) {
		data_dir = "/app0";
	}

	AudioDriverManager::add_driver(&audio_driver);
	DisplayServerPS5::register_ps5_driver();
}

void OS_PS5::initialize_joypads() {
	joypad = memnew(JoypadPS5);
	joypad->initialize();
}

void OS_PS5::set_main_loop(MainLoop *p_main_loop) {
	main_loop = p_main_loop;
}

MainLoop *OS_PS5::get_main_loop() const {
	return main_loop;
}

void OS_PS5::delete_main_loop() {
	if (main_loop) {
		memdelete(main_loop);
	}
	main_loop = nullptr;
}

void OS_PS5::finalize() {
	delete_main_loop();
	if (joypad) {
		memdelete(joypad);
		joypad = nullptr;
	}
}

bool OS_PS5::_check_internal_feature_support(const String &p_feature) {
	return p_feature == "ps5" || p_feature == "console" || p_feature == "pc";
}

String OS_PS5::get_name() const {
	return "PS5";
}

String OS_PS5::get_data_path() const {
	return data_dir;
}

String OS_PS5::get_config_path() const {
	return data_dir;
}

String OS_PS5::get_cache_path() const {
	return data_dir + "/cache";
}

String OS_PS5::get_user_data_dir(const String &p_user_dir) const {
	return data_dir + "/" + p_user_dir;
}

Vector<String> OS_PS5::get_video_adapter_driver_info() const {
	return Vector<String>();
}

void OS_PS5::run() {
	if (!main_loop) {
		return;
	}
	main_loop->initialize();
	uint64_t fps_t = OS::get_ticks_msec();
	uint64_t frames = 0;
	while (true) {
		frames++;
		uint64_t now = OS::get_ticks_msec();
		if (now - fps_t >= 5000) {
			fprintf(stderr, "ps5: %.1f fps\n", frames * 1000.0 / double(now - fps_t));
			fflush(stderr);
			fps_t = now;
			frames = 0;
		}
		DisplayServer::get_singleton()->process_events();
		if (joypad) {
			joypad->process_events();
		}
		if (Main::iteration()) {
			break;
		}
	}
	main_loop->finalize();
}

OS_PS5::OS_PS5() {
}
