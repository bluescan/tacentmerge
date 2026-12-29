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

namespace MergeVersion
{
`tint Major = 0;
`tint Minor = 0;
`tint Revision = 0;
}

MergeVersion::Parser::Parser(const char* verStr)
{
`t// Locate the last quote (closing quote of the final literal).
`tconst char* close = nullptr;
`tfor (const char* p = verStr; *p; ++p)
`t`tif (*p == '"') close = p;
`tif (!close) return;

`t// Scan back to the opening quote of the same literal.
`tconst char* open = close;
`twhile (open > verStr && *open != '"') --open;
`tif (open == close) return;

`t// Parse up to three dot-separated integers out of the literal.
`tint vals[3] = { 0, 0, 0 };
`tint idx = 0;
`tfor (const char* p = open + 1; p < close && idx < 3; )
`t{
`t`tint val = 0;
`t`tbool any = false;
`t`twhile (p < close && *p >= '0' && *p <= '9')
`t`t{
`t`t`tval = val * 10 + (*p - '0');
`t`t`t++p;
`t`t`tany = true;
`t`t}
`t`tif (any) vals[idx++] = val;
`t`t++p; // skip '.' or any other separator
`t}

`tMajor = vals[0];
`tMinor = vals[1];
`tRevision = vals[2];
}

