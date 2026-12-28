#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>
#include <ScintillaMessages.h>

// Thin Win32 Scintilla wrapper. All text is UTF-8 (tString).
class Editor
{
public:
  static WinHwnd Create(WinHwnd parent);
  static void SetText(WinHwnd h, tString const& text);
  static tString GetText(WinHwnd h);
  static void SetReadOnly(WinHwnd h, bool readOnly);
  static void SetVerticalScrollbarVisible(WinHwnd h, bool visible);
  static void SetLexer(WinHwnd h, int lexer);
  static void SetTabWidth(WinHwnd h, int width);
  static WinLResult Send(WinHwnd h, int message, WinWParam w = 0, WinLParam l = 0);
  static WinLResult Send(WinHwnd h, Scintilla::Message msg, WinWParam w = 0, WinLParam l = 0);
  static int GetLineCount(WinHwnd h);
  static int FirstVisibleLine(WinHwnd h);
  static void EnsureLineVisible(WinHwnd h, int line);
  static void SetVerticalScroll(WinHwnd h, int pos);
  static void SetCaretLine(WinHwnd h, int line);
  static void ChangeFold(WinHwnd h, int line, bool folded);
  static int GetFold(WinHwnd h, int line);
  static void SetFoldDisplayText(WinHwnd h, tString const& text);
  static void MarginSetMask(WinHwnd h, int mask);
  static void MarginSetWidth(WinHwnd h, int width);
  static void SetMarginType(WinHwnd h, int type);
};
