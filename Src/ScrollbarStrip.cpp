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
`tnamespace
`t{
`t`tconst int kWidth = 18;         // strip width in pixels
`t`tconst int kMinThumb = 12;      // minimum draggable thumb height
`t`tconst wchar_t kClass[] = L"TacentMergeSbStrip";

`t`tstruct StripState
`t`t{
`t`t`tWinHwnd panel = nullptr;
`t`t`tTheme::Mode mode = Theme::DefaultMode();
`t`t`ttArray<Marker> markers;
`t`t`tbool dragging = false;
`t`t`tint dragThumbTop = 0;   // thumb top (px) at drag start
`t`t`tint dragStartY = 0;     // mouse Y (px) at drag start
`t`t};

`t`tStripState* State(WinHwnd h)
`t`t{
`t`t`treturn reinterpret_cast<StripState*>(GetWindowLongPtrW(h, GWLP_USERDATA));
`t`t}

`t`t// The palette used to paint the strip for a given theme; the single source
`t`t// of truth is Theme::Table (so a theme change re-colours the strip too).
`t`tstruct Palette { COLORREF track, thumb, border, add, del, mod, neutral; };

`t`tCOLORREF Ref(tColour4b const& c) { return RGB(c.R, c.G, c.B); }

`t`tPalette PaletteFor(Theme::Mode m)
`t`t{
`t`t`tTheme::Colours const& c = Theme::Table(m);
`t`t`treturn {
`t`t`t`tRef(c.stripTrack),   // track
`t`t`t`tRef(c.stripThumb),   // thumb
`t`t`t`tRef(c.stripBorder),  // left border
`t`t`t`tRef(c.stripGreen),   // addition (green)
`t`t`t`tRef(c.stripRed),     // deletion (red)
`t`t`t`tRef(c.stripAmber),   // modified (amber)
`t`t`t`tRef(c.stripNeutral), // neutral
`t`t`t};
`t`t}

`t`tCOLORREF ColorFor(Mark mk, Theme::Mode mode)
`t`t{
`t`t`tPalette p = PaletteFor(mode);
`t`t`tswitch (mk)
`t`t`t{
`t`t`t`tcase Mark::Addition:   return p.add;
`t`t`t`tcase Mark::Deletion:   return p.del;
`t`t`t`tcase Mark::Modified:   return p.mod;
`t`t`t`tcase Mark::Neutral:    return p.neutral;
`t`t`t}
`t`t`treturn p.neutral;
`t`t}

`t`t// Scroll state of the bound panel, in whole-line units.
`t`tstruct ScrollInfo { int total; int top; int page; };

`t`tScrollInfo ScrollInfoFor(WinHwnd panel)
`t`t{
`t`t`tScrollInfo si { 1, 0, 1 };
`t`t`tif (!panel) return si;
`t`t`tsi.total = Editor::GetLineCount(panel);
`t`t`tif (si.total < 1) si.total = 1;
`t`t`tsi.top = Editor::FirstVisibleLine(panel);
`t`t`tif (si.top < 0) si.top = 0;
`t`t`tint lineH = int(Editor::Send(panel, M::TextHeight, 0));
`t`t`tif (lineH < 1) lineH = 14;
`t`t`tWinRect rc{}; GetClientRect(panel, &rc);
`t`t`tint page = (rc.bottom - rc.top) / lineH;
`t`t`tif (page < 1) page = 1;
`t`t`tif (page > si.total) page = si.total;
`t`t`tsi.page = page;
`t`t`treturn si;
`t`t}

`t`t// Standard scrollbar thumb geometry (trackH pixels tall).
`t`tRECT ThumbRect(int trackH, int total, int top, int page)
`t`t{
`t`t`tRECT r { 1, 0, kWidth - 1, 0 };
`t`t`tif (trackH <= 0) return r;
`t`t`tif (total <= 1 || page >= total)
`t`t`t{
`t`t`t`tr.top = 0; r.bottom = trackH;      // whole document fits: fill the track
`t`t`t`treturn r;
`t`t`t}
`t`t`tdouble len = (double)page / (double)total * (double)trackH;
`t`t`tif (len < (double)kMinThumb) len = (double)kMinThumb;
`t`t`tint maxTop = trackH - (int)len;
`t`t`tif (maxTop < 0) maxTop = 0;
`t`t`tdouble frac = (double)top / (double)(total - page);
`t`t`tint t = (int)(frac * (double)maxTop);
`t`t`tif (t < 0) t = 0;
`t`t`tif (t > maxTop) t = maxTop;
`t`t`tr.top = t;
`t`t`tr.bottom = t + (int)len;
`t`t`treturn r;
`t`t}

`t`tint TopFromThumbTop(int trackH, int total, int page, int thumbTop)
`t`t{
`t`t`tif (total <= 1 || page >= total) return 0;
`t`t`tdouble len = (double)page / (double)total * (double)trackH;
`t`t`tif (len < (double)kMinThumb) len = (double)kMinThumb;
`t`t`tint maxTop = trackH - (int)len;
`t`t`tif (maxTop <= 0) return 0;
`t`t`tif (thumbTop < 0) thumbTop = 0;
`t`t`tif (thumbTop > maxTop) thumbTop = maxTop;
`t`t`tdouble frac = (double)thumbTop / (double)maxTop;
`t`t`tint top = (int)(frac * (double)(total - page));
`t`t`tif (top < 0) top = 0;
`t`t`tint maxVal = total - page;
`t`t`tif (top > maxVal) top = maxVal;
`t`t`treturn top;
`t`t}

