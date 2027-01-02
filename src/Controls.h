/**************************************************************************

    Controls.h - Keyboard, joystick and gamepad

 **************************************************************************/

#ifndef _CONTROLS
#define _CONTROLS

#include <string>
#include "FrontEnd.h"

// What fills the screen with the window, and back.  On macOS the menu of the application
// does it: there F11 shows the desktop
#ifdef __APPLE__
#define FULL_SCREEN_KEYS	"Ctrl+Cmd+F"
#else
#define FULL_SCREEN_KEYS	"F11"
#endif

void OpenControls( void );			// joysticks may also be plugged in later
void CloseControls( void );

// Reads what has happened since the last time.  Throws QuitGame if the window has been closed
void ReadControls( void );

// In the menus
bool NextMenuKey( KeyPress *key );
void ForgetMenuKeys( void );

// During a race.  What is held is read as on the Amiga, once per update; what has been
// pressed for a shorter time also counts
struct RaceControls
{
	bool fire, leave, pause, go_on, choose_keys;		// since the last time
};
int TakeDriving( void );				// DRIVE_... of Driving.h
RaceControls TakeRaceControls( void );

// The five keys which a player may choose, in the order of the questions of the original
enum KeyUse { USE_LEFT, USE_RIGHT, USE_AHEAD_BOOST, USE_BACK_BOOST, USE_BACK, KEY_USES };

struct KeySet
{
	int key[KEY_USES];					// a place on the keyboard, or -letter, wherever this one is
};
extern const KeySet usual_keys;

void UseKeys( const KeySet &keys );
const KeySet &KeysInUse( void );
bool SameKey( int a, int b );
std::string KeyName( int key );			// what is written on it, for the letters of the Amiga

#define NO_KEY		(0)
#define TAKEN_KEY	(-1)				// it has another use in the game
int TakePressedKey( void );				// the last one which has been pressed since the last time

#endif	/* _CONTROLS */
