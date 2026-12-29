#include "ScrollbarStrip.h"
#include "Editor.h"
#include <windows.h>
#include <windowsx.h>
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <Foundation/tStandard.h>
#include <Foundation/tArray.h>

using namespace tStd;
using M = Scintilla::Message;

namespace ScrollbarStrip
{
  namespace
  {
    const int kWidth = 18;         // strip width in pixels
    const int kMinThumb = 12;      // minimum draggable thumb height
    const wchar_t kClass[] = L"TacentMergeSbStrip";

    struct StripState
    {
      WinHwnd panel = nullptr;
      Theme::Mode mode = Theme::DefaultMode();
      tArray<Marker> markers;
      bool dragging = false;
      int dragThumbTop = 0;   // thumb top (px) at drag start
      int dragStartY = 0;     // mouse Y (px) at drag start
    };

    StripState* State(WinHwnd h)
    {
      return reinterpret_cast<StripState*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }

    // The palette used to paint the strip for a given theme; the single source
    // of truth is Theme::Table (so a theme change re-colours the strip too).
    struct Palette { COLORREF track, thumb, border, add, del, mod, neutral; };

    COLORREF Ref(tColour4b const& c) { return RGB(c.R, c.G, c.B); }

    Palette PaletteFor(Theme::Mode m)
    {
      Theme::Colours const& c = Theme::Table(m);
      return {
        Ref(c.stripTrack),   // track
        Ref(c.stripThumb),   // thumb
        Ref(c.stripBorder),  // left border
        Ref(c.stripGreen),   // addition (green)
        Ref(c.stripRed),     // deletion (red)
        Ref(c.stripAmber),   // modified (amber)
        Ref(c.stripNeutral), // neutral
      };
    }

    COLORREF ColorFor(Mark mk, Theme::Mode mode)
    {
      Palette p = PaletteFor(mode);
      switch (mk)
      {
        case Mark::Addition:   return p.add;
        case Mark::Deletion:   return p.del;
        case Mark::Modified:   return p.mod;
        case Mark::Neutral:    return p.neutral;
      }
      return p.neutral;
    }

    // Scroll state of the bound panel, in whole-line units.
    struct ScrollInfo { int total; int top; int page; };

    ScrollInfo ScrollInfoFor(WinHwnd panel)
    {
      ScrollInfo si { 1, 0, 1 };
      if (!panel) return si;
      si.total = Editor::GetLineCount(panel);
      if (si.total < 1) si.total = 1;
      si.top = Editor::FirstVisibleLine(panel);
      if (si.top < 0) si.top = 0;
      int lineH = int(Editor::Send(panel, M::TextHeight, 0));
      if (lineH < 1) lineH = 14;
      WinRect rc{}; GetClientRect(panel, &rc);
      int page = (rc.bottom - rc.top) / lineH;
      if (page < 1) page = 1;
      if (page > si.total) page = si.total;
      si.page = page;
      return si;
    }

    // Standard scrollbar thumb geometry (trackH pixels tall).
    RECT ThumbRect(int trackH, int total, int top, int page)
    {
      RECT r { 1, 0, kWidth - 1, 0 };
      if (trackH <= 0) return r;
      if (total <= 1 || page >= total)
      {
        r.top = 0; r.bottom = trackH;      // whole document fits: fill the track
        return r;
      }
      double len = (double)page / (double)total * (double)trackH;
      if (len < (double)kMinThumb) len = (double)kMinThumb;
      int maxTop = trackH - (int)len;
      if (maxTop < 0) maxTop = 0;
      double frac = (double)top / (double)(total - page);
      int t = (int)(frac * (double)maxTop);
      if (t < 0) t = 0;
      if (t > maxTop) t = maxTop;
      r.top = t;
      r.bottom = t + (int)len;
      return r;
    }

