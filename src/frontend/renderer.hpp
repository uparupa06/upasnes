#pragma once
#include "common.hpp"
#include <vector>
#include <algorithm>

#define JOY1L_ADDRESS 0x4218
#define JOY1H_ADDRESS 0x4219
#define JOY2L_ADDRESS 0x421A
#define JOY2H_ADDRESS 0x421B

struct ControllerState {

	bool buttons[10] {};
	i16 axis_x = 0;
	i16 axis_y = 0;

	bool connected = false;
};

class Renderer {
public:
	Renderer() { 
		closed = true;
	}

	~Renderer() {
		if (!closed && window) {
			close_window();
		}
	}

	void create_window(int width, int height) {
		screen_width = width;
		screen_height = height;

		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
		SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH, "1");

		SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK);

		// Main window
		window = SDL_CreateWindow(
			"Upasnes",
			screen_width,
			screen_height,
			SDL_WINDOW_RESIZABLE
		);

		//framebuffer.clear();
		//framebuffer.assign(screen_width * screen_height, 0xFF000000);
		closed = false;

		renderer = SDL_CreateRenderer(window, nullptr);
		
		texture = SDL_CreateTexture(
			renderer,
			SDL_PIXELFORMAT_RGBA8888,
			SDL_TEXTUREACCESS_STREAMING,
			screen_width,
			screen_height
		);

		// Debug window 1 (window with separate layers)
		if constexpr (DEBUG_WINDOW) {
			debug_window = SDL_CreateWindow(
				"Separate Layers",
				screen_width * 2,
				screen_height * 3,
				SDL_WINDOW_RESIZABLE
			);

			debug_renderer = SDL_CreateRenderer(debug_window, nullptr);

			bg1_tex = SDL_CreateTexture(debug_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, screen_width, screen_height);
			bg2_tex = SDL_CreateTexture(debug_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, screen_width, screen_height);
			bg3_tex = SDL_CreateTexture(debug_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, screen_width, screen_height);
			bg4_tex = SDL_CreateTexture(debug_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, screen_width, screen_height);
			obj_tex = SDL_CreateTexture(debug_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, screen_width, screen_height);
		}

		SDL_SetTextureScaleMode(
			texture,
			SDL_SCALEMODE_NEAREST
		);
		if constexpr (DEBUG_WINDOW) {
			oam_window = SDL_CreateWindow(
				"OAM Sprite Viewer",
				oam_view_width,
				oam_view_height,
				SDL_WINDOW_RESIZABLE
			);

			oam_renderer = SDL_CreateRenderer(oam_window, nullptr);

			oam_texture = SDL_CreateTexture(
				oam_renderer,
				SDL_PIXELFORMAT_RGBA8888,
				SDL_TEXTUREACCESS_STREAMING,
				oam_view_width,
				oam_view_height
			);

			SDL_SetTextureScaleMode(
				oam_texture,
				SDL_SCALEMODE_NEAREST
			);
		}

		int count = 0;
		SDL_JoystickID* ids = SDL_GetJoysticks(&count);

		for (int i = 0; i < std::min(count, 2); ++i) {
		    joysticks[i] = SDL_OpenJoystick(ids[i]);

		    if (joysticks[i]) {
		        std::cout << "Opened controller " << i + 1 << ": "
		                  << SDL_GetJoystickName(joysticks[i])
		                  << '\n';
		    }
		}

		int gp_count = 0;
		SDL_JoystickID* gp_ids = SDL_GetGamepads(&gp_count);
		gamepad_1 = nullptr;
		gamepad_2 = nullptr;
		if (gp_count > 0) {
			gamepad_1 = SDL_OpenGamepad(gp_ids[0]);
			if (!gamepad_1) std::cout << "Gamepad 1 open failed\n";
		}
		if (gp_count > 1) {
			gamepad_2 = SDL_OpenGamepad(gp_ids[1]);
			if (!gamepad_2) std::cout << "Gamepad 2 open failed\n";
		}

		SDL_free(gp_ids);
		SDL_free(ids);
	}

	u8 get_joypad(u16 offset) {
		if (has_mouse()) {
			if (offset == JOY1L_ADDRESS) {
				return (right_button << 7) | (left_button << 6) | (sensitivity << 4) | 0x01;
			}
			if (offset == JOY1H_ADDRESS) {
				return 0x00;
			}
		}
		switch (offset) {
			case JOY1L_ADDRESS: return joy1l;
			case JOY1H_ADDRESS: return joy1h;
			case JOY2L_ADDRESS: return joy2l;
			case JOY2H_ADDRESS: return joy2h;
		}
		return 0xFF;
	}

	u32 peek_mouse_report() {
		int dx = std::clamp(mouse_dx, -127.0f, 127.0f);
		int dy = std::clamp(mouse_dy, -127.0f, 127.0f);

		u8 xb = (dx < 0 ? 0x80 : 0) | std::abs(dx);
		u8 yb = (dy < 0 ? 0x80 : 0) | std::abs(dy);
		u32 hi = (right_button << 7) | (left_button << 6) | (sensitivity << 4) | 0x01;
		
		return (hi << 16) | (yb << 8) | xb;
	}

	u32 latch_mouse_report() {
		return peek_mouse_report();
	}

	// This displays the main screen
	void display_framebuffer(std::vector<u32>& framebuffer) {
		int window_width;
		int window_height;

		SDL_GetWindowSize(window, &window_width, &window_height);

		framebuffer_scale = std::max(1, std::min(
			window_width / screen_width,
			window_height / screen_height
		));

		float render_width  = static_cast<float>(screen_width * framebuffer_scale);
		float render_height = static_cast<float>(screen_height * framebuffer_scale);

		SDL_UpdateTexture(
			texture,
			nullptr,
			framebuffer.data(),
			screen_width * sizeof(u32)
		);

		SDL_RenderClear(renderer);

		dst = {
			(window_width - render_width) * 0.5f,
			(window_height - render_height) * 0.5f,
			render_width,
			render_height
		};

		SDL_RenderTexture(
			renderer,
			texture,
			nullptr,
			&dst
		);

		SDL_RenderPresent(renderer);
		return;
	}

	void display_oam_view(std::vector<u32>& oam_buffer) {
		if constexpr (DEBUG_WINDOW) {
			int window_width;
			int window_height;

			SDL_GetWindowSize(oam_window, &window_width, &window_height);

			int scale = std::max(1, std::min(
				window_width  / oam_view_width,
				window_height / oam_view_height
			));

			float render_width  = static_cast<float>(oam_view_width  * scale);
			float render_height = static_cast<float>(oam_view_height * scale);

			SDL_UpdateTexture(
				oam_texture,
				nullptr,
				oam_buffer.data(),
				oam_view_width * sizeof(u32)
			);

			SDL_SetRenderDrawColor(oam_renderer, 0, 0, 0, 255);
			SDL_RenderClear(oam_renderer);

			oam_dst = {
				(window_width  - render_width)  * 0.5f,
				(window_height - render_height) * 0.5f,
				render_width,
				render_height
			};

			SDL_RenderTexture(
				oam_renderer,
				oam_texture,
				nullptr,
				&oam_dst
			);

			SDL_RenderPresent(oam_renderer);
		}
		return;
	}

	void display_separate_framebuffers(std::vector<u32>& bg1,
									   std::vector<u32>& bg2,
									   std::vector<u32>& bg3,
									   std::vector<u32>& bg4,
									   std::vector<u32>& obj) {

		//
		if constexpr (DEBUG_WINDOW) {
			int window_width;
			int window_height;

			SDL_GetWindowSize(debug_window, &window_width, &window_height);

			float cell_width  = window_width  / 2.0f;
			float cell_height = window_height / 3.0f;

			float scale = std::min(
				cell_width  / screen_width,
				cell_height / screen_height
			);

			float w = screen_width  * scale;
			float h = screen_height * scale;

			SDL_UpdateTexture(bg1_tex, nullptr, bg1.data(), screen_width * sizeof(u32));
			SDL_UpdateTexture(bg2_tex, nullptr, bg2.data(), screen_width * sizeof(u32));
			SDL_UpdateTexture(bg3_tex, nullptr, bg3.data(), screen_width * sizeof(u32));
			SDL_UpdateTexture(bg4_tex, nullptr, bg4.data(), screen_width * sizeof(u32));
			SDL_UpdateTexture(obj_tex, nullptr, obj.data(), screen_width * sizeof(u32));
			
			SDL_SetRenderDrawColor(debug_renderer, 0, 0, 0, 255);
			SDL_RenderClear(debug_renderer);

			float x_offset = (cell_width - w) * 0.5f;
			float y_offset = (cell_height - h) * 0.5f;

			bg1_r = {x_offset,              y_offset,              w, h};
			bg2_r = {cell_width + x_offset, y_offset,              w, h};
			bg3_r = {x_offset,              cell_height + y_offset,w, h};
			bg4_r = {cell_width + x_offset, cell_height + y_offset,w, h};
			obj_r = {x_offset,              cell_height * 2.0f + y_offset, w, h};

			SDL_RenderTexture(debug_renderer, bg1_tex, nullptr, &bg1_r);
			SDL_RenderTexture(debug_renderer, bg2_tex, nullptr, &bg2_r);
			SDL_RenderTexture(debug_renderer, bg3_tex, nullptr, &bg3_r);
			SDL_RenderTexture(debug_renderer, bg4_tex, nullptr, &bg4_r);
			SDL_RenderTexture(debug_renderer, obj_tex, nullptr, &obj_r);
			
			SDL_RenderPresent(debug_renderer);
		}
	}

	void update_controller(ControllerState& controller, u8& joyl, u8& joyh, SDL_Gamepad* gamepad = nullptr, bool keyboard = false) {
	    bool up    = controller.axis_y < -AXIS_THRESHOLD;
	    bool down  = controller.axis_y >  AXIS_THRESHOLD;
	    bool left  = controller.axis_x < -AXIS_THRESHOLD;
	    bool right = controller.axis_x >  AXIS_THRESHOLD;

	    bool select = controller.buttons[8];
	    bool start  = controller.buttons[9];

	    bool x = controller.buttons[0];
	    bool a = controller.buttons[1];
	    bool b = controller.buttons[2];
	    bool y = controller.buttons[3];

	    bool l = controller.buttons[4];
	    bool r = controller.buttons[5];

	    joyl =
	          (a << 7)
	        | (x << 6)
	        | (l << 5)
	        | (r << 4);

	    joyh =
	          (b      << 7)
	        | (y      << 6)
	        | (select << 5)
	        | (start  << 4)
	        | (up     << 3)
	        | (down   << 2)
	        | (left   << 1)
	        | (right  << 0);

	    if (keyboard) {
	    	const bool* keys = SDL_GetKeyboardState(nullptr);
		
			joyl |= (keys[SDL_SCANCODE_S]     << 7)  // A
	              | (keys[SDL_SCANCODE_D]     << 6)  // X
	              | (keys[SDL_SCANCODE_Q]     << 5)  // L
	              | (keys[SDL_SCANCODE_W]     << 4); // R

	        joyh |= (keys[SDL_SCANCODE_Z]     << 7)  // B
			      | (keys[SDL_SCANCODE_X]     << 6)  // Y
			      | (keys[SDL_SCANCODE_A]     << 5)  // Select
				  | (keys[SDL_SCANCODE_RETURN]<< 4)  // Start
				  | (keys[SDL_SCANCODE_UP]    << 3)  // D-Pad
				  | (keys[SDL_SCANCODE_DOWN]  << 2)
				  | (keys[SDL_SCANCODE_LEFT]  << 1)
				  | (keys[SDL_SCANCODE_RIGHT] << 0);
	    }

	    if (gamepad) {
	    	Sint16 ax = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
	    	Sint16 ay = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
	    	int deadzone = 8000;
	    	up    = (ay < -deadzone);
	    	down  = (ay > deadzone);
	    	left  = (ax < -deadzone);
	    	right = (ax > deadzone);

	    	joyl |= (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST)           << 7)  // A
	              | (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH)          << 6)  // X
	              | (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)  << 5)  // L
	              | (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) << 4); // R

	        joyh |= (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH)    << 7)  // B
			      | (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST)     << 6)  // Y
			      | (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK)     << 5)  // Select
				  | (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START)    << 4)  // Start
				  | ( (up || SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP) )       << 3)  // D-Pad
				  | ( (down || SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) )   << 2)
				  | ( (left || SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) )   << 1)
				  | ( (right || SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) ) << 0);
	    }
	}

	void loop() {
		SDL_Event event;
		SDL_UpdateGamepads();
		mouse_dx = 0;
		mouse_dy = 0;
		while (SDL_PollEvent(&event)) {
		    switch (event.type) {
			    case SDL_EVENT_QUIT:
			    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
			        running = false;
			        break;

			    case SDL_EVENT_KEY_DOWN:
			    	if (mouse && !event.key.repeat && event.key.scancode == SDL_SCANCODE_F10) {
			    		if (is_optional_mouse) {
			    			mouse_toggle = !mouse_toggle;
			    			set_mouse_captured(mouse_toggle);
			    		} else {
			    			set_mouse_captured(!mouse_captured);
			    		}
			    	} else if (mouse && !event.key.repeat && event.key.scancode == SDL_SCANCODE_F11) {
			    		sensitivity++;
			    		if (sensitivity > 2) {
			    			sensitivity = 0;
			    		}
			    	}
			    	break;

			    case SDL_EVENT_WINDOW_FOCUS_LOST:
			    	if (mouse && event.window.windowID == SDL_GetWindowID(window)) {
			    		set_mouse_captured(false);
			    	}
			    	break;
			    case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
			    	for (int i = 0; i < 2; ++i) {
				        if (joysticks[i] &&
				            SDL_GetJoystickID(joysticks[i]) == event.jbutton.which) {

				            controllers[i].buttons[event.jbutton.button] = true;
				            break;
				        }
				    }
				    break;

			    case SDL_EVENT_JOYSTICK_BUTTON_UP:
			        for (int i = 0; i < 2; ++i) {
				        if (joysticks[i] &&
				            SDL_GetJoystickID(joysticks[i]) == event.jbutton.which) {

				            controllers[i].buttons[event.jbutton.button] = false;
				            break;
				        }
				    }
				    break;

			    case SDL_EVENT_JOYSTICK_AXIS_MOTION:
			    	for (int i = 0; i < 2; ++i) {
				        if (joysticks[i] &&
				            SDL_GetJoystickID(joysticks[i]) == event.jaxis.which) {

				        	if (event.jaxis.axis == 0) {
				        		controllers[i].axis_x = event.jaxis.value;
				        	} else {
				        		controllers[i].axis_y = event.jaxis.value;
				        	}
				            break;
				        }
				    }
				    break;
				case SDL_EVENT_MOUSE_BUTTON_DOWN:
					if (!has_mouse() || event.button.windowID != SDL_GetWindowID(window)) {
						break;
					}
					if (!mouse_captured) {
						set_mouse_captured(true);
						break;
					}
					if (event.button.button == SDL_BUTTON_LEFT) {
						left_button = true;
					} else {
						right_button = true;
					}
					break;
				case SDL_EVENT_MOUSE_BUTTON_UP:
					if (!mouse || !mouse_captured) {
						break;
					}
					if (event.button.button == SDL_BUTTON_LEFT) {
						left_button = false;
					} else {
						right_button = false;
					}
					break;
				case SDL_EVENT_MOUSE_MOTION:
					if (!mouse || !mouse_captured) {
						break;
					}
					if (framebuffer_scale) {
						mouse_dx += event.motion.xrel / framebuffer_scale;
						mouse_dy += event.motion.yrel / framebuffer_scale;
					}
					break;
		    }
		}

	    const bool* keys = SDL_GetKeyboardState(nullptr);
		
		update_controller(controllers[0], joy1l, joy1h, gamepad_1, true);
		update_controller(controllers[1], joy2l, joy2h, gamepad_2);

	}

	void close_window() {
		for (SDL_Joystick*& joystick : joysticks) {
		    if (joystick) {
		        SDL_CloseJoystick(joystick);
		        joystick = nullptr;
		    }
		}

		if (gamepad_1) {
			SDL_CloseGamepad(gamepad_1);
			gamepad_1 = nullptr;
		}
		if (gamepad_2) {
			SDL_CloseGamepad(gamepad_2);
			gamepad_2 = nullptr;
		}
		if (texture) {
			SDL_DestroyTexture(texture);
			texture = nullptr;
		}
		if (renderer) {
			SDL_DestroyRenderer(renderer);
			renderer = nullptr;
		}
		SDL_DestroyWindow(window);
		window = nullptr;

		if constexpr (DEBUG_WINDOW) {
			if (bg1_tex) { SDL_DestroyTexture(bg1_tex); bg1_tex = nullptr; }
			if (bg2_tex) { SDL_DestroyTexture(bg2_tex); bg2_tex = nullptr; }
			if (bg3_tex) { SDL_DestroyTexture(bg3_tex); bg3_tex = nullptr; }
			if (bg4_tex) { SDL_DestroyTexture(bg4_tex); bg4_tex = nullptr; }
			if (obj_tex) { SDL_DestroyTexture(obj_tex); obj_tex = nullptr; }
			if (debug_renderer) { SDL_DestroyRenderer(debug_renderer); debug_renderer = nullptr; }
			SDL_DestroyWindow(debug_window);
			debug_window = nullptr;
		}

		if (oam_texture) {
			SDL_DestroyTexture(oam_texture);
			oam_texture = nullptr;
		}
		if (oam_renderer) {
			SDL_DestroyRenderer(oam_renderer);
			oam_renderer = nullptr;
		}
		SDL_DestroyWindow(oam_window);
		oam_window = nullptr;
		closed = true;
	}

	void add_game_title(const std::string& title) {
		std::string emulator_title = "UpaSNES - ";
		std::string full_title = emulator_title + title;
		SDL_SetWindowTitle(window, full_title.c_str());
	}

	bool running = true;

	std::vector<u32> framebuffer;

	void turn_mouse_support_on(bool is_optional_mouse) {
		mouse = true;
		this->is_optional_mouse = is_optional_mouse;
		if (!is_optional_mouse) {
			set_mouse_captured(true);
		}
	}

	void set_mouse_captured(bool captured) {
		if (!mouse || captured == mouse_captured) {
			return;
		}

		mouse_captured = captured;
		SDL_SetWindowRelativeMouseMode(window, captured);

		if (!captured) {
			left_button = false;
			right_button = false;
			mouse_dx = 0;
			mouse_dy = 0;
		}
	}

	bool has_mouse() {
		return mouse && (!is_optional_mouse || (is_optional_mouse && mouse_toggle));
	}

	u16 get_mouse_msb() {
		// Returns MSB of SNES mouse
		return 1u;
	}
