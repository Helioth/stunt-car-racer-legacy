/**************************************************************************

    Controls.cpp - Keyboard, joystick and gamepad

    The Amiga has a joystick with one button: up accelerates, down brakes, the
    button gives the boost.  The arrows and the space bar are this joystick.  The
    original also has five keys, which the players may choose.

 **************************************************************************/

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <deque>
#include <vector>
#include <SDL.h>
#include "Controls.h"
#include "Display.h"
#include "Driving.h"

#define STICK_THRESHOLD		(12000)		// of 32767
#define TRIGGER_THRESHOLD	(8000)

// A joystick or a gamepad.  The first bits are those of Driving.h
#define STICK_UP			DRIVE_ACCELERATE
#define STICK_DOWN			DRIVE_BRAKE
#define STICK_LEFT			DRIVE_LEFT
#define STICK_RIGHT			DRIVE_RIGHT
#define STICK_FIRE			DRIVE_BOOST
#define STICK_DRIVING		(0x1f)
#define STICK_BACK			(0x20)
#define STICK_PAUSE			(0x40)

struct Stick
{
	SDL_JoystickID id;
	SDL_GameController *pad;			// one of these two
	SDL_Joystick *joystick;
};

static std::vector<Stick> sticks;
static int stick_state;
static int pressed;						// driving, since the last update
static RaceControls race_controls;
static std::deque<KeyPress> menu_keys;


/*	======================================================================================= */
/*	Joysticks																				*/
/*	======================================================================================= */

static void AddStick( int device )
{
	Stick stick = { SDL_JoystickGetDeviceInstanceID(device), NULL, NULL };

	for (size_t i = 0; i < sticks.size(); i++)
		if (sticks[i].id == stick.id)
			return;
	if (SDL_IsGameController(device))
		stick.pad = SDL_GameControllerOpen(device);
	else
		stick.joystick = SDL_JoystickOpen(device);
	if (stick.pad || stick.joystick)
		sticks.push_back(stick);
}

static void RemoveStick( SDL_JoystickID id )
{
	for (size_t i = 0; i < sticks.size(); i++)
		if (sticks[i].id == id)
		{
			if (sticks[i].pad)
				SDL_GameControllerClose(sticks[i].pad);
			if (sticks[i].joystick)
				SDL_JoystickClose(sticks[i].joystick);
			sticks.erase(sticks.begin() + i);
			return;
		}
}

static int Direction( int x, int y )
{
	return ((x < -STICK_THRESHOLD) ? STICK_LEFT : (x > STICK_THRESHOLD) ? STICK_RIGHT : 0) |
		   ((y < -STICK_THRESHOLD) ? STICK_UP : (y > STICK_THRESHOLD) ? STICK_DOWN : 0);
}

static int PadState( SDL_GameController *pad )
{
	static const struct { SDL_GameControllerButton button; int state; } buttons[] =
	{
		{ SDL_CONTROLLER_BUTTON_DPAD_UP, STICK_UP },		{ SDL_CONTROLLER_BUTTON_DPAD_DOWN, STICK_DOWN },
		{ SDL_CONTROLLER_BUTTON_DPAD_LEFT, STICK_LEFT },	{ SDL_CONTROLLER_BUTTON_DPAD_RIGHT, STICK_RIGHT },
		{ SDL_CONTROLLER_BUTTON_A, STICK_FIRE },			{ SDL_CONTROLLER_BUTTON_X, STICK_FIRE },
		{ SDL_CONTROLLER_BUTTON_BACK, STICK_BACK },			{ SDL_CONTROLLER_BUTTON_START, STICK_PAUSE }
	};
	int state = Direction(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX), SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY));

	for (size_t i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++)
		if (SDL_GameControllerGetButton(pad, buttons[i].button))
			state |= buttons[i].state;
	if (SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > TRIGGER_THRESHOLD)
		state |= STICK_UP;
	if (SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > TRIGGER_THRESHOLD)
		state |= STICK_DOWN;
	return state;
}