    int TopFromThumbTop(int trackH, int total, int page, int thumbTop)
    {
      if (total <= 1 || page >= total) return 0;
      double len = (double)page / (double)total * (double)trackH;
      if (len < (double)kMinThumb) len = (double)kMinThumb;
      int maxTop = trackH - (int)len;
      if (maxTop <= 0) return 0;
      if (thumbTop < 0) thumbTop = 0;
      if (thumbTop > maxTop) thumbTop = maxTop;
      double frac = (double)thumbTop / (double)maxTop;
      int top = (int)(frac * (double)(total - page));
      if (top < 0) top = 0;
      int maxVal = total - page;
      if (top > maxVal) top = maxVal;
      return top;
    }

    void PaintStrip(HDC hdc, WinHwnd h)
    {
      StripState* S = State(h);
      WinRect rc{}; GetClientRect(h, &rc);
      int W = rc.right - rc.left;
      int H = rc.bottom - rc.top;
      Theme::Mode mode = S ? S->mode : Theme::DefaultMode();
      Palette p = PaletteFor(mode);

      HBRUSH bTrack = CreateSolidBrush(p.track);
      FillRect(hdc, &rc, bTrack);

      // Left border line separating the strip from the text.
      HBRUSH bBorder = CreateSolidBrush(p.border);
      RECT bl = { 0, 0, 1, H };
      FillRect(hdc, &bl, bBorder);

      // Thumb.
      if (S && S->panel)
      {
        ScrollInfo si = ScrollInfoFor(S->panel);
        RECT tr = ThumbRect(H, si.total, si.top, si.page);
        if (tr.bottom - tr.top >= 2)
        {
          HBRUSH bThumb = CreateSolidBrush(p.thumb);
          FillRect(hdc, &tr, bThumb);
          DeleteObject(bThumb);
        }
      }

      // Markers, drawn last so they stay visible over the thumb. One brush per
      // type that is present.
      if (S && S->markers.GetNumElements() > 0)
      {
        bool present[4] = { false, false, false, false };
        for (int i = 0; i < S->markers.GetNumElements(); i++)
          present[int(S->markers[i].type)] = true;
        HBRUSH brushes[4] = { nullptr, nullptr, nullptr, nullptr };
        for (int t = 0; t < 4; t++)
          if (present[t]) brushes[t] = CreateSolidBrush(ColorFor((Mark)t, mode));
        for (int i = 0; i < S->markers.GetNumElements(); i++)
        {
          Marker const& mk = S->markers[i];
          int y = (int)(mk.frac * (double)H);
          if (y < 0) y = 0;
          if (y > H - 1) y = H - 1;
          int h = mk.height > 0 ? mk.height : 4;
          RECT r = { 1, y, W - 1, y + h };
          if (r.bottom > H) r.bottom = H;
          FillRect(hdc, &r, brushes[int(mk.type)]);
        }
        for (int t = 0; t < 4; t++)
          if (brushes[t]) DeleteObject(brushes[t]);
      }

      DeleteObject(bBorder);
      DeleteObject(bTrack);
    }

