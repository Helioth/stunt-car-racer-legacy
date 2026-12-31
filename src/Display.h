/**************************************************************************

    Display.h - The window, drawn with OpenGL

 **************************************************************************/

#ifndef _DISPLAY
#define _DISPLAY

#include <stdint.h>
#include <vector>
#include "AmigaScreen.h"
#include "TrackView.h"

// smooth_edges: several samples per pixel, if the driver can do it
bool OpenWindow( const char *title, bool full_screen, bool smooth_edges );
void SetWindowIcon( const uint32_t *pixels, int width, int height );	// red, green, blue, opacity
void ToggleFullScreen( void );
void CloseWindow( void );
double Seconds( void );

// A picture is made between these two.  EndPicture waits for the time of the next one
void BeginPicture( void );
void EndPicture( void );

// A menu or a picture, which fills the window
void PresentAmigaScreen( const AmigaScreen &screen );

// What the driver sees, to be covered by the cockpit.  Drawn with all the pixels of the window
void PresentTrackView( const std::vector<ViewShape> &shapes, const AmigaColour palette[] );

// The cockpit and its texts, at the same scale
void PresentOverView( const AmigaScreen &screen );

#endif	/* _DISPLAY */
