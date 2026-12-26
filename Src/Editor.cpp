// Editor.cpp
#include "Editor.h"
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <ScintillaStructures.h>

namespace tacentmerge
{

using M = Scintilla::Message;

sptr_t Editor::Send(HWND h, unsigned msg, uptr_t w, sptr_t l)
{
	return static_cast<sptr_t>(::SendMessageW(h, msg, w, static_cast<LPARAM>(l)));
}

sptr_t Editor::SendText(HWND h, unsigned msg, uptr_t w, std::string const& text)
{
	return Send(h, msg, w, reinterpret_cast<sptr_t>(static_cast<const void*>(text.c_str())));
}

void Editor::SetText(HWND h, std::string const& text)
{
	Send(h, static_cast<unsigned>(M::SetText), 0,
		reinterpret_cast<sptr_t>(static_cast<const void*>(text.c_str())));
}

std::string Editor::GetText(HWND h)
{
	sptr_t len = Send(h, static_cast<unsigned>(M::GetTextLength));
	if (len <= 0)
		return {};
	std::string out;
	out.resize(static_cast<size_t>(len));
	Scintilla::TextRange tr{};
	tr.chrg.cpMin = 0;
	tr.chrg.cpMax = len;
	tr.lpstrText = out.data();
	Send(h, static_cast<unsigned>(M::GetTextRange), 0,
		reinterpret_cast<sptr_t>(static_cast<const void*>(&tr)));
	out.resize(static_cast<size_t>(tr.chrg.cpMax - tr.chrg.cpMin));
	return out;
}

void Editor::SetReadOnly(HWND h, bool b)
{
	Send(h, static_cast<unsigned>(M::SetReadOnly), b ? 1 : 0, 0);
}

int Editor::LineCount(HWND h)
{
	return static_cast<int>(Send(h, static_cast<unsigned>(M::GetLineCount)));
}

int Editor::FirstVisibleLine(HWND h)
{
	return static_cast<int>(Send(h, static_cast<unsigned>(M::GetFirstVisibleLine)));
}

} // namespace tacentmerge
