/**************************************************************************

    Damage.h - The roll cage above the driver: the crack which grows with each
               shock, the holes which stay from one race to the next one

 **************************************************************************/

#ifndef _DAMAGE
#define _DAMAGE

#include <stdint.h>

#define HOLES			(10)			// places for them
#define CRACK_COLUMNS	(240)
#define SMASH_UPDATES	(69)			// the first one shows the pieces

struct RollCage
{
	int holes_left;						// places which are still whole
	int smash;							// updates before another hole can be made

	int damage;							// length asked for the crack
	int crack;							// its length
	int line;							// where its end is, 2 to 5
	uint8_t lines[CRACK_COLUMNS];
	uint8_t colours[CRACK_COLUMNS];		// of its upper edge, AMIGA_TRANSPARENT over a hole
	uint8_t covered[CRACK_COLUMNS];		// by a hole made later: 1, 2 and 4 for its lines, from the lowest
};
extern RollCage roll_cage;

void ResetDamage( int holes_left );
bool UpdateDamage( void );				// true: the crack has reached the end

#endif	/* _DAMAGE */