`t`tvoid PaintStrip(HDC hdc, WinHwnd h)
`t`t{
`t`t`tStripState* S = State(h);
`t`t`tWinRect rc{}; GetClientRect(h, &rc);
`t`t`tint W = rc.right - rc.left;
`t`t`tint H = rc.bottom - rc.top;
`t`t`tTheme::Mode mode = S ? S->mode : Theme::DefaultMode();
`t`t`tPalette p = PaletteFor(mode);

`t`t`tHBRUSH bTrack = CreateSolidBrush(p.track);
`t`t`tFillRect(hdc, &rc, bTrack);

`t`t`t// Left border line separating the strip from the text.
`t`t`tHBRUSH bBorder = CreateSolidBrush(p.border);
`t`t`tRECT bl = { 0, 0, 1, H };
`t`t`tFillRect(hdc, &bl, bBorder);

`t`t`t// Thumb.
`t`t`tif (S && S->panel)
`t`t`t{
`t`t`t`tScrollInfo si = ScrollInfoFor(S->panel);
`t`t`t`tRECT tr = ThumbRect(H, si.total, si.top, si.page);
`t`t`t`tif (tr.bottom - tr.top >= 2)
`t`t`t`t{
`t`t`t`t`tHBRUSH bThumb = CreateSolidBrush(p.thumb);
`t`t`t`t`tFillRect(hdc, &tr, bThumb);
`t`t`t`t`tDeleteObject(bThumb);
`t`t`t`t}
`t`t`t}

`t`t`t// Markers, drawn last so they stay visible over the thumb. One brush per
`t`t`t// type that is present.
`t`t`tif (S && S->markers.GetNumElements() > 0)
`t`t`t{
`t`t`t`tbool present[4] = { false, false, false, false };
`t`t`t`tfor (int i = 0; i < S->markers.GetNumElements(); i++)
`t`t`t`t`tpresent[int(S->markers[i].type)] = true;
`t`t`t`tHBRUSH brushes[4] = { nullptr, nullptr, nullptr, nullptr };
`t`t`t`tfor (int t = 0; t < 4; t++)
`t`t`t`t`tif (present[t]) brushes[t] = CreateSolidBrush(ColorFor((Mark)t, mode));
`t`t`t`tfor (int i = 0; i < S->markers.GetNumElements(); i++)
`t`t`t`t{
`t`t`t`t`tMarker const& mk = S->markers[i];
`t`t`t`t`tint y = (int)(mk.frac * (double)H);
`t`t`t`t`tif (y < 0) y = 0;
`t`t`t`t`tif (y > H - 1) y = H - 1;
`t`t`t`t`tint h = mk.height > 0 ? mk.height : 4;
`t`t`t`t`tRECT r = { 1, y, W - 1, y + h };
`t`t`t`t`tif (r.bottom > H) r.bottom = H;
`t`t`t`t`tFillRect(hdc, &r, brushes[int(mk.type)]);
`t`t`t`t}
`t`t`t`tfor (int t = 0; t < 4; t++)
`t`t`t`t`tif (brushes[t]) DeleteObject(brushes[t]);
`t`t`t}

`t`t`tDeleteObject(bBorder);
`t`t`tDeleteObject(bTrack);
`t`t}

`t`tLRESULT CALLBACK StripProc(WinHwnd h, UINT msg, WinWParam w, WinLParam l)
`t`t{
`t`t`tStripState* S = State(h);
`t`t`tswitch (msg)
`t`t`t{
`t`t`t`tcase WM_NCCREATE:
`t`t`t`t{
`t`t`t`t`tWinCreateStruct* cs = reinterpret_cast<WinCreateStruct*>(l);
`t`t`t`t`tSetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<WinLongPtr>(cs->lpCreateParams));
`t`t`t`t`treturn DefWindowProcW(h, msg, w, l);
`t`t`t`t}

`t`t`t`tcase WM_DESTROY:
`t`t`t`t`tdelete S;
`t`t`t`t`tSetWindowLongPtrW(h, GWLP_USERDATA, 0);
`t`t`t`t`treturn 0;

`t`t`t`tcase WM_ERASEBKGND:
`t`t`t`t`treturn 1;   // we paint the whole area in WM_PAINT

`t`t`t`tcase WM_PAINT:
`t`t`t`t{
`t`t`t`t`tPAINTSTRUCT ps{};
`t`t`t`t`tHDC hdc = BeginPaint(h, &ps);
`t`t`t`t`tPaintStrip(hdc, h);
`t`t`t`t`tEndPaint(h, &ps);
`t`t`t`t`treturn 0;
`t`t`t`t}

