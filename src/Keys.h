/**************************************************************************

    Keys.h - How the players choose their keys

    The original only asks for them during a pause, and tells it nowhere.  Here
    they can also be seen and chosen from the menus, and they are kept.

 **************************************************************************/

#ifndef _KEYS
#define _KEYS

#include <string>
#include <vector>
#include "AmigaScreen.h"
#include "Controls.h"
#include "FrontEnd.h"
#include "Season.h"

// Each player has his own ones, found again by his name
class PlayersKeys
{
public:
	explicit PlayersKeys( const std::string &save_folder );
	KeySet Of( const std::string &name ) const;
	void Set( const std::string &name, const KeySet &keys );

private:
	struct Player { std::string name; KeySet keys; };
	void Read( const std::string &text );
	std::string Write( void ) const;

	SaveFolder folder;
	std::vector<Player> players;		// only those who have changed something
};

// Those of these players, seen and changed.  The frame of the menus is already on the screen
void ShowKeys( FrontEndHost &host, AmigaScreen &screen, PlayersKeys &players, const std::vector<std::string> &names );

// The five questions of the original.  They are asked twice: after a different answer, everything starts again
class KeyQuestions
{
public:
	KeyQuestions() : step(DONE) {}
	void Start( void );
	void Cancel( void ) { step = DONE; }
	void Wait( double seconds );			// looks at the keys.  The new ones are used after the last answer
	bool Asking( void ) const { return step != DONE; }
	const char *Prompt( void ) const;		// for DrawPause

private:
	enum { TITLE, QUESTION, FAULT, DONE } step;
	bool again;								// the second time
	int question;
	double left;							// seconds, before the next prompt
	KeySet answers;
};

#endif	/* _KEYS */
