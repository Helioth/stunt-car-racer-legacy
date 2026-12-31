/**************************************************************************

    TrackPreview.h - Small picture of the whole track

    Draws the open road inside the chequered frame of Screens::PreviewFrame.
    view: 0 to 3, the four sides of the world.

 **************************************************************************/

#ifndef _TRACK_PREVIEW
#define _TRACK_PREVIEW

#include "AmigaScreen.h"

#define NUM_PREVIEW_VIEWS	(4)

void DrawTrackPreview( AmigaScreen &screen, int view );

#endif	/* _TRACK_PREVIEW */
