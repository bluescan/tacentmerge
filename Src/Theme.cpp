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
  namespace
  {
    // VSCode-like Light table.
    Colours const LightTable =
    {
      tColour4b(255, 255, 255),  // background
      tColour4b(30, 30, 30),     // text
      tColour4b(0, 102, 204),    // caret
      tColour4b(173, 214, 255),  // selection
      tColour4b(240, 240, 240),  // caretLine
      tColour4b(246, 246, 248),  // marginBackground
      tColour4b(140, 140, 145),  // marginText
      tColour4b(200, 200, 205),  // foldLine
      tColour4b(0, 70, 160),     // keyword
      tColour4b(163, 21, 21),    // string
      tColour4b(0, 128, 0),      // comment
      tColour4b(9, 134, 88),     // number
      tColour4b(128, 0, 128),    // preproc
      tColour4b(30, 30, 30),     // operator
      tColour4b(30, 30, 30),     // identifier
      tColour4b(150, 150, 155),  // placeholderFore
      tColour4b(240, 240, 244),  // placeholderBack
      tColour4b(236, 238, 242),  // stripNeutral
      tColour4b(245, 165, 165),  // stripRed
      tColour4b(150, 215, 150),  // stripGreen
      tColour4b(168, 168, 176),  // stripThumb
    };

    // VSCode-like Dark table (the default).
    Colours const DarkTable =
    {
      tColour4b(30, 30, 30),     // background
      tColour4b(220, 220, 220),  // text
      tColour4b(242, 242, 242),  // caret
      tColour4b(38, 79, 120),    // selection
      tColour4b(45, 45, 48),     // caretLine
      tColour4b(30, 30, 30),     // marginBackground
      tColour4b(133, 133, 133),  // marginText
      tColour4b(133, 133, 133),  // foldLine
      tColour4b(86, 156, 214),   // keyword
      tColour4b(206, 145, 120),  // string
      tColour4b(106, 153, 85),   // comment
      tColour4b(181, 206, 168),  // number
      tColour4b(197, 134, 192),  // preproc
      tColour4b(220, 220, 220),  // operator
      tColour4b(220, 220, 220),  // identifier
      tColour4b(180, 180, 185),  // placeholderFore
      tColour4b(45, 45, 48),     // placeholderBack
      tColour4b(50, 50, 55),     // stripNeutral
      tColour4b(95, 52, 52),     // stripRed
      tColour4b(45, 78, 45),     // stripGreen
      tColour4b(112, 112, 124),  // stripThumb
    };
  }

  Colours const& LightColours() { return LightTable; }
  Colours const& DarkColours()  { return DarkTable; }
  Colours const& Table(Mode m) { return (m == Light) ? LightTable : DarkTable; }

  Mode DefaultMode() { return Dark; }

  int ParseMode(tString const& name)
  {
    tString n = name.Lower();
    if (n == tString("dark")  || n == tString("d"))   return Dark;
    if (n == tString("light") || n == tString("l"))   return Light;
    return -1;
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

  static WinColorRef ToRef(tColour4b const& c) { return RGB(c.R, c.G, c.B); }

  static void SetStyle(WinHwnd h, int style, tColour4b const& fore, tColour4b const& back)
  {
    Editor::Send(h, M::StyleSetFore, style, ToRef(fore));
    Editor::Send(h, M::StyleSetBack, style, ToRef(back));
  }

  static void SetFontOnStyles(WinHwnd h, tString const& fontName, int fontSize)
  {
    // Font + size for the whole common style range: covers styles 0-9, the
    // margin/fold styles 28-34, and every language style in between.
    for (int style = 0; style <= 64; style++)
    {
      Editor::Send(h, M::StyleSetFont, style, reinterpret_cast<WinWParam>(reinterpret_cast<const void*>(fontName.Chz())));
      Editor::Send(h, M::StyleSetSize, style, fontSize);
    }
  }

  void ApplyTheme(WinHwnd h, tString const& fontName, Mode mode, int fontSize)
  {
    Colours const& c = Table(mode);
    SetFontOnStyles(h, fontName, fontSize);

    // Give EVERY style in the common range the theme's foreground + background.
    // We set each style explicitly (rather than relying on StyleClearAll) because
    // in this Scintilla build StyleClearAll (2050) resets styles to the factory
    // WHITE background instead of copying style 0 across, which left the editor's
    // background white in dark mode. Setting 0-64 here guarantees no white text
    // background (or black-on-white text) survives, whatever lexer is in use.
    for (int s = 0; s <= 64; s++)
      SetStyle(h, s, c.text, c.background);

    // Language-specific foreground colours (backgrounds already set above).
    Editor::Send(h, M::StyleSetFore, 1,  ToRef(c.keyword));    // Keyword
    Editor::Send(h, M::StyleSetFore, 2,  ToRef(c.comment));    // Comment (Python) / preproc (CPP)
    Editor::Send(h, M::StyleSetFore, 4,  ToRef(c.string));     // String (CPP)
    Editor::Send(h, M::StyleSetFore, 5,  ToRef(c.string));     // Character
    Editor::Send(h, M::StyleSetFore, 6,  ToRef(c.number));     // Number
    Editor::Send(h, M::StyleSetFore, 7,  ToRef(c.preproc));    // Preprocessor (CPP)
    Editor::Send(h, M::StyleSetFore, 8,  ToRef(c.operator_));  // Operator
    Editor::Send(h, M::StyleSetFore, 9,  ToRef(c.identifier)); // Identifier
    Editor::Send(h, M::StyleSetFore, 12, ToRef(c.comment));    // Comment (CPP)
    Editor::Send(h, M::StyleSetFore, 18, ToRef(c.string));     // String (Python)
    Editor::Send(h, M::StyleSetFore, 19, ToRef(c.number));     // Number (Python)

    // Placeholder (collapsed hunk) style.
    Editor::Send(h, M::StyleSetFore, 10, ToRef(c.placeholderFore));
    Editor::Send(h, M::StyleSetBack, 10, ToRef(c.placeholderBack));

    // Caret / selection.
    Editor::Send(h, M::SetCaretFore,     ToRef(c.caret));
    Editor::Send(h, M::SetSelBack,       1, ToRef(c.selection));
    // Keep the selection a semi-transparent highlight (not an opaque fill) so
    // the selected text stays readable instead of being covered by a solid band.
    Editor::Send(h, M::SetSelAlpha,      (mode == Dark) ? 170 : 230);
    Editor::Send(h, M::SetCaretLineBack, 1, ToRef(c.caretLine));

    // Line number margin.
    Editor::Send(h, M::StyleSetFore, 34, ToRef(c.marginText));
    Editor::Send(h, M::StyleSetBack, 34, ToRef(c.marginBackground));

    // Folding.
    Editor::Send(h, M::SetFoldMarginColour,   1, ToRef(c.marginBackground));
    Editor::Send(h, M::SetFoldMarginHiColour, 1, ToRef(c.marginBackground));
    Editor::Send(h, M::StyleSetFore, 28, ToRef(c.marginText));
    Editor::Send(h, M::StyleSetBack, 28, ToRef(c.marginBackground));
    Editor::Send(h, M::StyleSetFore, 29, ToRef(c.marginText));
    Editor::Send(h, M::StyleSetBack, 29, ToRef(c.marginBackground));
    Editor::Send(h, M::StyleSetFore, 30, ToRef(c.marginText));
    Editor::Send(h, M::StyleSetBack, 30, ToRef(c.marginBackground));
    Editor::Send(h, M::StyleSetFore, 31, ToRef(c.marginText));
    Editor::Send(h, M::StyleSetBack, 31, ToRef(c.marginBackground));
  }

  static void SetDarkModeAttr(WinHwnd h, bool dark)
  {
    if (!h) return;
    // DWMWA_USE_IMMERSIVE_DARK_MODE. Same approach as tacentview: both the
    // Win10-era value (19) and the Win11 value (20) are set so the right one
    // takes effect regardless of the OS build.
    const int DWMWA_USE_IMMERSIVE_DARK_MODE_A = 19;
    const int DWMWA_USE_IMMERSIVE_DARK_MODE_B = 20;
    BOOL b = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE_A, &b, sizeof(b));
    DwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE_B, &b, sizeof(b));
  }

  void ApplyTitleBar(WinHwnd h, bool dark)
  {
#if defined(PLATFORM_WINDOWS)
    if (!h) return;
    SetDarkModeAttr(h, dark);
#endif
  }

