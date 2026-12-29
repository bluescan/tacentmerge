#include "Theme.h"
#include "Editor.h"
#include <windows.h>
#include <dwmapi.h>
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <SciLexer.h>
#include <Foundation/tStandard.h>

using namespace tStd;
using M = Scintilla::Message;

namespace Theme
{
`tnamespace
`t{
`t`t// VSCode-like Light table.
`t`tColours const LightTable =
`t`t{
`t`t`ttColour4b(255, 255, 255),  // background
`t`t`ttColour4b(30, 30, 30),     // text
`t`t`ttColour4b(0, 102, 204),    // caret
`t`t`ttColour4b(173, 214, 255),  // selection
`t`t`ttColour4b(240, 240, 240),  // caretLine
`t`t`ttColour4b(246, 246, 248),  // marginBackground
`t`t`ttColour4b(140, 140, 145),  // marginText
`t`t`ttColour4b(200, 200, 205),  // foldLine
`t`t`ttColour4b(0, 70, 160),     // keyword
`t`t`ttColour4b(163, 21, 21),    // string
`t`t`ttColour4b(0, 128, 0),      // comment
`t`t`ttColour4b(9, 134, 88),     // number
`t`t`ttColour4b(128, 0, 128),    // preproc
`t`t`ttColour4b(30, 30, 30),     // operator
`t`t`ttColour4b(30, 30, 30),     // identifier
`t`t`ttColour4b(150, 150, 155),  // placeholderFore
`t`t`ttColour4b(240, 240, 244),  // placeholderBack
`t`t`ttColour4b(236, 238, 242),  // stripNeutral
`t`t`ttColour4b(245, 165, 165),  // stripRed
`t`t`ttColour4b(150, 215, 150),  // stripGreen
`t`t`ttColour4b(168, 168, 176),  // stripThumb
`t`ttColour4b(233, 233, 237),  // stripTrack
`t`ttColour4b(206, 206, 214),  // stripBorder
`t`ttColour4b(185, 125, 20),   // stripAmber
`t`t};

`t`t// VSCode-like Dark table (the default).
`t`tColours const DarkTable =
`t`t{
`t`t`ttColour4b(30, 30, 30),     // background
`t`t`ttColour4b(220, 220, 220),  // text
`t`t`ttColour4b(242, 242, 242),  // caret
`t`t`ttColour4b(38, 79, 120),    // selection
`t`t`ttColour4b(45, 45, 48),     // caretLine
`t`t`ttColour4b(30, 30, 30),     // marginBackground
`t`t`ttColour4b(133, 133, 133),  // marginText
`t`t`ttColour4b(133, 133, 133),  // foldLine
`t`t`ttColour4b(86, 156, 214),   // keyword
`t`t`ttColour4b(206, 145, 120),  // string
`t`t`ttColour4b(106, 153, 85),   // comment
`t`t`ttColour4b(181, 206, 168),  // number
`t`t`ttColour4b(197, 134, 192),  // preproc
`t`t`ttColour4b(220, 220, 220),  // operator
`t`t`ttColour4b(220, 220, 220),  // identifier
`t`t`ttColour4b(180, 180, 185),  // placeholderFore
`t`t`ttColour4b(45, 45, 48),     // placeholderBack
`t`t`ttColour4b(50, 50, 55),     // stripNeutral
`t`t`ttColour4b(95, 52, 52),     // stripRed
`t`t`ttColour4b(45, 78, 45),     // stripGreen
`t`t`ttColour4b(112, 112, 124),  // stripThumb
`t`ttColour4b(44, 44, 48),     // stripTrack
`t`ttColour4b(62, 62, 68),     // stripBorder
`t`ttColour4b(220, 175, 90),   // stripAmber
`t`t};
`t}

`tColours const& LightColours() { return LightTable; }
`tColours const& DarkColours()  { return DarkTable; }
`tColours const& Table(Mode m) { return (m == Light) ? LightTable : DarkTable; }

`tMode DefaultMode() { return Dark; }

`tint ParseMode(tString const& name)
`t{
`t`ttString n = name.Lower();
`t`tif (n == tString("dark")  || n == tString("d"))   return Dark;
`t`tif (n == tString("light") || n == tString("l"))   return Light;
`t`treturn -1;
`t}

`tint LexerForFile(tString const& fileName)
`t{
`t`ttString lower = fileName.Lower();
`t`tauto HasSuffix = [&lower](tString const& s)
`t`t{
`t`t`tint n = lower.Length();
`t`t`tint m = s.Length();
`t`t`tif (n < m) return false;
`t`t`treturn lower.Mid(n - m, m) == s;
`t`t};
`t`tif (HasSuffix(".cpp") || HasSuffix(".cc") || HasSuffix(".cxx") || HasSuffix(".c") ||
`t`t`t`tHasSuffix(".hpp") || HasSuffix(".hh") || HasSuffix(".hxx") || HasSuffix(".h") ||
`t`t`t`tHasSuffix(".inl") || HasSuffix(".ipp"))
`t`t`treturn SCLEX_CPP;
`t`tif (HasSuffix(".py"))  return SCLEX_PYTHON;
`t`tif (HasSuffix(".xml") || HasSuffix(".xsl") || HasSuffix(".xaml")) return SCLEX_XML;
`t`tif (HasSuffix(".html") || HasSuffix(".htm")) return SCLEX_HTML;
`t`tif (HasSuffix(".lua")) return SCLEX_LUA;
`t`tif (HasSuffix(".sh") || HasSuffix(".bash")) return SCLEX_BASH;
`t`tif (HasSuffix(".cmake") || HasSuffix("CMakeLists.txt")) return SCLEX_CMAKE;
`t`tif (HasSuffix(".ini") || HasSuffix(".conf")) return SCLEX_CONF;
`t`tif (HasSuffix("makefile")) return SCLEX_MAKEFILE;
`t`treturn SCLEX_NULL;
`t}

`tstatic WinColorRef ToRef(tColour4b const& c) { return RGB(c.R, c.G, c.B); }

`tstatic void SetStyle(WinHwnd h, int style, tColour4b const& fore, tColour4b const& back)
`t{
`t`tEditor::Send(h, M::StyleSetFore, style, ToRef(fore));
`t`tEditor::Send(h, M::StyleSetBack, style, ToRef(back));
`t}

