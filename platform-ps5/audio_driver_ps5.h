/**************************************************************************/
/*  audio_driver_ps5.h                                                    */
/*  GridClash PS5 port: audio output through SDL2 (PS5 audio driver).    */
/**************************************************************************/

#pragma once

#include "core/os/mutex.h"
#include "core/templates/vector.h"
#include "servers/audio/audio_server.h"

#include <SDL2/SDL.h>

class AudioDriverPS5 : public AudioDriver {
	SDL_AudioDeviceID device = 0;
	int mix_rate = 48000;
	int buffer_frames = 512;
	Vector<int32_t> mix_buffer;
	Mutex mutex;

	static void _audio_callback(void *p_user, Uint8 *p_stream, int p_len);

public:
	const char *get_name() const override { return "PS5"; }
	Error init() override;
	void start() override;
	int get_mix_rate() const override { return mix_rate; }
	SpeakerMode get_speaker_mode() const override { return SPEAKER_MODE_STEREO; }
	float get_latency() override { return float(buffer_frames) / float(mix_rate); }
	void lock() override;
	void unlock() override;
	void finish() override;
};
