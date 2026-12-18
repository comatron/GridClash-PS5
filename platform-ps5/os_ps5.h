/**************************************************************************/
/*  os_ps5.h                                                              */
/*  GridClash PS5 port: OS layer for a native PS5 homebrew title.        */
/**************************************************************************/

#pragma once

#include "audio_driver_ps5.h"
#include "joypad_ps5.h"

#include "drivers/unix/os_unix.h"
#include "servers/audio/audio_server.h"

class OS_PS5 : public OS_Unix {
	MainLoop *main_loop = nullptr;
	AudioDriverPS5 audio_driver;
	JoypadPS5 *joypad = nullptr;
	String data_dir;

protected:
	void initialize() override;
	void set_main_loop(MainLoop *p_main_loop) override;
	void delete_main_loop() override;
	void finalize() override;
	bool _check_internal_feature_support(const String &p_feature) override;

public:
	void initialize_joypads() override;
	JoypadPS5 *get_joypad() { return joypad; }

	MainLoop *get_main_loop() const override;
	String get_name() const override;
	String get_distribution_name() const override { return "PS5"; }
	String get_version() const override { return ""; }

	String get_data_path() const override;
	String get_config_path() const override;
	String get_cache_path() const override;
	String get_user_data_dir(const String &p_user_dir) const override;
	bool is_userfs_persistent() const override { return true; }
	String get_executable_path() const override { return "/app0/eboot.bin"; }
	Error shell_open(const String &p_uri) override { return ERR_UNAVAILABLE; }
	Vector<String> get_video_adapter_driver_info() const override;
	int get_processor_count() const override { return 6; }

	void run();

	OS_PS5();
};
