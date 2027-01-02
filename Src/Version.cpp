// Version.cpp -- implements the MergeVersion parser.
//
// Version.cmake.h is dual purpose: CMake reads MERGE_VERSION via include(),
// and the compiler (through this file) gets a static MergeVersion::Parser
// instance plus Major/Minor/Revision. Follows the tacentview pattern
// (tacentview/Src/Version.cmake.h + Src/Version.cpp).
//
// The stringified macro argument arrives as:  "MERGE_VERSION" "0.1.0"
// The version text is the last quoted literal in that string.

#include "Version.cmake.h"
#include <Foundation/tString.h>


namespace MergeVersion
{
	int Major = 0;
	int Minor = 0;
	int Revision = 0;
	bool Parsed = false;
}


MergeVersion::Parser::Parser(const char* verStr)
{
	if (Parsed)
		return;

	tList<tStringItem> components;
	tStd::tExplode(components, tString(verStr), '.');

	tStringItem* comp = components.First();		Major = comp->GetAsInt(10);
	comp = comp->Next();							Minor = comp->GetAsInt(10);
	comp = comp->Next();							Revision = comp->GetAsInt(10);
	Parsed = true;
}

