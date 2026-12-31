/**************************************************************************

    Inflate.h - Unpacks what is inside the PNG pictures

 **************************************************************************/

#ifndef _INFLATE
#define _INFLATE

#include <stdint.h>
#include <vector>

// packed: with the two bytes at the start and the four at the end which PNG adds.
// Returns false if it is damaged
bool Inflate( const std::vector<uint8_t> &packed, std::vector<uint8_t> *unpacked );

#endif	/* _INFLATE */
