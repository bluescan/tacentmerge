// Editor.h - small helpers around a Scintilla window
#ifndef TM_EDITOR_H
#define TM_EDITOR_H

#include <windows.h>
#include <string>
#include <Sci_Position.h>
#include <ScintillaTypes.h>
#include <ScintillaMessages.h>
#include <Scintilla.h>

namespace tacentmerge
{

struct Editor
{
	static sptr_t Send(HWND h, unsigned msg, uptr_t w = 0, sptr_t l = 0);
	static sptr_t SendText(HWND h, unsigned msg, uptr_t w, std::string const& text);
	static void SetText(HWND h, std::string const& text);
	static std::string GetText(HWND h);
	static void SetReadOnly(HWND h, bool b);
	static int LineCount(HWND h);
	static int FirstVisibleLine(HWND h);
};

} // namespace tacentmerge

#endif // TM_EDITOR_H
