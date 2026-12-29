#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>
#include <Math/tColour.h>

// Editor styling: colour tables (light/dark), font and lexer detection.
namespace Theme
{
`t// Which colour table to apply. Dark is the default.
`tenum Mode
`t{
`t`tLight,
`t`tDark,
`t`tNumModes
`t};

`t// The named colours used by the editor and window chrome.
`tstruct Colours
`t{
`t`ttColour4b background;
`t`ttColour4b text;
`t`ttColour4b caret;
`t`ttColour4b selection;
`t`ttColour4b caretLine;
`t`ttColour4b marginBackground;
`t`ttColour4b marginText;
`t`ttColour4b foldLine;
`t`ttColour4b keyword;
`t`ttColour4b string;
`t`ttColour4b comment;
`t`ttColour4b number;
`t`ttColour4b preproc;
`t`ttColour4b operator_;
`t`ttColour4b identifier;
`t`ttColour4b placeholderFore;
`t`ttColour4b placeholderBack;
`t`ttColour4b stripNeutral;
`t`ttColour4b stripRed;
`t`ttColour4b stripGreen;
`t`ttColour4b stripThumb;
`t`ttColour4b stripTrack;
`t`ttColour4b stripBorder;
`t`ttColour4b stripAmber;
`t};

`t// The two named tables (VSCode-like).
`tColours const& LightColours();
`tColours const& DarkColours();
`tColours const& Table(Mode m);

`t// The default theme (Dark).
`tMode DefaultMode();

`t// Parse "light"/"dark" (case-insensitive) into a Mode; returns -1 if unknown.
`tint ParseMode(tString const& name);

`t// Pick a Scintilla lexer (sci::Lex*) for a file name/path (UTF-8).
`tint LexerForFile(tString const& fileName);

`t// Apply the chosen colour table, font and size to an editor window.
`tvoid ApplyTheme(WinHwnd h, tString const& fontName, Mode mode, int fontSize = 11);

`t// Make the OS title bar (non-client area) dark or light. No-op off-Windows.
`tvoid ApplyTitleBar(WinHwnd h, bool dark);

`t// Apply the dark/light chrome theme to the window chrome the app owns:
`t//   * the top-level window (non-client / title bar), and
`t//   * the HMENU (top menu bar + popup menus).
`t// Call this once the menu and panels have been created, and again after
`t// any change to the window or panel set. No-op off-Windows.
`tvoid ApplyWindowTheme(WinHwnd h, bool dark);
}
