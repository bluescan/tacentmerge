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
`tstatic WinHwnd Create(WinHwnd parent);
`tstatic void SetText(WinHwnd h, tString const& text);
`tstatic tString GetText(WinHwnd h);
`tstatic void SetReadOnly(WinHwnd h, bool readOnly);
`tstatic void SetVerticalScrollbarVisible(WinHwnd h, bool visible);
`tstatic void SetLexer(WinHwnd h, int lexer);
`tstatic void SetTabWidth(WinHwnd h, int width);
`tstatic WinLResult Send(WinHwnd h, int message, WinWParam w = 0, WinLParam l = 0);
`tstatic WinLResult Send(WinHwnd h, Scintilla::Message msg, WinWParam w = 0, WinLParam l = 0);
`tstatic int GetLineCount(WinHwnd h);
`tstatic int FirstVisibleLine(WinHwnd h);
`tstatic void EnsureLineVisible(WinHwnd h, int line);
`tstatic void SetVerticalScroll(WinHwnd h, int pos);
`tstatic void SetCaretLine(WinHwnd h, int line);
`tstatic void ChangeFold(WinHwnd h, int line, bool folded);
`tstatic int GetFold(WinHwnd h, int line);
`tstatic void SetFoldDisplayText(WinHwnd h, tString const& text);
`tstatic void MarginSetMask(WinHwnd h, int mask);
`tstatic void MarginSetWidth(WinHwnd h, int width);
`tstatic void SetMarginType(WinHwnd h, int type);
};