#if defined(PLATFORM_WINDOWS)
  // --- Owner-drawn scrollbars ---------------------------------------------
  // On Windows 11 (26xxx) DWMWA_USE_IMMERSIVE_DARK_MODE darkens the top-level
  // title bar but is IGNORED for the scrollbars of WS_CHILD windows. A
  // standalone test confirmed this: the title bar went dark while a child
  // control's WS_VSCROLL scrollbar stayed light. So we subclass each panel's
  // native scrollbar and paint it with the theme colours ourselves. Every
  // message but WM_PAINT is forwarded to the original procedure, so the
  // scrollbar keeps working (arrows, drag, track clicks) exactly as before.

  static bool sChromeDark = true;
  static const WinLongPtr kSbMark = 0x5342524B; // 'SBRL'

  // --- Diff markers on the scrollbars -------------------------------------
  // Per-scrollbar list of track fractions (0..1) where diffs occur. The app
  // (MergeView) sets these from the diff; DarkScrollBarProc paints a small tick
  // at each one. A fixed-size table is plenty (a few panels, one vscroll each).
  struct SbMarker { WinHwnd h; int n; float* frac; }; // frac is heap, length n
  static SbMarker sMk[16];
  static int sMkN = 0;

  static void StoreMk(WinHwnd scroll, float const* fr, int n)
  {
    if (n < 0) n = 0;
    auto set = [&](SbMarker& m)
    {
      delete[] m.frac;
      m.n = n;
      m.frac = (n > 0) ? new float[n] : nullptr;
      if (n > 0) for (int q = 0; q < n; q++) m.frac[q] = fr[q];
    };
    for (int i = 0; i < sMkN; i++)
      if (sMk[i].h == scroll) { set(sMk[i]); return; }
    if (sMkN < 16) { sMk[sMkN].h = scroll; set(sMk[sMkN]); sMkN++; }
  }

  static float const* FindMk(WinHwnd scroll, int& n)
  {
    for (int i = 0; i < sMkN; i++)
      if (sMk[i].h == scroll) { n = sMk[i].n; return sMk[i].frac; }
    n = 0;
    return nullptr;
  }

  void SetScrollbarMarkers(WinHwnd scroll, float const* fr, int n)
  {
    StoreMk(scroll, fr, n);
  }

  static void FillTri(HDC hdc, POINT tri[3], COLORREF col)
  {
    HBRUSH b = CreateSolidBrush(col);
    HPEN pen = CreatePen(PS_SOLID, 1, col);
    HGDIOBJ ob = SelectObject(hdc, b);
    HGDIOBJ op = SelectObject(hdc, pen);
    Polygon(hdc, tri, 3);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(b);
    DeleteObject(pen);
  }

  static LRESULT CALLBACK DarkScrollBarProc(WinHwnd sb, UINT msg, WinWParam w, WinLParam l)
  {
    if (msg == WM_PAINT)
    {
      PAINTSTRUCT ps{};
      HDC hdc = BeginPaint(sb, &ps);
      RECT rc{}; GetClientRect(sb, &rc);
      const int W = rc.right - rc.left;
      const int H = rc.bottom - rc.top;
      const bool vert = (GetWindowLongPtrW(sb, GWL_STYLE) & SBS_HORZ) == 0;

      const COLORREF track = sChromeDark ? RGB(45, 45, 48)   : RGB(238, 238, 242);
      const COLORREF thumb = sChromeDark ? RGB(96, 96, 102)  : RGB(196, 196, 202);
      const COLORREF arrow = sChromeDark ? RGB(150, 150, 155): RGB(110, 110, 118);

      HBRUSH bTrack = CreateSolidBrush(track);
      FillRect(hdc, &rc, bTrack);

      const int thick = vert ? W : H;  // bar thickness
      const int len = vert ? H : W;    // full length
      const int abtn = thick;         // one arrow-button cell ~ thickness

      SCROLLINFO si{}; si.cbSize = sizeof(si); si.fMask = SIF_ALL;
      GetScrollInfo(sb, SB_CTL, &si);
      const double denom = (double)(si.nMax - si.nMin + si.nPage);
      double tPos = 0.0, tLen = 0.0;
      if (denom > 1.0)
      {
        const double usable = (double)(len - 2 * abtn);
        tPos = (double)(si.nPos - si.nMin) / denom * usable;
        tLen = (double)(si.nPage) / denom * usable;
        if (tLen < (double)thick) tLen = (double)thick;
      }
      if (tLen > 0.0)
      {
        RECT tr{};
        if (vert)
        {
          tr.left = 0; tr.right = W;
          tr.top = (int)(abtn + tPos); tr.bottom = (int)(abtn + tPos + tLen);
        }
        else
        {
          tr.top = 0; tr.bottom = H;
          tr.left = (int)(abtn + tPos); tr.right = (int)(abtn + tPos + tLen);
        }
        HBRUSH bThumb = CreateSolidBrush(thumb);
        FillRect(hdc, &tr, bThumb);
        DeleteObject(bThumb);
      }

      if (vert)
      {
        POINT up[3] = { { W / 2, 3 }, { W - 3, abtn - 4 }, { 3, abtn - 4 } };
        POINT dn[3] = { { W / 2, H - 3 }, { 3, H - abtn + 4 }, { W - 3, H - abtn + 4 } };
        FillTri(hdc, up, arrow);
        FillTri(hdc, dn, arrow);
      }
      else
      {
        POINT lf[3] = { { 3, H / 2 }, { abtn - 4, 3 }, { abtn - 4, H - 3 } };
        POINT rt[3] = { { W - 3, H / 2 }, { W - abtn + 4, H - 3 }, { W - abtn + 4, 3 } };
        FillTri(hdc, lf, arrow);
        FillTri(hdc, rt, arrow);
      }

      // Diff markers: small ticks on the track showing where diffs are. Drawn
      // last so they stay visible even where the thumb overlaps them.
      {
        int mn = 0;
        float const* mf = FindMk(sb, mn);
        if (vert && mn > 0)
        {
          const COLORREF mk = sChromeDark ? RGB(170, 185, 215) : RGB(110, 125, 155);
          HBRUSH bMk = CreateSolidBrush(mk);
          const int margin = (W >= 12) ? W / 4 : 2;
          for (int i = 0; i < mn; i++)
          {
            const int y = (int)(abtn + (double)mf[i] * (len - 2 * abtn));
            RECT r = { margin, y, W - margin, y + 2 };
            FillRect(hdc, &r, bMk);
          }
          DeleteObject(bMk);
        }
      }

      DeleteObject(bTrack);
      EndPaint(sb, &ps);
      return 0;
    }
    return DefWindowProcW(sb, msg, w, l);
  }

  static void SubclassScrollbar(HWND sb)
  {
    if (!sb) return;
    if (GetWindowLongPtrW(sb, GWLP_USERDATA) != kSbMark)
    {
      SetWindowLongPtrW(sb, GWLP_WNDPROC, (WinLongPtr)&DarkScrollBarProc);
      SetWindowLongPtrW(sb, GWLP_USERDATA, kSbMark);
    }
    InvalidateRect(sb, nullptr, TRUE); // repaint; also refreshes after a theme change
  }

  static BOOL CALLBACK SubclassScrollsOnChild(HWND child, WinLParam)
  {
    HWND sb1 = FindWindowExW(child, nullptr, L"ScrollBar", nullptr);
    SubclassScrollbar(sb1);
    HWND sb2 = sb1 ? FindWindowExW(child, sb1, L"ScrollBar", nullptr) : nullptr;
    SubclassScrollbar(sb2);
    return TRUE;
  }

  // Darken (or lighten) the whole set of UI elements the app owns:
  //   * the top window -> title bar / non-client area (DWM immersive dark),
  //   * the HMENU      -> menu bar (best-effort; a no-op on Win11 26xxx),
  //   * every panel    -> its native scrollbars (owner-drawn dark/light).
  void ApplyWindowTheme(WinHwnd h, bool dark)
  {
    if (!h) return;
    sChromeDark = dark;

    // Title bar (non-client): DWM immersive dark reliably darkens this.
    SetDarkModeAttr(h, dark);

    // Attached menu bar + popups: best-effort (harmless to set).
    HMENU menu = GetMenu(h);
    if (menu)
    {
      SetDarkModeAttr(reinterpret_cast<WinHwnd>(menu), dark);
      DrawMenuBar(h);
    }

    // Every child panel's native scrollbars: owner-drawn (DWM does not reach them).
    EnumChildWindows(h, &SubclassScrollsOnChild, 0);
  }
#else
  void ApplyWindowTheme(WinHwnd h, bool dark) { (void)h; (void)dark; }
#endif
}
