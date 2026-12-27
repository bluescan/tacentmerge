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
  int Major = 0;
  int Minor = 0;
  int Revision = 0;
}

MergeVersion::Parser::Parser(const char* verStr)
{
  // Locate the last quote (closing quote of the final literal).
  const char* close = nullptr;
  for (const char* p = verStr; *p; ++p)
    if (*p == '"') close = p;
  if (!close) return;

  // Scan back to the opening quote of the same literal.
  const char* open = close;
  while (open > verStr && *open != '"') --open;
  if (open == close) return;

  // Parse up to three dot-separated integers out of the literal.
  int vals[3] = { 0, 0, 0 };
  int idx = 0;
  for (const char* p = open + 1; p < close && idx < 3; )
  {
    int val = 0;
    bool any = false;
    while (p < close && *p >= '0' && *p <= '9')
    {
      val = val * 10 + (*p - '0');
      ++p;
      any = true;
    }
    if (any) vals[idx++] = val;
    ++p; // skip '.' or any other separator
  }

  Major = vals[0];
  Minor = vals[1];
  Revision = vals[2];
}

