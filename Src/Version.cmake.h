#pragma once
#define set(verStr) namespace MergeVersion { extern int Major, Minor, Revision; struct Parser { Parser(const char*);  }; static Parser parser(#verStr); }

set("MERGE_VERSION" "0.1.0")

#undef set

