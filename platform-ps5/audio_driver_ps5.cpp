/**************************************************************************/
/*  audio_driver_ps5.cpp                                                  */
/*  GridClash PS5 port: audio output through SDL2 (PS5 audio driver).    */
/**************************************************************************/

#include "audio_driver_ps5.h"

void AudioDriverPS5::_audio_callback(void *p_user, Uint8 *p_stream, int p_len) {
	AudioDriverPS5 *ad = static_cast<AudioDriverPS5 *>(p_user);
	float *out = reinterpret_cast<float *>(p_stream);
	const int frames = p_len / int(sizeof(float) * 2);
	if (ad->mix_buffer.size() < frames * 2) {
		ad->mix_buffer.resize(frames * 2);
	}
	int32_t *buf = ad->mix_buffer.ptrw();
	ad->lock();
	ad->audio_server_process(frames, buf);
	ad->unlock();
	for (int i = 0; i < frames * 2; i++) {
		out[i] = float(buf[i] >> 16) / 32768.0f;
	}
}

Error AudioDriverPS5::init() {
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
		print_line(vformat("PS5 audio: SDL audio init failed: %s", SDL_GetError()));
		return ERR_CANT_OPEN;
	}
	SDL_AudioSpec want = {};
	SDL_AudioSpec have = {};
	want.freq = 48000;
	want.format = AUDIO_F32SYS;
	want.channels = 2;
	want.samples = (Uint16)buffer_frames;
	want.callback = _audio_callback;
	want.userdata = this;
	device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
	if (device == 0) {
		print_line(vformat("PS5 audio: open failed: %s", SDL_GetError()));
		return ERR_CANT_OPEN;
	}
	mix_rate = have.freq;
	buffer_frames = have.samples;
	mix_buffer.resize(buffer_frames * 2);
	return OK;
}

void AudioDriverPS5::start() {
	if (device) {
		SDL_PauseAudioDevice(device, 0);
	}
}

void AudioDriverPS5::lock() {
	mutex.lock();
}

void AudioDriverPS5::unlock() {
	mutex.unlock();
}

void AudioDriverPS5::finish() {
	if (device) {
		SDL_CloseAudioDevice(device);
		device = 0;
	}
}