// SDL does not know this one: its first two axes, its hat, and all its buttons fire
static int JoystickState( SDL_Joystick *joystick )
{
	int state = Direction(SDL_JoystickGetAxis(joystick, 0), SDL_JoystickGetAxis(joystick, 1));

	if (SDL_JoystickNumHats(joystick) > 0)
	{
		const int hat = SDL_JoystickGetHat(joystick, 0);
		state |= ((hat & SDL_HAT_UP) ? STICK_UP : 0) | ((hat & SDL_HAT_DOWN) ? STICK_DOWN : 0) |
				 ((hat & SDL_HAT_LEFT) ? STICK_LEFT : 0) | ((hat & SDL_HAT_RIGHT) ? STICK_RIGHT : 0);
	}
	for (int i = 0; i < SDL_JoystickNumButtons(joystick); i++)
		if (SDL_JoystickGetButton(joystick, i))
			state |= STICK_FIRE;
	return state;
}

static void ReadSticks( void )
{
	static const struct { int state, key; } keys[] =
	{
		{ STICK_UP, KEY_UP }, { STICK_DOWN, KEY_DOWN }, { STICK_LEFT, KEY_LEFT }, { STICK_RIGHT, KEY_RIGHT },
		{ STICK_FIRE, KEY_FIRE }, { STICK_BACK, KEY_ESCAPE }
	};
	int state = 0;

	for (size_t i = 0; i < sticks.size(); i++)
		state |= sticks[i].pad ? PadState(sticks[i].pad) : JoystickState(sticks[i].joystick);

	const int changed = state & ~stick_state;
	stick_state = state;
	pressed |= changed & STICK_DRIVING;
	race_controls.fire |= (changed & STICK_FIRE) != 0;
	race_controls.leave |= (changed & STICK_BACK) != 0;
	race_controls.pause |= (changed & STICK_PAUSE) != 0;
	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
		if (changed & keys[i].state)
			menu_keys.push_back(KeyPress(keys[i].key));
}

void OpenControls( void )
{
	SDL_StartTextInput();
	for (int i = 0; i < SDL_NumJoysticks(); i++)
		AddStick(i);
}

void CloseControls( void )
{
	while (!sticks.empty())
		RemoveStick(sticks.back().id);
}


/*	======================================================================================= */
/*	Keyboard																				*/
/*	======================================================================================= */

// They stand for the joystick, unless the player has chosen one of them for something else
static const struct { SDL_Scancode place; int driving; } joystick_keys[] =
{
	{ SDL_SCANCODE_UP,		DRIVE_ACCELERATE },
	{ SDL_SCANCODE_DOWN,	DRIVE_BRAKE },
	{ SDL_SCANCODE_LEFT,	DRIVE_LEFT },
	{ SDL_SCANCODE_RIGHT,	DRIVE_RIGHT },
	{ SDL_SCANCODE_SPACE,	DRIVE_BOOST },
	{ SDL_SCANCODE_LSHIFT,	DRIVE_BOOST },
	{ SDL_SCANCODE_RSHIFT,	DRIVE_BOOST }
};
#define JOYSTICK_KEYS	(sizeof(joystick_keys) / sizeof(joystick_keys[0]))

static const int driving_of_use[KEY_USES] =
{
	DRIVE_LEFT, DRIVE_RIGHT, DRIVE_ACCELERATE | DRIVE_BOOST, DRIVE_BRAKE | DRIVE_BOOST, DRIVE_BRAKE
};

// Those of the original, but for the fourth one, which was the space bar.  The last one is
// beside Return: # on a British keyboard
const KeySet usual_keys = { { -SDLK_s, -SDLK_d, SDL_SCANCODE_RETURN, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_BACKSLASH } };
static KeySet keys_in_use = usual_keys;
static int pressed_key;					// for TakePressedKey

static SDL_Scancode PlaceOf( int key )
{
	return (key < 0) ? SDL_GetScancodeFromKey(-key) : static_cast<SDL_Scancode>(key);
}

// Two keys which are the same one for the players
static SDL_Scancode OnePlace( SDL_Scancode place )
{
	return (place == SDL_SCANCODE_KP_ENTER) ? SDL_SCANCODE_RETURN : (place == SDL_SCANCODE_NONUSHASH) ? SDL_SCANCODE_BACKSLASH : place;
}