private:

	int framebuffer_scale;

	bool mouse = false;
	bool mouse_captured = false;

	// Main window
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	SDL_Texture* texture = nullptr;
	SDL_FRect dst;

	// Separate layer debug window
	SDL_Window* debug_window = nullptr;
	SDL_Renderer* debug_renderer = nullptr;

	SDL_Texture* bg1_tex = nullptr;
	SDL_Texture* bg2_tex = nullptr;
	SDL_Texture* bg3_tex = nullptr;
	SDL_Texture* bg4_tex = nullptr;
	SDL_Texture* obj_tex = nullptr;

	SDL_FRect bg1_r, bg2_r, bg3_r, bg4_r, obj_r;

	// OAM sprite viewer window (always on, independent of DEBUG_WINDOW)
	SDL_Window* oam_window = nullptr;
	SDL_Renderer* oam_renderer = nullptr;
	SDL_Texture* oam_texture = nullptr;
	SDL_FRect oam_dst;
	
	static constexpr int oam_cell_size = 64;
	static constexpr int oam_view_width  = 16 * oam_cell_size;
	static constexpr int oam_view_height = 8  * oam_cell_size;

	bool closed = true;
	u8 joy1l = 0x00, joy1h = 0x00;
	u8 joy2l = 0x00, joy2h = 0x00;

	SDL_Joystick* joysticks[2] = { nullptr, nullptr };
	ControllerState controllers[2];

	bool gamepad_buttons[10]{};

	i16 axis_x = 0;
	i16 axis_y = 0;

	static constexpr int AXIS_THRESHOLD = 16000;

	int screen_width;
	int screen_height;
	int scale;

	// For Switch controller
	bool gamepad_enabled, gamepad_connected;
	SDL_JoystickID* gamepads = nullptr;
	SDL_JoystickID gamepad_id;
	SDL_Gamepad* gamepad_1 = nullptr;
	SDL_Gamepad* gamepad_2 = nullptr;

	// Mouse support
	bool left_button = false;
	bool right_button = false;
	float mouse_dx = 0;
	float mouse_dy = 0;
	u8 sensitivity = 0;
	bool is_optional_mouse = false;
	bool mouse_toggle = false;
};

