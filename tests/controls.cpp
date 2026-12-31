/**************************************************************************

    controls.cpp - Keys, a joystick and a gamepad which SDL makes up

 **************************************************************************/

#include <stdio.h>
#include <SDL.h>
#include "../src/Controls.h"
#include "../src/Driving.h"

static int failures = 0;

#define CHECK( condition ) \
	do { if (!(condition)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); } } while (0)

static void Read( void )
{
	// new values are given at the first call, their events at the second one
	SDL_JoystickUpdate();
	ReadControls();
	SDL_JoystickUpdate();
	ReadControls();
}

static void Press( SDL_Scancode place, SDL_Keycode letter )
{
	SDL_Event event = SDL_Event();
	event.type = SDL_KEYDOWN;
	event.key.keysym.scancode = place;
	event.key.keysym.sym = letter;
	SDL_PushEvent(&event);
	ReadControls();
}

static int NextKey( void )
{
	KeyPress key;
	return NextMenuKey(&key) ? key.key : KEY_NONE;
}

static void TestKeyboard( void )
{
	Press(SDL_SCANCODE_UP, SDLK_UP);
	CHECK(NextKey() == KEY_UP);
	CHECK(TakeDriving() == DRIVE_ACCELERATE);		// even when it is no longer held
	CHECK(TakeDriving() == 0);
	Press(SDL_SCANCODE_SPACE, SDLK_SPACE);
	CHECK(NextKey() == KEY_FIRE);
	CHECK(TakeDriving() == DRIVE_BOOST);
	Press(SDL_SCANCODE_RETURN, SDLK_RETURN);
	CHECK(TakeDriving() == (DRIVE_ACCELERATE | DRIVE_BOOST));
	Press(SDL_SCANCODE_ESCAPE, SDLK_ESCAPE);
	CHECK(TakeRaceControls().leave);
	CHECK(!TakeRaceControls().leave);
	Press(SDL_SCANCODE_P, SDLK_p);
	CHECK(TakeRaceControls().pause);
	ForgetMenuKeys();
	CHECK(NextKey() == KEY_NONE);

	SDL_Event event = SDL_Event();
	event.type = SDL_QUIT;							// the button of the window, or Alt and F4
	SDL_PushEvent(&event);
	bool quit = false;
	try { ReadControls(); } catch (const QuitGame &) { quit = true; }
	CHECK(quit);
}

static void TestJoystick( void )
{
	const int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 2, 2, 1);
	CHECK(device >= 0);
	Read();
	ForgetMenuKeys();
	TakeRaceControls();
	SDL_Joystick *joystick = SDL_JoystickOpen(device);
	CHECK(joystick != NULL);

	SDL_JoystickSetVirtualAxis(joystick, 1, -32768);
	Read();
	CHECK(TakeDriving() == DRIVE_ACCELERATE);
	CHECK(TakeDriving() == DRIVE_ACCELERATE);		// for as long as it is held
	CHECK(NextKey() == KEY_UP);
	CHECK(NextKey() == KEY_NONE);					// but only once in the menus
	SDL_JoystickSetVirtualAxis(joystick, 1, 32767);
	SDL_JoystickSetVirtualAxis(joystick, 0, 32767);
	SDL_JoystickSetVirtualButton(joystick, 1, 1);
	Read();
	CHECK(TakeDriving() == (DRIVE_BRAKE | DRIVE_RIGHT | DRIVE_BOOST));
	CHECK(TakeRaceControls().fire);
	SDL_JoystickSetVirtualAxis(joystick, 0, 0);
	SDL_JoystickSetVirtualAxis(joystick, 1, 0);
	SDL_JoystickSetVirtualButton(joystick, 1, 0);
	SDL_JoystickSetVirtualHat(joystick, 0, SDL_HAT_LEFT);
	Read();
	CHECK(TakeDriving() == DRIVE_LEFT);
	SDL_JoystickSetVirtualHat(joystick, 0, SDL_HAT_CENTERED);
	Read();
	CHECK(TakeDriving() == 0);
	SDL_JoystickClose(joystick);
	SDL_JoystickDetachVirtual(device);
	Read();
	ForgetMenuKeys();
}

static void TestGamepad( void )
{
	const int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
	CHECK(device >= 0);
	CHECK(SDL_IsGameController(device));
	Read();
	ForgetMenuKeys();
	SDL_Joystick *pad = SDL_JoystickOpen(device);
	CHECK(pad != NULL);
	SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
	SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
	Read();
	TakeDriving();
	CHECK(TakeDriving() == 0);

	SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
	SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_LEFTX, -32768);
	Read();
	CHECK(TakeDriving() == (DRIVE_ACCELERATE | DRIVE_LEFT));
	SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
	SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_LEFTX, 0);
	SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_A, 1);
	Read();
	CHECK(TakeDriving() == DRIVE_BOOST);
	SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_A, 0);
	SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_BACK, 1);
	SDL_JoystickSetVirtualButton(pad, SDL_CONTROLLER_BUTTON_START, 1);
	TakeRaceControls();
	Read();
	const RaceControls controls = TakeRaceControls();
	CHECK(controls.leave && controls.pause);
	SDL_JoystickClose(pad);
	SDL_JoystickDetachVirtual(device);
	Read();
}

int main( void )
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0)
	{
		printf("%s\n", SDL_GetError());
		return 1;
	}
	OpenControls();
	TestKeyboard();
	TestJoystick();
	TestGamepad();
	CloseControls();
	SDL_Quit();
	printf("%-14s %s\n", "controls", failures ? "FAILED" : "good");
	return failures ? 1 : 0;
}