static int DrivingOf( SDL_Scancode pressed_place )
{
	const SDL_Scancode place = OnePlace(pressed_place);

	for (int i = 0; i < KEY_USES; i++)
		if (place == PlaceOf(keys_in_use.key[i]))
			return driving_of_use[i];
	for (size_t i = 0; i < JOYSTICK_KEYS; i++)
		if (place == joystick_keys[i].place)
			return joystick_keys[i].driving;
	return 0;
}

static bool HasAnotherUse( const SDL_Keysym &key )
{
	static const SDL_Keycode others[] = { SDLK_ESCAPE, SDLK_p, SDLK_o, SDLK_F1, SDLK_F11, SDLK_LGUI, SDLK_RGUI };

	for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); i++)
		if (key.sym == others[i])
			return true;
	return key.scancode == SDL_SCANCODE_UNKNOWN;
}

static void RaceKey( const SDL_Keysym &key )
{
	const int driving = DrivingOf(key.scancode);

	pressed |= driving;
	pressed_key = HasAnotherUse(key) ? TAKEN_KEY : OnePlace(key.scancode);
	race_controls.fire |= (driving & DRIVE_BOOST) != 0;
	race_controls.leave |= (key.sym == SDLK_ESCAPE);
	race_controls.pause |= (key.sym == SDLK_p);
	race_controls.go_on |= (key.sym == SDLK_o);
	race_controls.choose_keys |= (key.sym == SDLK_F1);
}

static void MenuKey( const SDL_Keysym &key, bool repeated )
{
	KeyPress press(KEY_OTHER);

	press.driving = DrivingOf(key.scancode);
	switch (key.sym)
	{
	case SDLK_UP:			press.key = KEY_UP; break;
	case SDLK_DOWN:			press.key = KEY_DOWN; break;
	case SDLK_LEFT:			press.key = KEY_LEFT; break;
	case SDLK_RIGHT:		press.key = KEY_RIGHT; break;
	case SDLK_SPACE:		press.key = KEY_FIRE; press.text = " "; break;
	case SDLK_RETURN:
	case SDLK_KP_ENTER:		press.key = KEY_FIRE; break;
	case SDLK_ESCAPE:		press.key = KEY_ESCAPE; break;
	case SDLK_BACKSPACE:	press.key = KEY_ERASE; break;
	case SDLK_F1:			press.key = KEY_ABANDON; break;
	case SDLK_LSHIFT:
	case SDLK_RSHIFT:
	case SDLK_LCTRL:
	case SDLK_RCTRL:
	case SDLK_LALT:
	case SDLK_RALT:
	case SDLK_LGUI:
	case SDLK_RGUI:
		if (!press.driving)
			return;
		break;
	default:
		// the row of figures, also without Shift on a French keyboard, and the keypad
		if (key.scancode >= SDL_SCANCODE_1 && key.scancode <= SDL_SCANCODE_9)
			press.digit = key.scancode - SDL_SCANCODE_1 + 1;
		else if (key.scancode >= SDL_SCANCODE_KP_1 && key.scancode <= SDL_SCANCODE_KP_9)
			press.digit = key.scancode - SDL_SCANCODE_KP_1 + 1;
		break;
	}
	if (!repeated || (press.key != KEY_FIRE))
		menu_keys.push_back(press);
}

static bool FullScreenKey( const SDL_Keysym &key )
{
	return (key.sym == SDLK_F11) || ((key.sym == SDLK_RETURN) && (key.mod & KMOD_ALT));
}


/*	======================================================================================= */
/*	Reading																					*/
/*	======================================================================================= */

void ReadControls( void )
{
	SDL_Event event;

	while (SDL_PollEvent(&event))
		switch (event.type)
		{
		case SDL_QUIT:
			throw QuitGame();
		case SDL_JOYDEVICEADDED:
			AddStick(event.jdevice.which);
			break;
		case SDL_JOYDEVICEREMOVED:
			RemoveStick(event.jdevice.which);
			break;
#ifdef __APPLE__
		// the window can fill the screen without this program: the keys hide the pointer, the mouse shows it again
		case SDL_MOUSEMOTION:
			SDL_ShowCursor(SDL_ENABLE);
			break;
#endif
		case SDL_KEYDOWN:
#ifdef __APPLE__
			SDL_ShowCursor(SDL_DISABLE);
#endif
			if (FullScreenKey(event.key.keysym))
			{
				if (!event.key.repeat)
					ToggleFullScreen();
				break;
			}
			if (!event.key.repeat)
				RaceKey(event.key.keysym);
			MenuKey(event.key.keysym, event.key.repeat != 0);
			break;
		case SDL_TEXTINPUT:
		{
			KeyPress press(KEY_OTHER);
			press.text = event.text.text;
			if (press.text != " ")			// already given with the key
				menu_keys.push_back(press);
			break;
		}
		}
	ReadSticks();
}