    LRESULT CALLBACK StripProc(WinHwnd h, UINT msg, WinWParam w, WinLParam l)
    {
      StripState* S = State(h);
      switch (msg)
      {
        case WM_NCCREATE:
        {
          WinCreateStruct* cs = reinterpret_cast<WinCreateStruct*>(l);
          SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<WinLongPtr>(cs->lpCreateParams));
          return DefWindowProcW(h, msg, w, l);
        }

        case WM_DESTROY:
          delete S;
          SetWindowLongPtrW(h, GWLP_USERDATA, 0);
          return 0;

        case WM_ERASEBKGND:
          return 1;   // we paint the whole area in WM_PAINT

        case WM_PAINT:
        {
          PAINTSTRUCT ps{};
          HDC hdc = BeginPaint(h, &ps);
          PaintStrip(hdc, h);
          EndPaint(h, &ps);
          return 0;
        }

        case WM_LBUTTONDOWN:
        {
          if (S && S->panel)
          {
            int x = GET_X_LPARAM(l);
            int y = GET_Y_LPARAM(l);
            WinRect rc{}; GetClientRect(h, &rc);
            int trackH = rc.bottom - rc.top;
            ScrollInfo si = ScrollInfoFor(S->panel);
            RECT tr = ThumbRect(trackH, si.total, si.top, si.page);
            if (x >= tr.left && x <= tr.right && y >= tr.top && y <= tr.bottom)
            {
              S->dragging = true;
              S->dragThumbTop = tr.top;
              S->dragStartY = y;
              SetCapture(h);
            }
            else
            {
              int newThumbTop = y - (tr.bottom - tr.top) / 2;
              int top = TopFromThumbTop(trackH, si.total, si.page, newThumbTop);
              Editor::SetVerticalScroll(S->panel, top);
              Invalidate(h);
            }
          }
          return 0;
        }

        case WM_MOUSEMOVE:
        {
          if (S && S->dragging && S->panel)
          {
            int y = GET_Y_LPARAM(l);
            WinRect rc{}; GetClientRect(h, &rc);
            int trackH = rc.bottom - rc.top;
            ScrollInfo si = ScrollInfoFor(S->panel);
            int newThumbTop = S->dragThumbTop + (y - S->dragStartY);
            int top = TopFromThumbTop(trackH, si.total, si.page, newThumbTop);
            Editor::SetVerticalScroll(S->panel, top);
            Invalidate(h);
          }
          return 0;
        }

        case WM_LBUTTONUP:
        {
          if (S && S->dragging)
          {
            S->dragging = false;
            ReleaseCapture();
          }
          return 0;
        }

        case WM_MOUSEWHEEL:
        {
          // Forward to the panel so Scintilla applies its own wheel handling,
          // with correct coordinates.
          if (S && S->panel)
          {
            POINT pt{};
            GetCursorPos(&pt);
            ScreenToClient(S->panel, &pt);
            LPARAM lp = MAKELPARAM((short)pt.x, (short)pt.y) | ((LPARAM)w << 16);
            SendMessageW(S->panel, WM_MOUSEWHEEL, w, lp);
          }
          return 0;
        }
      }
      return DefWindowProcW(h, msg, w, l);
    }
  }

  int Width()
  {
    return kWidth;
  }

  WinHwnd Create(WinHwnd parent, WinHwnd panel, Theme::Mode mode)
  {
    if (!parent) return nullptr;
    static bool sRegistered = false;
    if (!sRegistered)
    {
      WNDCLASSW wc{};
      wc.lpfnWndProc = &StripProc;
      wc.hInstance = GetModuleHandleW(nullptr);
      wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
      wc.hbrBackground = nullptr;      // painted in WM_PAINT
      wc.lpszClassName = kClass;
      if (!RegisterClassW(&wc)) return nullptr;
      sRegistered = true;
    }

    StripState* st = new StripState();
    st->panel = panel;
    st->mode = mode;
    WinHwnd h = CreateWindowExW(
      0,
      kClass,
      reinterpret_cast<LPCWSTR>(L""),
      WS_CHILD | WS_VISIBLE,
      0, 0, kWidth, 100,
      parent,
      nullptr,
      GetModuleHandleW(nullptr),
      st);
    return h;
  }

  void SetMarkers(WinHwnd strip, Marker const* m, int n)
  {
    StripState* S = State(strip);
    if (!S) return;
    S->markers = tArray<Marker>();
    if (m && n > 0)
    {
      S->markers.ResizeTo(n);
      for (int i = 0; i < n; i++) S->markers[i] = m[i];
    }
    Invalidate(strip);
  }

  void SetTheme(WinHwnd strip, Theme::Mode mode)
  {
    StripState* S = State(strip);
    if (!S) return;
    S->mode = mode;
    Invalidate(strip);
  }

  void Invalidate(WinHwnd strip)
  {
    if (strip) InvalidateRect(strip, nullptr, FALSE);
  }
}