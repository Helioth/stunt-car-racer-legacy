/**************************************************************************

    RaceDisplay.h - What the original writes over the cockpit: laps,
                    boost, distance, times, lights and messages

 **************************************************************************/

#ifndef _RACE_DISPLAY
#define _RACE_DISPLAY

#include <string>
#include "AmigaScreen.h"

// Draws on a transparent canvas, in the coordinates of the cockpit (320 x 200), the
// cockpit first.  tick_part: how far the picture is between two updates, 0 to 1.
// wheel_sprites: see DrawWheelSprites in Cockpit.h
void DrawRaceDisplay( AmigaScreen &canvas, bool paused, float tick_part, bool wheel_sprites = true );

// During a pause, after it.  prompt: replaces "PAUSED", unless it is NULL.  help: a line under the panel
void DrawPause( AmigaScreen &canvas, const char *prompt, const std::string &help );

#endif	/* _RACE_DISPLAY */