`t`t`t`tcase WM_LBUTTONDOWN:
`t`t`t`t{
`t`t`t`t`tif (S && S->panel)
`t`t`t`t`t{
`t`t`t`t`t`tint x = GET_X_LPARAM(l);
`t`t`t`t`t`tint y = GET_Y_LPARAM(l);
`t`t`t`t`t`tWinRect rc{}; GetClientRect(h, &rc);
`t`t`t`t`t`tint trackH = rc.bottom - rc.top;
`t`t`t`t`t`tScrollInfo si = ScrollInfoFor(S->panel);
`t`t`t`t`t`tRECT tr = ThumbRect(trackH, si.total, si.top, si.page);
`t`t`t`t`t`tif (x >= tr.left && x <= tr.right && y >= tr.top && y <= tr.bottom)
`t`t`t`t`t`t{
`t`t`t`t`t`t`tS->dragging = true;
`t`t`t`t`t`t`tS->dragThumbTop = tr.top;
`t`t`t`t`t`t`tS->dragStartY = y;
`t`t`t`t`t`t`tSetCapture(h);
`t`t`t`t`t`t}
`t`t`t`t`t`telse
`t`t`t`t`t`t{
`t`t`t`t`t`t`tint newThumbTop = y - (tr.bottom - tr.top) / 2;
`t`t`t`t`t`t`tint top = TopFromThumbTop(trackH, si.total, si.page, newThumbTop);
`t`t`t`t`t`t`tEditor::SetVerticalScroll(S->panel, top);
`t`t`t`t`t`t`tInvalidate(h);
`t`t`t`t`t`t}
`t`t`t`t`t}
`t`t`t`t`treturn 0;
`t`t`t`t}

`t`t`t`tcase WM_MOUSEMOVE:
`t`t`t`t{
`t`t`t`t`tif (S && S->dragging && S->panel)
`t`t`t`t`t{
`t`t`t`t`t`tint y = GET_Y_LPARAM(l);
`t`t`t`t`t`tWinRect rc{}; GetClientRect(h, &rc);
`t`t`t`t`t`tint trackH = rc.bottom - rc.top;
`t`t`t`t`t`tScrollInfo si = ScrollInfoFor(S->panel);
`t`t`t`t`t`tint newThumbTop = S->dragThumbTop + (y - S->dragStartY);
`t`t`t`t`t`tint top = TopFromThumbTop(trackH, si.total, si.page, newThumbTop);
`t`t`t`t`t`tEditor::SetVerticalScroll(S->panel, top);
`t`t`t`t`t`tInvalidate(h);
`t`t`t`t`t}
`t`t`t`t`treturn 0;
`t`t`t`t}

`t`t`t`tcase WM_LBUTTONUP:
`t`t`t`t{
`t`t`t`t`tif (S && S->dragging)
`t`t`t`t`t{
`t`t`t`t`t`tS->dragging = false;
`t`t`t`t`t`tReleaseCapture();
`t`t`t`t`t}
`t`t`t`t`treturn 0;
`t`t`t`t}

`t`t`t`tcase WM_MOUSEWHEEL:
`t`t`t`t{
`t`t`t`t`t// Forward to the panel so Scintilla applies its own wheel handling,
`t`t`t`t`t// with correct coordinates.
`t`t`t`t`tif (S && S->panel)
`t`t`t`t`t{
`t`t`t`t`t`tPOINT pt{};
`t`t`t`t`t`tGetCursorPos(&pt);
`t`t`t`t`t`tScreenToClient(S->panel, &pt);
`t`t`t`t`t`tLPARAM lp = MAKELPARAM((short)pt.x, (short)pt.y) | ((LPARAM)w << 16);
`t`t`t`t`t`tSendMessageW(S->panel, WM_MOUSEWHEEL, w, lp);
`t`t`t`t`t}
`t`t`t`t`treturn 0;
`t`t`t`t}
`t`t`t}
`t`t`treturn DefWindowProcW(h, msg, w, l);
`t`t}
`t}

`tint Width()
`t{
`t`treturn kWidth;
`t}

`tWinHwnd Create(WinHwnd parent, WinHwnd panel, Theme::Mode mode)
`t{
`t`tif (!parent) return nullptr;
`t`tstatic bool sRegistered = false;
`t`tif (!sRegistered)
`t`t{
`t`t`tWNDCLASSW wc{};
`t`t`twc.lpfnWndProc = &StripProc;
`t`t`twc.hInstance = GetModuleHandleW(nullptr);
`t`t`twc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
`t`t`twc.hbrBackground = nullptr;      // painted in WM_PAINT
`t`t`twc.lpszClassName = kClass;
`t`t`tif (!RegisterClassW(&wc)) return nullptr;
`t`t`tsRegistered = true;
`t`t}

`t`tStripState* st = new StripState();
`t`tst->panel = panel;
`t`tst->mode = mode;
`t`tWinHwnd h = CreateWindowExW(
`t`t`t0,
`t`t`tkClass,
`t`t`treinterpret_cast<LPCWSTR>(L""),
`t`t`tWS_CHILD | WS_VISIBLE,
`t`t`t0, 0, kWidth, 100,
`t`t`tparent,
`t`t`tnullptr,
`t`t`tGetModuleHandleW(nullptr),
`t`t`tst);
`t`treturn h;
`t}

`tvoid SetMarkers(WinHwnd strip, Marker const* m, int n)
`t{
`t`tStripState* S = State(strip);
`t`tif (!S) return;
`t`tS->markers = tArray<Marker>();
`t`tif (m && n > 0)
`t`t{
`t`t`tS->markers.ResizeTo(n);
`t`t`tfor (int i = 0; i < n; i++) S->markers[i] = m[i];
`t`t}
`t`tInvalidate(strip);
`t}

`tvoid SetTheme(WinHwnd strip, Theme::Mode mode)
`t{
`t`tStripState* S = State(strip);
`t`tif (!S) return;
`t`tS->mode = mode;
`t`tInvalidate(strip);
`t}

`tvoid Invalidate(WinHwnd strip)
`t{
`t`tif (strip) InvalidateRect(strip, nullptr, FALSE);
`t}
}
