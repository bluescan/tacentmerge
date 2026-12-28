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
  // Which colour table to apply. Dark is the default.
  enum Mode
  {
    Light,
    Dark,
    NumModes
  };

  // The named colours used by the editor and window chrome.
  struct Colours
  {
    tColour4b background;
    tColour4b text;
    tColour4b caret;
    tColour4b selection;
    tColour4b caretLine;
    tColour4b marginBackground;
    tColour4b marginText;
    tColour4b foldLine;
    tColour4b keyword;
    tColour4b string;
    tColour4b comment;
    tColour4b number;
    tColour4b preproc;
    tColour4b operator_;
    tColour4b identifier;
    tColour4b placeholderFore;
    tColour4b placeholderBack;
    tColour4b stripNeutral;
    tColour4b stripRed;
    tColour4b stripGreen;
    tColour4b stripThumb;
  };

  // The two named tables (VSCode-like).
  Colours const& LightColours();
  Colours const& DarkColours();
  Colours const& Table(Mode m);

  // The default theme (Dark).
  Mode DefaultMode();

  // Parse "light"/"dark" (case-insensitive) into a Mode; returns -1 if unknown.
  int ParseMode(tString const& name);

  // Pick a Scintilla lexer (sci::Lex*) for a file name/path (UTF-8).
  int LexerForFile(tString const& fileName);

  // Apply the chosen colour table, font and size to an editor window.
  void ApplyTheme(WinHwnd h, tString const& fontName, Mode mode, int fontSize = 11);

  // Make the OS title bar (non-client area) dark or light. No-op off-Windows.
  void ApplyTitleBar(WinHwnd h, bool dark);

  // Apply the dark/light chrome theme to everything the app owns:
  //   * the HMENU (top menu bar + popup menus),
  //   * the top-level window (non-client / title bar), and
  //   * every child window (the Scintilla panels), so their native
  //     scrollbars are drawn dark instead of the default light.
  // Call this once the menu and panels have been created, and again after
  // any change to the window or panel set. No-op off-Windows.
  void ApplyWindowTheme(WinHwnd h, bool dark);

  // Store the diff markers for a panel's scrollbar as a list of track
  // fractions (0 = top/left, 1 = bottom/right). The owner-drawn scrollbar
  // paints a small tick at each one so the diffs are visible at a glance.
  // Passing count 0 clears the stored markers for that scrollbar.
  void SetScrollbarMarkers(WinHwnd scroll, float const* fracs, int count);
}
