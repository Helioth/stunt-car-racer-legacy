/**************************************************************************

    Bands.h - Cuts a shape of the view into bands without any hollow, for the
              graphics card

 **************************************************************************/

#ifndef _BANDS
#define _BANDS

#include <vector>
#include "TrackView.h"

struct ViewBand				// from one height to another
{
	double top, bottom;
	double top_left, top_right, bottom_left, bottom_right;
};

// Only what the outline surrounds clockwise is kept: a road which bends so much that it is seen
// from below hides nothing, like in the original
void CutIntoBands( const std::vector<ViewPoint> &outline, std::vector<ViewBand> *bands );

#endif	/* _BANDS */
