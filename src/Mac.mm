/**************************************************************************

    Mac.mm - The menus of the application on macOS

 **************************************************************************/

#import <Cocoa/Cocoa.h>

// SDL gives every application a menu of services.  macOS fills it when an arrow or a function key
// is pressed for the first time, and asks other programs what to put there: the game then stood
// still, for more than two seconds on a Mac with a processor of Intel
void RemoveServicesMenu( void )
{
	NSMenu *services = [NSApp servicesMenu];
	NSMenu *bar = [NSApp mainMenu];

	if (!services || ![bar numberOfItems])
		return;
	for (NSMenuItem *item in [[[bar itemAtIndex:0] submenu] itemArray])
		if ([item submenu] == services)
		{
			[[item menu] removeItem:item];
			break;
		}
	[NSApp setServicesMenu:nil];
}
