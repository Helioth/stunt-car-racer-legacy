/**************************************************************************

    Sound.h - The sound card, which plays the four voices of the Amiga

 **************************************************************************/

#ifndef _SOUND
#define _SOUND

#include <string>

bool LoadSounds( const std::string &folder );
bool OpenSound( void );					// false: the game stays silent
void CloseSound( void );

#endif	/* _SOUND */
