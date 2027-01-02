#include "ChangeMapStrip.h"
#include <windows.h>
#include <Foundation/tStandard.h>
#include <Foundation/tArray.h>

using namespace tStd;

namespace ChangeMapStrip
{
	namespace
	{
		const int kWidth = 50;
		const wchar_t kClass[] = L"TacentMergeChgMap";

		struct StripState
		{
			Theme::Mode mode = Theme::DefaultMode();
			tArray<Seg> segs;
		};

		StripState* State(WinHwnd h)
		{
			return reinterpret_cast<StripState*>(GetWindowLongPtrW(h, GWLP_USERDATA));
		}

		struct Palette { COLORREF bg, common, del, add, mod; };

		Palette PaletteFor(Theme::Mode m)
		{
			bool dark = (m == Theme::Dark);
			return {
				dark ? RGB(45, 45, 48) : RGB(245, 245, 245),   // bg
				dark ? RGB(70, 70, 75) : RGB(210, 210, 210),   // common (neutral)
				dark ? RGB(200, 80, 80) : RGB(180, 50, 50),    // deletion (RED)
				dark ? RGB(80, 180, 80) : RGB(40, 160, 40),    // addition (GREEN)
				dark ? RGB(80, 120, 200) : RGB(50, 80, 180),   // modification (BLUE)
			};
		}

		int ClampY(int y, int H)
		{
			if (y < 0) return 0;
			if (y > H) return H;
			return y;
		}

		void PaintStrip(HDC hdc, WinHwnd h)
		{
			StripState* S = State(h);
			WinRect rc{}; GetClientRect(h, &rc);
			int W = rc.right - rc.left;
			int H = rc.bottom - rc.top;
			if (W < 2 || H < 2) return;
			Theme::Mode mode = S ? S->mode : Theme::DefaultMode();
			Palette p = PaletteFor(mode);

			// Create all GDI objects ONCE.
			HBRUSH bBg = CreateSolidBrush(p.bg);
			HBRUSH bCommon = CreateSolidBrush(p.common);
			HBRUSH bDel = CreateSolidBrush(p.del);
			HBRUSH bAdd = CreateSolidBrush(p.add);
			HBRUSH bMod = CreateSolidBrush(p.mod);
			HPEN penCommon = CreatePen(PS_SOLID, 1, p.common);
			HPEN penDel = CreatePen(PS_SOLID, 1, p.del);
			HPEN penAdd = CreatePen(PS_SOLID, 1, p.add);
			HPEN penMod = CreatePen(PS_SOLID, 1, p.mod);

			// Double-buffer.
			HDC memDC = CreateCompatibleDC(hdc);
			HBITMAP memBmp = CreateCompatibleBitmap(hdc, W, H);
			HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

			// Background.
			{
				HPEN oldPen = (HPEN)SelectObject(memDC, penCommon);
				HBRUSH oldBr = (HBRUSH)SelectObject(memDC, bBg);
				RECT r = { 0, 0, W, H };
				FillRect(memDC, &r, bBg);
				SelectObject(memDC, oldPen);
				SelectObject(memDC, oldBr);
			}

			if (S && S->segs.GetNumElements() > 0)
			{
				int n = S->segs.GetNumElements();
				// Draw each type as a batch of filled polygons.
				struct { int type; HBRUSH brush; HPEN pen; } batches[] = {
					{ 0, bCommon, penCommon },
					{ 1, bDel,    penDel    },
					{ 2, bAdd,    penAdd    },
					{ 3, bMod,    penMod    },
				};
				for (auto const& b : batches)
				{
					HPEN oldPen = (HPEN)SelectObject(memDC, b.pen);
					HBRUSH oldBr = (HBRUSH)SelectObject(memDC, b.brush);
					for (int i = 0; i < n; i++)
					{
						Seg const& s = S->segs[i];
						if (s.type != b.type) continue;
						int ly0 = ClampY((int)(s.leftTop * (double)H), H);
						int ly1 = ClampY((int)(s.leftBot * (double)H), H);
						int ry0 = ClampY((int)(s.rightTop * (double)H), H);
						int ry1 = ClampY((int)(s.rightBot * (double)H), H);
						// Skip degenerate / near-zero polygons to avoid 1px slivers.
						if ((ly1 - ly0) < 2 && (ry1 - ry0) < 2) continue;
						POINT pts[4] = { {0, ly0}, {W, ry0}, {W, ry1}, {0, ly1} };
						Polygon(memDC, pts, 4);
					}
					SelectObject(memDC, oldPen);
					SelectObject(memDC, oldBr);
				}
			}

			// Blit.
			BitBlt(hdc, 0, 0, W, H, memDC, 0, 0, SRCCOPY);

			// Cleanup.
			SelectObject(memDC, oldBmp);
			DeleteObject(memBmp);
			DeleteDC(memDC);
			DeleteObject(bBg);
			DeleteObject(bCommon);
			DeleteObject(bDel);
			DeleteObject(bAdd);
			DeleteObject(bMod);
			DeleteObject(penCommon);
			DeleteObject(penDel);
			DeleteObject(penAdd);
			DeleteObject(penMod);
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
					return 1;
				case WM_PAINT:
				{
					PAINTSTRUCT ps{};
					HDC hdc = BeginPaint(h, &ps);
					PaintStrip(hdc, h);
					EndPaint(h, &ps);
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

	WinHwnd Create(WinHwnd parent, Theme::Mode mode)
	{
		if (!parent) return nullptr;
		static bool sRegistered = false;
		if (!sRegistered)
		{
			WNDCLASSW wc{};
			wc.lpfnWndProc = &StripProc;
			wc.hInstance = GetModuleHandleW(nullptr);
			wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
			wc.hbrBackground = nullptr;
			wc.lpszClassName = kClass;
			if (!RegisterClassW(&wc)) return nullptr;
			sRegistered = true;
		}
		StripState* st = new StripState();
		st->mode = mode;
		WinHwnd h = CreateWindowExW(
			0, kClass, L"",
			WS_CHILD | WS_VISIBLE,
			0, 0, kWidth, 100,
			parent, nullptr,
			GetModuleHandleW(nullptr), st);
		return h;
	}

	void SetSegments(WinHwnd h, Seg const* segs, int n)
	{
		StripState* S = State(h);
		if (!S) return;
		S->segs = tArray<Seg>();
		if (segs && n > 0)
		{
			S->segs.ResizeTo(n);
			for (int i = 0; i < n; i++) S->segs[i] = segs[i];
		}
		Invalidate(h);
	}

	void SetTheme(WinHwnd h, Theme::Mode mode)
	{
		StripState* S = State(h);
		if (!S) return;
		S->mode = mode;
		Invalidate(h);
	}

	void Invalidate(WinHwnd h)
	{
		if (h) InvalidateRect(h, nullptr, FALSE);
	}
}