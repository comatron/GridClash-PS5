/**************************************************************************/
/*  joypad_ps5.cpp                                                        */
/*  GridClash PS5 port: DualSense input through SDL2 GameController.     */
/**************************************************************************/

#include "joypad_ps5.h"

#include "core/input/input.h"
#include "core/string/print_string.h"

int JoypadPS5::_slot_for(SDL_JoystickID p_id) const {
	for (int i = 0; i < MAX_PADS; i++) {
		if (pads[i] && ids[i] == p_id) {
			return i;
		}
	}
	return -1;
}

void JoypadPS5::_open(int p_device_index) {
	if (!SDL_IsGameController(p_device_index)) {
		return;
	}
	for (int i = 0; i < MAX_PADS; i++) {
		if (pads[i]) {
			continue;
		}
		pads[i] = SDL_GameControllerOpen(p_device_index);
		if (!pads[i]) {
			return;
		}
		ids[i] = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[i]));
		const char *name = SDL_GameControllerName(pads[i]);
		Dictionary info;
		info["vendor_id"] = String::num_int64(0x054c);
		Input::get_singleton()->joy_connection_changed(i, true, name ? String(name) : String("DualSense"), "", info);
		print_line(vformat("PS5 joypad %d connected: %s", i, name ? name : "?"));
		return;
	}
}

void JoypadPS5::initialize() {
	if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
		print_line(vformat("PS5 joypad: SDL init failed: %s", SDL_GetError()));
		return;
	}
	for (int i = 0; i < SDL_NumJoysticks(); i++) {
		_open(i);
	}
}

static JoyButton _map_button(Uint8 b) {
	switch (b) {
		case SDL_CONTROLLER_BUTTON_A: return JoyButton::A;
		case SDL_CONTROLLER_BUTTON_B: return JoyButton::B;
		case SDL_CONTROLLER_BUTTON_X: return JoyButton::X;
		case SDL_CONTROLLER_BUTTON_Y: return JoyButton::Y;
		case SDL_CONTROLLER_BUTTON_BACK: return JoyButton::BACK;
		case SDL_CONTROLLER_BUTTON_GUIDE: return JoyButton::GUIDE;
		case SDL_CONTROLLER_BUTTON_START: return JoyButton::START;
		case SDL_CONTROLLER_BUTTON_LEFTSTICK: return JoyButton::LEFT_STICK;
		case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return JoyButton::RIGHT_STICK;
		case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return JoyButton::LEFT_SHOULDER;
		case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return JoyButton::RIGHT_SHOULDER;
		case SDL_CONTROLLER_BUTTON_DPAD_UP: return JoyButton::DPAD_UP;
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return JoyButton::DPAD_DOWN;
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return JoyButton::DPAD_LEFT;
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return JoyButton::DPAD_RIGHT;
		case SDL_CONTROLLER_BUTTON_MISC1: return JoyButton::MISC1;
		case SDL_CONTROLLER_BUTTON_TOUCHPAD: return JoyButton::TOUCHPAD;
		default: return JoyButton::INVALID;
	}
}

static JoyAxis _map_axis(Uint8 a) {
	switch (a) {
		case SDL_CONTROLLER_AXIS_LEFTX: return JoyAxis::LEFT_X;
		case SDL_CONTROLLER_AXIS_LEFTY: return JoyAxis::LEFT_Y;
		case SDL_CONTROLLER_AXIS_RIGHTX: return JoyAxis::RIGHT_X;
		case SDL_CONTROLLER_AXIS_RIGHTY: return JoyAxis::RIGHT_Y;
		case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return JoyAxis::TRIGGER_LEFT;
		case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return JoyAxis::TRIGGER_RIGHT;
		default: return JoyAxis::INVALID;
	}
}

void JoypadPS5::process_events() {
	Input *input = Input::get_singleton();
	SDL_Event ev;
	while (SDL_PollEvent(&ev)) {
		switch (ev.type) {
			case SDL_CONTROLLERDEVICEADDED:
				_open(ev.cdevice.which);
				break;
			case SDL_CONTROLLERDEVICEREMOVED: {
				int slot = _slot_for(ev.cdevice.which);
				if (slot >= 0) {
					SDL_GameControllerClose(pads[slot]);
					pads[slot] = nullptr;
					input->joy_connection_changed(slot, false, "");
				}
			} break;
			case SDL_CONTROLLERBUTTONDOWN:
			case SDL_CONTROLLERBUTTONUP: {
				int slot = _slot_for(ev.cbutton.which);
				JoyButton b = _map_button(ev.cbutton.button);
				if (slot >= 0 && b != JoyButton::INVALID) {
					input->joy_button(slot, b, ev.type == SDL_CONTROLLERBUTTONDOWN);
				}
			} break;
			case SDL_CONTROLLERAXISMOTION: {
				int slot = _slot_for(ev.caxis.which);
				JoyAxis a = _map_axis(ev.caxis.axis);
				if (slot >= 0 && a != JoyAxis::INVALID) {
					float v = ev.caxis.value / 32767.0f;
					if (v < -1.0f) {
						v = -1.0f;
					}
					input->joy_axis(slot, a, v);
				}
			} break;
			default:
				break;
		}
	}
}

JoypadPS5::~JoypadPS5() {
	for (int i = 0; i < MAX_PADS; i++) {
		if (pads[i]) {
			SDL_GameControllerClose(pads[i]);
		}
	}
}
