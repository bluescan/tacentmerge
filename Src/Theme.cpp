#include "Theme.h"
#include "Editor.h"
#include <windows.h>
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <SciLexer.h>
#include <Foundation/tStandard.h>

using namespace tStd;
using M = Scintilla::Message;

namespace Theme
{
  namespace
  {
    WinColorRef CBackground()       { return RGB(255, 255, 255); }
    WinColorRef CText()             { return RGB(24, 26, 27); }
    WinColorRef CCaret()            { return RGB(0, 102, 204); }
    WinColorRef CSelection()        { return RGB(214, 229, 255); }
    WinColorRef CMarginBackground() { return RGB(246, 246, 248); }
    WinColorRef CMarginText()       { return RGB(140, 140, 145); }
    WinColorRef CFoldLine()         { return RGB(200, 200, 205); }
    WinColorRef CKeyword()          { return RGB(0, 70, 160); }
    WinColorRef CString()           { return RGB(160, 60, 20); }
    WinColorRef CComment()          { return RGB(110, 130, 110); }
    WinColorRef CNumber()           { return RGB(140, 60, 140); }
    WinColorRef CPreproc()          { return RGB(0, 110, 90); }
  }

  int LexerForFile(tString const& fileName)
  {
    tString lower = fileName.Lower();
    auto HasSuffix = [&lower](tString const& s)
    {
      int n = lower.Length();
      int m = s.Length();
      if (n < m) return false;
      return lower.Mid(n - m, m) == s;
    };
    if (HasSuffix(".cpp") || HasSuffix(".cc") || HasSuffix(".cxx") || HasSuffix(".c") ||
        HasSuffix(".hpp") || HasSuffix(".hh") || HasSuffix(".hxx") || HasSuffix(".h") ||
        HasSuffix(".inl") || HasSuffix(".ipp"))
      return SCLEX_CPP;
    if (HasSuffix(".py"))  return SCLEX_PYTHON;
    if (HasSuffix(".xml") || HasSuffix(".xsl") || HasSuffix(".xaml")) return SCLEX_XML;
    if (HasSuffix(".html") || HasSuffix(".htm")) return SCLEX_HTML;
    if (HasSuffix(".lua")) return SCLEX_LUA;
    if (HasSuffix(".sh") || HasSuffix(".bash")) return SCLEX_BASH;
    if (HasSuffix(".cmake") || HasSuffix("CMakeLists.txt")) return SCLEX_CMAKE;
    if (HasSuffix(".ini") || HasSuffix(".conf")) return SCLEX_CONF;
    if (HasSuffix("makefile")) return SCLEX_MAKEFILE;
    return SCLEX_NULL;
  }

  static void SetStyle(WinHwnd h, int style, WinColorRef foreground, WinColorRef background)
  {
    Editor::Send(h, M::StyleSetFore, style, foreground);
    Editor::Send(h, M::StyleSetBack, style, background);
  }

  static void SetFontOnStyles(WinHwnd h, tString const& fontName, int fontSize)
  {
    for (int style = 0; style < 10; style++)
    {
      Editor::Send(h, M::StyleSetFont, style, reinterpret_cast<WinWParam>(reinterpret_cast<const void*>(fontName.Chz())));
      Editor::Send(h, M::StyleSetSize, style, fontSize);
    }
    // Fold + line number margin styles.
    for (int style = 28; style <= 34; style++)
    {
      Editor::Send(h, M::StyleSetFont, style, reinterpret_cast<WinWParam>(reinterpret_cast<const void*>(fontName.Chz())));
      Editor::Send(h, M::StyleSetSize, style, fontSize);
    }
  }

  void ApplyTheme(WinHwnd h, tString const& fontName, int fontSize)
  {
    SetFontOnStyles(h, fontName, fontSize);

    // Default style.
    SetStyle(h, 0, CText(), CBackground());
    Editor::Send(h, M::StyleSetFont, 0, reinterpret_cast<WinWParam>(reinterpret_cast<const void*>(fontName.Chz())));

    // Common language styles (best effort per lexer).
    SetStyle(h, 1, CKeyword(), CBackground());     // Keyword
    SetStyle(h, 2, CText(), CBackground());        // Comment (Python) / preproc (CPP)
    SetStyle(h, 4, CString(), CBackground());      // String (CPP)
    SetStyle(h, 5, CString(), CBackground());      // Character
    SetStyle(h, 6, CComment(), CBackground());     // Number
    SetStyle(h, 7, CPreproc(), CBackground());     // Preprocessor (CPP)
    SetStyle(h, 8, CComment(), CBackground());     // Operator
    SetStyle(h, 9, CNumber(), CBackground());      // Identifier
    SetStyle(h, 12, CComment(), CBackground());    // Comment (CPP)
    SetStyle(h, 18, CString(), CBackground());     // String (Python)
    SetStyle(h, 19, CComment(), CBackground());    // Number (Python)

    // Caret / selection.
    Editor::Send(h, M::SetCaretFore, CCaret());
    Editor::Send(h, M::SetSelBack, 1, CSelection());
    Editor::Send(h, M::SetSelAlpha, 200);
    Editor::Send(h, M::SetCaretLineBack, 1, RGB(240, 243, 250));

    // Line number margin.
    Editor::Send(h, M::StyleSetFore, 34, CMarginText());
    Editor::Send(h, M::StyleSetBack, 34, CMarginBackground());

    // Folding.
    Editor::Send(h, M::SetFoldMarginColour, 1, CMarginBackground());
    Editor::Send(h, M::SetFoldMarginHiColour, 1, CMarginBackground());
    Editor::Send(h, M::StyleSetFore, 28, CMarginText());
    Editor::Send(h, M::StyleSetBack, 28, CMarginBackground());
    Editor::Send(h, M::StyleSetFore, 29, CMarginText());
    Editor::Send(h, M::StyleSetBack, 29, CMarginBackground());
    Editor::Send(h, M::StyleSetFore, 30, CMarginText());
    Editor::Send(h, M::StyleSetBack, 30, CMarginBackground());
    Editor::Send(h, M::StyleSetFore, 31, CMarginText());
    Editor::Send(h, M::StyleSetBack, 31, CMarginBackground());
  }
}
