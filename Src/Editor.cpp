#include "Editor.h"
#include "Theme.h"
#include <windows.h>
#include <Scintilla.h>
#include <ScintillaTypes.h>
#include <ScintillaMessages.h>
#include <ScintillaStructures.h>
#include <ILexer.h>
#include <Lexilla.h>
#include <Foundation/tStandard.h>

using namespace tStd;
using M = Scintilla::Message;

WinHwnd Editor::Create(WinHwnd parent)
{
`tWinHwnd h = CreateWindowExW(
`t`t0,
`t`treinterpret_cast<LPCWSTR>(L"SCINTILLA"),
`t`treinterpret_cast<LPCWSTR>(L""),
`t`tWS_CHILD | WS_VISIBLE | WS_TABSTOP,
`t`t0, 0, 100, 100,
`t`tparent,
`t`tnullptr,
`t`treinterpret_cast<WinHInstance>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)),
`t`tnullptr);
`tif (!h) return nullptr;
`treturn h;
}

void Editor::SetText(WinHwnd h, tString const& text)
{
`tSend(h, M::SetText, 0, reinterpret_cast<WinLParam>(reinterpret_cast<const void*>(text.Chz())));
}

tString Editor::GetText(WinHwnd h)
{
`tint len = int(Send(h, M::GetTextLength));
`ttString out;
`tif (len > 0)
`t{
`t`tout.SetLength(len);
`t`tScintilla::TextRange tr{};
`t`ttr.chrg.cpMin = 0;
`t`ttr.chrg.cpMax = len;
`t`ttr.lpstrText = out.Txt();
`t`tSend(h, M::GetTextRange, 0, reinterpret_cast<WinLParam>(&tr));
`t`tint copied = int(tr.chrg.cpMax - tr.chrg.cpMin);
`t`tif (copied < len) out.SetLength(copied, false);
`t}
`treturn out;
}

void Editor::SetReadOnly(WinHwnd h, bool readOnly)
{
`tSend(h, M::SetReadOnly, readOnly ? 1 : 0);
}

void Editor::SetVerticalScrollbarVisible(WinHwnd h, bool visible)
{
`tSend(h, M::SetVScrollBar, visible ? 1 : 0);
}

void Editor::SetLexer(WinHwnd h, int lexer)
{
`tif (lexer < 0) return; // SCLEX_NULL: leave as plain text.
`tconst char* name = LexerNameFromID(lexer);
`tif (!name) return;
`tILexer5* lex = CreateLexer(name);
`tif (!lex) return;
`tSend(h, M::SetILexer, 0, reinterpret_cast<WinLParam>(lex));
}

void Editor::SetTabWidth(WinHwnd h, int width)
{
`tSend(h, M::SetTabWidth, width);
`tSend(h, M::SetIndent, width);
}

WinLResult Editor::Send(WinHwnd h, int message, WinWParam w, WinLParam l)
{
`treturn SendMessageW(h, message, w, l);
}

WinLResult Editor::Send(WinHwnd h, Scintilla::Message msg, WinWParam w, WinLParam l)
{
`treturn Send(h, static_cast<int>(msg), w, l);
}

int Editor::GetLineCount(WinHwnd h)
{
`treturn int(Send(h, M::GetLineCount));
}

int Editor::FirstVisibleLine(WinHwnd h)
{
`treturn int(Send(h, M::GetFirstVisibleLine));
}

void Editor::EnsureLineVisible(WinHwnd h, int line)
{
`tSend(h, M::EnsureVisible, line);
}

void Editor::SetVerticalScroll(WinHwnd h, int pos)
{
`tSend(h, M::SetFirstVisibleLine, pos);
}

void Editor::SetCaretLine(WinHwnd h, int line)
{
`tint pos = int(Send(h, M::PositionFromLine, line));
`tSend(h, M::SetCurrentPos, pos);
}

void Editor::ChangeFold(WinHwnd h, int line, bool folded)
{
`tSend(h, M::SetFoldExpanded, line, folded ? 1 : 0);
}

int Editor::GetFold(WinHwnd h, int line)
{
`treturn int(Send(h, M::GetFoldExpanded, line));
}

void Editor::SetFoldDisplayText(WinHwnd h, tString const& text)
{
`tSend(h, M::SetDefaultFoldDisplayText, 0, reinterpret_cast<WinLParam>(reinterpret_cast<const void*>(text.Chz())));
}

void Editor::MarginSetMask(WinHwnd h, int mask)
{
`tSend(h, M::SetMarginMaskN, 2, mask);
}

void Editor::MarginSetWidth(WinHwnd h, int width)
{
`tSend(h, M::SetMarginWidthN, 2, width);
}

void Editor::SetMarginType(WinHwnd h, int type)
{
`tSend(h, M::SetMarginTypeN, 2, type);
}
