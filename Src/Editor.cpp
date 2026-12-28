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
  WinHwnd h = CreateWindowExW(
    0,
    reinterpret_cast<LPCWSTR>(L"SCINTILLA"),
    reinterpret_cast<LPCWSTR>(L""),
    WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP,
    0, 0, 100, 100,
    parent,
    nullptr,
    reinterpret_cast<WinHInstance>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)),
    nullptr);
  if (!h) return nullptr;
  return h;
}

void Editor::SetText(WinHwnd h, tString const& text)
{
  Send(h, M::SetText, 0, reinterpret_cast<WinLParam>(reinterpret_cast<const void*>(text.Chz())));
}

tString Editor::GetText(WinHwnd h)
{
  int len = int(Send(h, M::GetTextLength));
  tString out;
  if (len > 0)
  {
    out.SetLength(len);
    Scintilla::TextRange tr{};
    tr.chrg.cpMin = 0;
    tr.chrg.cpMax = len;
    tr.lpstrText = out.Txt();
    Send(h, M::GetTextRange, 0, reinterpret_cast<WinLParam>(&tr));
    int copied = int(tr.chrg.cpMax - tr.chrg.cpMin);
    if (copied < len) out.SetLength(copied, false);
  }
  return out;
}

void Editor::SetReadOnly(WinHwnd h, bool readOnly)
{
  Send(h, M::SetReadOnly, readOnly ? 1 : 0);
}

void Editor::SetVerticalScrollbarVisible(WinHwnd h, bool visible)
{
  Send(h, M::SetVScrollBar, visible ? 1 : 0);
}

void Editor::SetLexer(WinHwnd h, int lexer)
{
  if (lexer < 0) return; // SCLEX_NULL: leave as plain text.
  const char* name = LexerNameFromID(lexer);
  if (!name) return;
  ILexer5* lex = CreateLexer(name);
  if (!lex) return;
  Send(h, M::SetILexer, 0, reinterpret_cast<WinLParam>(lex));
}

void Editor::SetTabWidth(WinHwnd h, int width)
{
  Send(h, M::SetTabWidth, width);
  Send(h, M::SetIndent, width);
}

WinLResult Editor::Send(WinHwnd h, int message, WinWParam w, WinLParam l)
{
  return SendMessageW(h, message, w, l);
}

WinLResult Editor::Send(WinHwnd h, Scintilla::Message msg, WinWParam w, WinLParam l)
{
  return Send(h, static_cast<int>(msg), w, l);
}

int Editor::GetLineCount(WinHwnd h)
{
  return int(Send(h, M::GetLineCount));
}

int Editor::FirstVisibleLine(WinHwnd h)
{
  return int(Send(h, M::GetFirstVisibleLine));
}

void Editor::EnsureLineVisible(WinHwnd h, int line)
{
  Send(h, M::EnsureVisible, line);
}

void Editor::SetVerticalScroll(WinHwnd h, int pos)
{
  Send(h, M::SetFirstVisibleLine, pos);
}

void Editor::SetCaretLine(WinHwnd h, int line)
{
  int pos = int(Send(h, M::PositionFromLine, line));
  Send(h, M::SetCurrentPos, pos);
}

void Editor::ChangeFold(WinHwnd h, int line, bool folded)
{
  Send(h, M::SetFoldExpanded, line, folded ? 1 : 0);
}

int Editor::GetFold(WinHwnd h, int line)
{
  return int(Send(h, M::GetFoldExpanded, line));
}

void Editor::SetFoldDisplayText(WinHwnd h, tString const& text)
{
  Send(h, M::SetDefaultFoldDisplayText, 0, reinterpret_cast<WinLParam>(reinterpret_cast<const void*>(text.Chz())));
}

void Editor::MarginSetMask(WinHwnd h, int mask)
{
  Send(h, M::SetMarginMaskN, 2, mask);
}

void Editor::MarginSetWidth(WinHwnd h, int width)
{
  Send(h, M::SetMarginWidthN, 2, width);
}

void Editor::SetMarginType(WinHwnd h, int type)
{
  Send(h, M::SetMarginTypeN, 2, type);
}