`tstatic void SetFontOnStyles(WinHwnd h, tString const& fontName, int fontSize)
`t{
`t`t// Font + size for the whole common style range: covers styles 0-9, the
`t`t// margin/fold styles 28-34, and every language style in between.
`t`tfor (int style = 0; style <= 64; style++)
`t`t{
`t`t`tEditor::Send(h, M::StyleSetFont, style, reinterpret_cast<WinWParam>(reinterpret_cast<const void*>(fontName.Chz())));
`t`t`tEditor::Send(h, M::StyleSetSize, style, fontSize);
`t`t}
`t}

`tvoid ApplyTheme(WinHwnd h, tString const& fontName, Mode mode, int fontSize)
`t{
`t`tColours const& c = Table(mode);
`t`tSetFontOnStyles(h, fontName, fontSize);

`t`t// Give EVERY style in the common range the theme's foreground + background.
`t`t// We set each style explicitly (rather than relying on StyleClearAll) because
`t`t// in this Scintilla build StyleClearAll (2050) resets styles to the factory
`t`t// WHITE background instead of copying style 0 across, which left the editor's
`t`t// background white in dark mode. Setting 0-64 here guarantees no white text
`t`t// background (or black-on-white text) survives, whatever lexer is in use.
`t`tfor (int s = 0; s <= 64; s++)
`t`t`tSetStyle(h, s, c.text, c.background);

`t`t// Language-specific foreground colours (backgrounds already set above).
`t`tEditor::Send(h, M::StyleSetFore, 1,  ToRef(c.keyword));    // Keyword
`t`tEditor::Send(h, M::StyleSetFore, 2,  ToRef(c.comment));    // Comment (Python) / preproc (CPP)
`t`tEditor::Send(h, M::StyleSetFore, 4,  ToRef(c.string));     // String (CPP)
`t`tEditor::Send(h, M::StyleSetFore, 5,  ToRef(c.string));     // Character
`t`tEditor::Send(h, M::StyleSetFore, 6,  ToRef(c.number));     // Number
`t`tEditor::Send(h, M::StyleSetFore, 7,  ToRef(c.preproc));    // Preprocessor (CPP)
`t`tEditor::Send(h, M::StyleSetFore, 8,  ToRef(c.operator_));  // Operator
`t`tEditor::Send(h, M::StyleSetFore, 9,  ToRef(c.identifier)); // Identifier
`t`tEditor::Send(h, M::StyleSetFore, 12, ToRef(c.comment));    // Comment (CPP)
`t`tEditor::Send(h, M::StyleSetFore, 18, ToRef(c.string));     // String (Python)
`t`tEditor::Send(h, M::StyleSetFore, 19, ToRef(c.number));     // Number (Python)

`t`t// Placeholder (collapsed hunk) style.
`t`tEditor::Send(h, M::StyleSetFore, 10, ToRef(c.placeholderFore));
`t`tEditor::Send(h, M::StyleSetBack, 10, ToRef(c.placeholderBack));

`t`t// Caret / selection.
`t`tEditor::Send(h, M::SetCaretFore,     ToRef(c.caret));
`t`tEditor::Send(h, M::SetSelBack,       1, ToRef(c.selection));
`t`t// Keep the selection a semi-transparent highlight (not an opaque fill) so
`t`t// the selected text stays readable instead of being covered by a solid band.
`t`tEditor::Send(h, M::SetSelAlpha,      (mode == Dark) ? 170 : 230);
`t`tEditor::Send(h, M::SetCaretLineBack, 1, ToRef(c.caretLine));

`t`t// Line number margin.
`t`tEditor::Send(h, M::StyleSetFore, 34, ToRef(c.marginText));
`t`tEditor::Send(h, M::StyleSetBack, 34, ToRef(c.marginBackground));

`t`t// Folding.
`t`tEditor::Send(h, M::SetFoldMarginColour,   1, ToRef(c.marginBackground));
`t`tEditor::Send(h, M::SetFoldMarginHiColour, 1, ToRef(c.marginBackground));
`t`tEditor::Send(h, M::StyleSetFore, 28, ToRef(c.marginText));
`t`tEditor::Send(h, M::StyleSetBack, 28, ToRef(c.marginBackground));
`t`tEditor::Send(h, M::StyleSetFore, 29, ToRef(c.marginText));
`t`tEditor::Send(h, M::StyleSetBack, 29, ToRef(c.marginBackground));
`t`tEditor::Send(h, M::StyleSetFore, 30, ToRef(c.marginText));
`t`tEditor::Send(h, M::StyleSetBack, 30, ToRef(c.marginBackground));
`t`tEditor::Send(h, M::StyleSetFore, 31, ToRef(c.marginText));
`t`tEditor::Send(h, M::StyleSetBack, 31, ToRef(c.marginBackground));
`t}

`tstatic void SetDarkModeAttr(WinHwnd h, bool dark)
`t{
`t`tif (!h) return;
`t`t// DWMWA_USE_IMMERSIVE_DARK_MODE. Same approach as tacentview: both the
`t`t// Win10-era value (19) and the Win11 value (20) are set so the right one
`t`t// takes effect regardless of the OS build.
`t`tconst int DWMWA_USE_IMMERSIVE_DARK_MODE_A = 19;
`t`tconst int DWMWA_USE_IMMERSIVE_DARK_MODE_B = 20;
`t`tBOOL b = dark ? TRUE : FALSE;
`t`tDwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE_A, &b, sizeof(b));
`t`tDwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE_B, &b, sizeof(b));
`t}

`tvoid ApplyTitleBar(WinHwnd h, bool dark)
`t{
#if defined(PLATFORM_WINDOWS)
`t`tif (!h) return;
`t`tSetDarkModeAttr(h, dark);
#endif
`t}

#if defined(PLATFORM_WINDOWS)

`t// Darken (or lighten) the whole set of UI elements the app owns:
`t//   * the top window -> title bar / non-client area (DWM immersive dark),
`t//   * the HMENU      -> menu bar (best-effort; a no-op on Win11 26xxx).
`tvoid ApplyWindowTheme(WinHwnd h, bool dark)
`t{
`t`tif (!h) return;

`t`t// Title bar (non-client): DWM immersive dark reliably darkens this.
`t`tSetDarkModeAttr(h, dark);

`t`t// Attached menu bar + popups: best-effort (harmless to set).
`t`tHMENU menu = GetMenu(h);
`t`tif (menu)
`t`t{
`t`t`tSetDarkModeAttr(reinterpret_cast<WinHwnd>(menu), dark);
`t`t`tDrawMenuBar(h);
`t`t}
`t}
#else
`tvoid ApplyWindowTheme(WinHwnd h, bool dark) { (void)h; (void)dark; }
#endif
}
