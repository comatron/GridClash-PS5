/**************************************************************************/
/*  joypad_ps5.h                                                          */
/*  GridClash PS5 port: DualSense input through SDL2 GameController.     */
/**************************************************************************/

#pragma once

#include <SDL2/SDL.h>

class JoypadPS5 {
	static const int MAX_PADS = 4;
	SDL_GameController *pads[MAX_PADS] = {};
	SDL_JoystickID ids[MAX_PADS] = {};

	int _slot_for(SDL_JoystickID p_id) const;
	void _open(int p_device_index);

public:
	void initialize();
	void process_events();
	~JoypadPS5();
};
