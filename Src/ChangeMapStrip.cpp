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

		struct Palette { COLORREF bg, common, aOnly, bOnly, mod; };

		Palette PaletteFor(Theme::Mode m)
		{
			bool dark = (m == Theme::Dark);
			return {
				dark ? RGB(45, 45, 48) : RGB(245, 245, 245),
				dark ? RGB(70, 70, 75) : RGB(210, 210, 210),
				dark ? RGB(200, 80, 80) : RGB(180, 50, 50),
				dark ? RGB(80, 180, 80) : RGB(40, 160, 40),
				dark ? RGB(200, 160, 60) : RGB(180, 140, 40),
			};
		}

		void PaintStrip(HDC hdc, WinHwnd h)
		{
			StripState* S = State(h);
			WinRect rc{}; GetClientRect(h, &rc);
			int W = rc.right - rc.left;
			int H = rc.bottom - rc.top;
			Theme::Mode mode = S ? S->mode : Theme::DefaultMode();
			Palette p = PaletteFor(mode);

			HBRUSH bBg = CreateSolidBrush(p.bg);
			FillRect(hdc, &rc, bBg);
			DeleteObject(bBg);

			if (!S || S->segs.GetNumElements() == 0) return;

			for (int i = 0; i < S->segs.GetNumElements(); i++)
			{
				Seg const& s = S->segs[i];
				if (s.type == 0) // common: thin line across full width
				{
					if (s.leftFrac < 0 || s.rightFrac < 0) continue;
					int y0 = (int)(s.leftFrac * (double)H);
					int y1 = (int)(s.rightFrac * (double)H);
					if (y0 < 0) y0 = 0; if (y0 > H) y0 = H;
					if (y1 < 0) y1 = 0; if (y1 > H) y1 = H;
					HPEN pen = CreatePen(PS_SOLID, 1, p.common);
					HPEN oldPen = (HPEN)SelectObject(hdc, pen);
					HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
					MoveToEx(hdc, 0, y0, nullptr);
					LineTo(hdc, W, y1);
					SelectObject(hdc, oldPen);
					SelectObject(hdc, oldBr);
					DeleteObject(pen);
				}
				else if (s.type == 1) // A-only: red line on left half
				{
					if (s.leftFrac < 0) continue;
					int y = (int)(s.leftFrac * (double)H);
					if (y < 0) y = 0; if (y > H) y = H;
					HPEN pen = CreatePen(PS_SOLID, 2, p.aOnly);
					HPEN oldPen = (HPEN)SelectObject(hdc, pen);
					HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
					MoveToEx(hdc, 0, y, nullptr);
					LineTo(hdc, W / 2, y);
					SelectObject(hdc, oldPen);
					SelectObject(hdc, oldBr);
					DeleteObject(pen);
				}
				else if (s.type == 2) // B-only: green line on right half
				{
					if (s.rightFrac < 0) continue;
					int y = (int)(s.rightFrac * (double)H);
					if (y < 0) y = 0; if (y > H) y = H;
					HPEN pen = CreatePen(PS_SOLID, 2, p.bOnly);
					HPEN oldPen = (HPEN)SelectObject(hdc, pen);
					HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
					MoveToEx(hdc, W / 2, y, nullptr);
					LineTo(hdc, W, y);
					SelectObject(hdc, oldPen);
					SelectObject(hdc, oldBr);
					DeleteObject(pen);
				}
				else if (s.type == 3) // modification: amber line + fill
				{
					if (s.leftFrac < 0 || s.rightFrac < 0) continue;
					int y0 = (int)(s.leftFrac * (double)H);
					int y1 = (int)(s.rightFrac * (double)H);
					if (y0 < 0) y0 = 0; if (y0 > H) y0 = H;
					if (y1 < 0) y1 = 0; if (y1 > H) y1 = H;
					int yTop = (y0 < y1) ? y0 : y1;
					int yBot = (y0 < y1) ? y1 : y0;
					if (yBot - yTop >= 2)
					{
						RECT fillR = { 0, yTop, W, yBot };
						HBRUSH bFill = CreateSolidBrush(p.mod);
						FillRect(hdc, &fillR, bFill);
						DeleteObject(bFill);
					}
					HPEN pen = CreatePen(PS_SOLID, 2, p.mod);
					HPEN oldPen = (HPEN)SelectObject(hdc, pen);
					HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
					MoveToEx(hdc, 0, y0, nullptr);
					LineTo(hdc, W, y1);
					SelectObject(hdc, oldPen);
					SelectObject(hdc, oldBr);
					DeleteObject(pen);
				}
			}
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