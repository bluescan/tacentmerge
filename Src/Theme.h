#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>

// Editor styling: colors, font and lexer detection.
namespace Theme
{
  // Pick a Scintilla lexer (sci::Lex*) for a file name/path (UTF-8).
  int LexerForFile(tString const& fileName);
  // Apply the TacentMerge color scheme, font and size to an editor window.
  void ApplyTheme(WinHwnd h, tString const& fontName, int fontSize = 11);
}