bool NextMenuKey( KeyPress *key )
{
	if (menu_keys.empty())
		return false;
	*key = menu_keys.front();
	menu_keys.pop_front();
	return true;
}

void ForgetMenuKeys( void )
{
	menu_keys.clear();
}

int TakeDriving( void )
{
	int count;
	const Uint8 *held = SDL_GetKeyboardState(&count);
	int driving = pressed | (stick_state & STICK_DRIVING);

	for (int i = 0; i < count; i++)
		if (held[i])
			driving |= DrivingOf(static_cast<SDL_Scancode>(i));
	pressed = 0;
	return driving;
}

RaceControls TakeRaceControls( void )
{
	const RaceControls taken = race_controls;
	race_controls = RaceControls();
	return taken;
}


/*	======================================================================================= */
/*	Choice of the keys																		*/
/*	======================================================================================= */

void UseKeys( const KeySet &keys )
{
	keys_in_use = keys;
	pressed = 0;
}

const KeySet &KeysInUse( void )
{
	return keys_in_use;
}

bool SameKey( int a, int b )
{
	return PlaceOf(a) == PlaceOf(b);
}

int TakePressedKey( void )
{
	const int taken = pressed_key;
	pressed_key = NO_KEY;
	return taken;
}

// The Amiga has no accents and only these signs
static bool InTheFont( char c )
{
	return isalnum(static_cast<unsigned char>(c)) || (c && strchr(" +-./:;=>?@_", c));
}

std::string KeyName( int key )
{
	static const struct { const char *sign, *name; } signs[] =
	{
		{ "!", "Exclamation" },	{ "\"", "Quotes" },		{ "#", "Hash" },		{ "$", "Dollar" },		{ "%", "Percent" },
		{ "&", "And" },			{ "'", "Quote" },		{ "(", "L. bracket" },	{ ")", "R. bracket" },	{ "*", "Star" },
		{ ",", "Comma" },		{ "<", "Less" },		{ "[", "L. bracket" },	{ "\\", "Backslash" },	{ "]", "R. bracket" },
		{ "^", "Circumflex" },	{ "`", "Backquote" },	{ "~", "Tilde" },		{ "|", "Bar" },
		{ "\u00a3", "Pound" },	{ "\u00a7", "Section" },	{ "\u00a8", "Diaeresis" }, { "\u00b0", "Degree" },	{ "\u00b2", "Square" },
		{ "\u00b4", "Acute" },	{ "\u00df", "Sharp S" },	{ "\u00e0", "A grave" },	{ "\u00e4", "A umlaut" },	{ "\u00e5", "A ring" },
		{ "\u00e6", "AE" },		{ "\u00e7", "C cedilla" },	{ "\u00e8", "E grave" },	{ "\u00e9", "E acute" },	{ "\u00f1", "N tilde" },
		{ "\u00f6", "O umlaut" },	{ "\u00f8", "O slash" },	{ "\u00f9", "U grave" },	{ "\u00fc", "U umlaut" },
		{ "Keypad *", "Keypad x" }, { "Keypad ,", "Keypad ." }
	};
	const SDL_Scancode place = PlaceOf(key);

	// a French keyboard has other signs there, but the menus call them by their figures
	if (place >= SDL_SCANCODE_1 && place <= SDL_SCANCODE_0)
		return std::to_string((place - SDL_SCANCODE_1 + 1) % 10);
	std::string name = SDL_GetKeyName(SDL_GetKeyFromScancode(place));
	for (size_t i = 0; i < sizeof(signs) / sizeof(signs[0]); i++)
		if (name == signs[i].sign)
			name = signs[i].name;
	if (name.empty() || !std::all_of(name.begin(), name.end(), InTheFont))
		return "Key " + std::to_string(static_cast<int>(place));
	return name;
}
