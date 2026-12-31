/**************************************************************************

    Voices.h - The four voices of the Amiga

 **************************************************************************/

#ifndef _VOICES
#define _VOICES

#include <stdint.h>
#include <vector>
#include "Driving.h"

// For a sound card which mixes while the race goes on: it waits between TRUE and FALSE
extern void (*lock_voices)( bool locked );

const char *SampleName( CarSound sound );	// NULL for SOUND_SILENCE
void GiveSample( CarSound sound, const std::vector<int8_t> &values );

void PlaySound( CarSound sound, int volume, int period );	// for car_sound_player
void SetEngineSound( int revs );
void EngineNote( int revs, int *pitch, int *period );		// pitch: 0 to 6, each one an octave higher

// Two channels, left and right
void MixSounds( int16_t *samples, int count, int rate );

#endif	/* _VOICES */
