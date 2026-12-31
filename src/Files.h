/**************************************************************************

    Files.h - Opens a file whose name is in UTF-8, on any system

 **************************************************************************/

#ifndef _FILES
#define _FILES

#include <stdio.h>
#include <filesystem>
#include <string>

inline FILE *OpenToRead( const std::string &name )
{
#ifdef _WIN32
	return _wfopen(std::filesystem::u8path(name).c_str(), L"rb");
#else
	return fopen(name.c_str(), "rb");
#endif
}

#endif	/* _FILES */
