// =============================================================================
// Toolbar.cpp -- icon-only toolbar with SVG rasterization + disk cache.
// =============================================================================

#include "Toolbar.h"
#include <Foundation/tStandard.h>
#include <Foundation/tHash.h>
#include <System/tFile.h>
#include <System/tPrint.h>
#include <System/tChunk.h>
#include <Math/tColour.h>
#include <Image/tImageSVG.h>
#include <cstring>

#ifndef SRCALPHA
#define SRCALPHA 0x00400000
#endif

using namespace tStd;
using namespace tSystem;

namespace
{
	constexpr uint32 kIcon_Version = 0x0A001000;
	constexpr uint32 kIcon_Info    = 0x0A002000;
	constexpr uint32 kIcon_Pixels  = 0x0A003000;
	constexpr uint32 kCacheVersion = 1;
	constexpr uint32 kPixelFmtRGBA8 = 1;

	tArray<char16_t> ToWide(tString const& s)
	{
		int n = s.GetUTF16(nullptr);
		tArray<char16_t> buf;
		buf.ResizeTo(n);
		if (n > 0) s.GetUTF16(buf.GetElements());
		return buf;
	}

	tColour4b DimColor(tColour4b c)
	{
		return tColour4b(static_cast<uint8>(c.R / 3),
			static_cast<uint8>(c.G / 3),
			static_cast<uint8>(c.B / 3), c.A);
	}
	
	COLORREF LightenBg(COLORREF c)
	{
		uint8 r = GetRValue(c), g = GetGValue(c), b = GetBValue(c);
		// If dark bg, lighten; if light bg, darken slightly.
		if (r < 128)
			return RGB(min(255, r + 25), min(255, g + 25), min(255, b + 25));
		else
			return RGB(max(0, r - 20), max(0, g - 20), max(0, b - 20));
	}
	
	tColour4b BrightenIcon(tColour4b c)
	{
		if (c.R > 128)
			return tColour4b(min(255, (int)c.R + 40), min(255, (int)c.G + 40), min(255, (int)c.B + 40), (int)c.A);
		else
			return tColour4b(max(0, (int)c.R - 15), max(0, (int)c.G - 15), max(0, (int)c.B - 15), (int)c.A);
	}
}

Toolbar::Toolbar(WinHwnd parent, WinHInstance hInst, int iconSize, int btnSize)
	: parent_(parent), hInst_(hInst), iconSize_(iconSize), btnSize_(btnSize)
{
	EnsureCacheDir();
	// ~14pt tooltip font (negative = device units at 96 DPI).
	LOGFONTW lf {};
	lf.lfHeight  = -19;
	lf.lfWeight  = FW_NORMAL;
	wcsncpy_s(lf.lfFaceName, L"Segoe UI", _TRUNCATE);
	tipFont_ = CreateFontIndirectW(&lf);
	
	// Register the custom tooltip window class.
	WNDCLASSW wc {};
	wc.lpfnWndProc   = &Toolbar::TipWndProc;
	wc.hInstance     = hInst_;
	wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
	wc.hbrBackground = nullptr;   // we paint everything in WM_PAINT
	wc.lpszClassName = L"TMTooltip";
	tipClass_ = RegisterClassW(&wc);
}


Toolbar::~Toolbar()
{
	for (int i = 0; i < buttons_.GetNumElements(); i++)
	{
		if (buttons_[i].hWnd) DestroyWindow(buttons_[i].hWnd);
		DeleteIcon(buttons_[i]);
	}
	if (hTipPopup_) DestroyWindow(hTipPopup_);
	if (tipFont_)   DeleteObject(tipFont_);
	if (tipClass_)  UnregisterClassW(L"TMTooltip", hInst_);
}


void Toolbar::AddButton(int id, tString const& label, tString const& svgFile)
{
	ButtonDef btn;
	btn.id      = id;
	btn.label   = label;
	btn.svgFile = svgFile;
	buttons_.Append(btn);
}


void Toolbar::Build()
{
	for (int i = 0; i < buttons_.GetNumElements(); i++)
	{
		if (buttons_[i].hWnd) continue;
		tArray<char16_t> w = ToWide(buttons_[i].label);
		buttons_[i].hWnd = CreateWindowExW(
			0, reinterpret_cast<LPCWSTR>(L"BUTTON"),
			reinterpret_cast<LPCWSTR>(w.GetElements()),
			WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
			0, 0, btnSize_, btnSize_,
			parent_,
			reinterpret_cast<HMENU>(static_cast<WinIntPtr>(buttons_[i].id)),
			hInst_, nullptr);
		LoadIcon(buttons_[i]);
	}
	
	Layout();
}


void Toolbar::UpdateTooltip()
{
	// Get cursor position in parent (main window) client coords.
	POINT pt {};
	GetCursorPos(&pt);
	ScreenToClient(parent_, &pt);

	// Find which button the cursor is over.
	int overBtn = -1;
	for (int i = 0; i < buttons_.GetNumElements(); i++)
	{
		if (!buttons_[i].hWnd) continue;
		RECT rc {};
		GetWindowRect(buttons_[i].hWnd, &rc);
		POINT tl = { rc.left, rc.top };
		POINT br = { rc.right, rc.bottom };
		ScreenToClient(parent_, &tl);
		ScreenToClient(parent_, &br);
		rc.left = tl.x; rc.top = tl.y;
		rc.right = br.x; rc.bottom = br.y;
		if (PtInRect(&rc, pt)) { overBtn = i; break; }
	}

		// Update hover state and invalidate if changed.
	if (overBtn != hoverIdx_)
	{
		int prev = hoverIdx_;
		hoverIdx_ = overBtn;
		if (prev >= 0 && buttons_[prev].hWnd) InvalidateRect(buttons_[prev].hWnd, nullptr, TRUE);
		if (overBtn >= 0 && buttons_[overBtn].hWnd) InvalidateRect(buttons_[overBtn].hWnd, nullptr, TRUE);
	}
	
if (overBtn == tipButtonIdx_)
	{
		tipTicks_++;
	}
	else
	{
		tipButtonIdx_ = overBtn;
		tipTicks_ = 0;
		if (hTipPopup_) { DestroyWindow(hTipPopup_); hTipPopup_ = nullptr; }
	}

	// Show tooltip after ~10 ticks (50ms each = 500ms hover).
	if (overBtn >= 0 && tipTicks_ == 10 && !hTipPopup_)
	{
		ButtonDef const& btn = buttons_[overBtn];
		tArray<char16_t> w = ToWide(btn.label);

		// Measure the text with the tooltip font.
		int textW = 60, textH = 20;
		if (tipFont_)
		{
			HDC hdc = GetDC(parent_);
			HFONT oldFont = (HFONT)SelectObject(hdc, tipFont_);
			SIZE sz {};
			int len = (int)wcslen(reinterpret_cast<LPCWSTR>(w.GetElements()));
			GetTextExtentPoint32W(hdc, reinterpret_cast<LPCWSTR>(w.GetElements()), len, &sz);
			SelectObject(hdc, oldFont);
			ReleaseDC(parent_, hdc);
			textW = sz.cx;
			textH = sz.cy;
		}

		// Generous padding so the dark bg obscures the toolbar background.
		const int padH = 14;
		const int padV = 8;
		int tipW = textW + padH * 2;
		int tipH = textH + padV * 2;

		// Get button centre in parent client coords.
		RECT btnRc {};
		GetWindowRect(btn.hWnd, &btnRc);
		POINT btnTL = { btnRc.left,  btnRc.top  };
		POINT btnBR = { btnRc.right, btnRc.bottom };
		MapWindowPoints(nullptr, parent_, &btnTL, 1);
		MapWindowPoints(nullptr, parent_, &btnBR, 1);
		int btnCX = (btnTL.x + btnBR.x) / 2;
		int btnBottom = btnBR.y;

		int x = btnCX - tipW / 2;
		int y = btnBottom + 6;

		// Clamp to client area.
		RECT client {};
		GetClientRect(parent_, &client);
		if (x < 2) x = 2;
		if (x + tipW > client.right - 2) x = client.right - tipW - 2;

		// Create at the final position, visible from the start.
		hTipPopup_ = CreateWindowExW(
			0,
			L"TMTooltip",
			reinterpret_cast<LPCWSTR>(w.GetElements()),
			WS_CHILD | WS_VISIBLE,
			x, y, tipW, tipH,
			parent_, nullptr, hInst_, nullptr);
		if (hTipPopup_)
			SendMessageW(hTipPopup_, WM_SETFONT, reinterpret_cast<WinWParam>(tipFont_), true);
	}

	// Hide if no longer hovering.
	if (overBtn < 0 && hTipPopup_)
	{
		DestroyWindow(hTipPopup_);
		hTipPopup_ = nullptr;
	}
}
void Toolbar::Layout()
{
	int spacing = 8;
	int y = padding_;
	int n = buttons_.GetNumElements();
	
	// Right-align the last 3 buttons (Settings, Help, Info).
	int rightCount = (n >= 3) ? 3 : 0;
	int leftCount = n - rightCount;
	
	// Left group: start from the left edge.
	int x = padding_;
	for (int i = 0; i < leftCount; i++)
	{
		if (!buttons_[i].hWnd) continue;
		MoveWindow(buttons_[i].hWnd, x, y, btnSize_, btnSize_, TRUE);
		x += btnSize_ + spacing;
	}
	
	// Right group: start from the right edge of the parent.
	RECT prc;
	GetClientRect(parent_, &prc);
	int rightX = prc.right - padding_ - (rightCount * btnSize_ + (rightCount - 1) * spacing);
	for (int i = leftCount; i < n; i++)
	{
		if (!buttons_[i].hWnd) continue;
		MoveWindow(buttons_[i].hWnd, rightX, y, btnSize_, btnSize_, TRUE);
		rightX += btnSize_ + spacing;
	}
}


int Toolbar::ButtonCenterX(int idx) const
{
	int spacing = 8;
	int n = buttons_.GetNumElements();
	int rightCount = (n >= 3) ? 3 : 0;
	int leftCount = n - rightCount;
	
	if (idx < leftCount)
	{
		int x = padding_ + idx * (btnSize_ + spacing);
		return x + btnSize_ / 2;
	}
	else
	{
		RECT prc;
		GetClientRect(parent_, &prc);
		int rightX = prc.right - padding_ - (rightCount * btnSize_ + (rightCount - 1) * spacing);
		int j = idx - leftCount;
		int x = rightX + j * (btnSize_ + spacing);
		return x + btnSize_ / 2;
	}
}


void Toolbar::SetIconColor(tColour4b color)
{
	iconColor_ = color;
	Invalidate();
}


void Toolbar::SetBgColor(COLORREF color)
{
	bgColor_ = color;
	Invalidate();
}


void Toolbar::Invalidate()
{
	for (int i = 0; i < buttons_.GetNumElements(); i++)
		if (buttons_[i].hWnd) InvalidateRect(buttons_[i].hWnd, nullptr, TRUE);
}


void Toolbar::DeleteIcon(ButtonDef& btn)
{
	btn.iconPixels.Clear();
	btn.iconW = 0;
	btn.iconH = 0;
}

void Toolbar::LoadIcon(ButtonDef& btn)
{
	DeleteIcon(btn);
	tString svgPath = tGetProgramDir() + "Assets/" + btn.svgFile;
	if (!tFileExists(svgPath)) return;

	int rw = iconSize_, rh = iconSize_;
	tString cacheFile = CacheFilePath(rw, rh, btn.svgFile);

	// Try cache first.
	tArray<uint8> pixels;
	if (TryLoadFromCache(cacheFile, rw, rh, pixels))
	{
		btn.iconW = rw; btn.iconH = rh; btn.iconPixels = pixels;
		return;
	}

	// Cache miss: rasterize with tImageSVG.
	tImage::tImageSVG::LoadParams params;
	params.Mode      = tImage::tImageSVG::DimensionMode_Width;
	params.Dimension = rw;
	tImage::tImageSVG svg;
	if (!svg.Load(svgPath, params) || !svg.IsValid()) return;

	int w = svg.GetWidth(), h = svg.GetHeight();
	tPixel4b const* src = svg.GetPixels();
	if (!src || w <= 0 || h <= 0) return;

	int numBytes = w * h * 4;
	pixels.ResizeTo(numBytes);
	std::memcpy(pixels.GetElements(), src, numBytes);
	SaveToCache(cacheFile, w, h, pixels);

	btn.iconW = w; btn.iconH = h; btn.iconPixels = pixels;
}


tString Toolbar::CacheFilePath(int w, int h, tString const& svgName)
{
	tuint256 hash = tHash::HashIV256;
	hash = tHash::tHashData256((uint8 const*)&w, sizeof(w), hash);
	hash = tHash::tHashData256((uint8 const*)&h, sizeof(h), hash);
	hash = tHash::tHashString256(svgName.Chars(), hash);

	tString hex;
	tsPrintf(hex, "%064|256X", hash);
	return tGetProgramDir() + "Cache/" + hex + ".bin";
}


void Toolbar::EnsureCacheDir()
{
	tString dir = tGetProgramDir() + "Cache/";
	if (!tDirExists(dir)) tCreateDir(dir);
}


LRESULT CALLBACK Toolbar::TipWndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l)
{
	switch (msg)
	{
		case WM_ERASEBKGND:
			return 1;   // handled in WM_PAINT

		case WM_SETFONT:
			// Store the font for use in WM_PAINT.
			SetWindowLongPtrW(hwnd, GWLP_USERDATA, static_cast<LONG_PTR>(w));
			InvalidateRect(hwnd, nullptr, TRUE);
			return 0;

		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			RECT rc;
			GetClientRect(hwnd, &rc);
			int w_ = rc.right - rc.left;
			int h_ = rc.bottom - rc.top;

			// Dark background.
			HBRUSH bg = CreateSolidBrush(RGB(40, 40, 40));
			FillRect(hdc, &rc, bg);
			DeleteObject(bg);

			// 1px border.
			HPEN pen = CreatePen(PS_SOLID, 1, RGB(90, 90, 90));
			HGDIOBJ oldPen = SelectObject(hdc, pen);
			HGDIOBJ oldBr  = SelectObject(hdc, GetStockObject(NULL_BRUSH));
			Rectangle(hdc, 0, 0, w_, h_);
			SelectObject(hdc, oldPen);
			SelectObject(hdc, oldBr);
			DeleteObject(pen);

			// Centred text.
			HFONT font = reinterpret_cast<HFONT>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
			HGDIOBJ oldFont = font ? SelectObject(hdc, font) : 0;
			SetTextColor(hdc, RGB(220, 220, 220));
			SetBkMode(hdc, TRANSPARENT);

			int len = GetWindowTextLengthW(hwnd);
			tArray<WCHAR> text(len + 1);
			GetWindowTextW(hwnd, text.GetElements(), len + 1);
			int fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
			rc.bottom -= 4;   // nudge text up
			DrawTextW(hdc, text.GetElements(), len, &rc, fmt);

			if (oldFont) SelectObject(hdc, oldFont);
			EndPaint(hwnd, &ps);
			return 0;
		}
	}
	return DefWindowProcW(hwnd, msg, w, l);
}


bool Toolbar::TryLoadFromCache(tString const& path, int& w, int& h, tArray<uint8>& pixels) const
{
	if (!tFileExists(path)) return false;
	tChunkReader reader;
	if (!reader.LoadSafe(path)) return false;

	bool gotV = false, gotI = false, gotP = false;
	int pw = 0, ph = 0;
	tArray<uint8> pxData;

	for (tChunk chunk = reader.First(); chunk.Valid(); chunk = chunk.Next())
	{
		uint32 id = chunk.GetID();
		if (id == kIcon_Version)
		{
			uint32 ver = 0;
			chunk.GetItem(ver);
			if (ver != kCacheVersion) return false;
			gotV = true;
		}
		else if (id == kIcon_Info)
		{
			int iw = 0, ih = 0;
			uint32 ipf = 0;
			chunk.GetItem(iw);
			chunk.GetItem(ih);
			chunk.GetItem(ipf);
			if (ipf != kPixelFmtRGBA8) return false;
			pw = iw; ph = ih;
			gotI = true;
		}
		else if (id == kIcon_Pixels)
		{
			int size = chunk.GetDataSize();
			if (size <= 0) return false;
			pxData.ResizeTo(size);
			std::memcpy(pxData.GetElements(), chunk.GetData(), size);
			gotP = true;
		}
	}

	if (!gotV || !gotI || !gotP || pw <= 0 || ph <= 0) return false;
	w = pw; h = ph; pixels = pxData;
	return true;
}


bool Toolbar::SaveToCache(tString const& path, int w, int h, tArray<uint8> const& pixels) const
{
	tChunkWriter writer;
	if (!writer.OpenSafe(path)) return false;

	writer.Begin(kIcon_Version);
	{ uint32 ver = kCacheVersion; writer.Write(ver); }
	writer.End();

	writer.Begin(kIcon_Info);
	{ writer.Write(w); writer.Write(h); uint32 pf = kPixelFmtRGBA8; writer.Write(pf); }
	writer.End();

	writer.Begin(kIcon_Pixels);
	{ writer.Write(pixels.GetElements(), pixels.GetNumElements()); }
	writer.End();

	writer.Close();
	return true;
}


bool Toolbar::OnDrawItem(LPDRAWITEMSTRUCT dis)
{
	for (int i = 0; i < buttons_.GetNumElements(); i++)
	{
		if (dis->hwndItem != buttons_[i].hWnd) continue;

		HDC hdc = dis->hDC;
		bool disabled = (dis->itemState & ODS_DISABLED) != 0;
		bool hovered = (i == hoverIdx_);

		// Fill with the toolbar background colour (matches window).
		COLORREF fillCol = hovered ? LightenBg(bgColor_) : bgColor_;
		HBRUSH fillBrush = CreateSolidBrush(fillCol);
		FillRect(hdc, &dis->rcItem, fillBrush);
		DeleteObject(fillBrush);

		// Draw the icon centred.
		ButtonDef const& btn = buttons_[i];
		if (btn.iconW > 0 && btn.iconPixels.GetNumElements() > 0)
		{
			tColour4b iconTint = hovered ? BrightenIcon(iconColor_) : iconColor_;
			DrawIcon(hdc, btn, dis, disabled, iconTint);
			}

		return true;
	}
	return false;
}


void Toolbar::DrawIcon(HDC hdc, ButtonDef const& btn, LPDRAWITEMSTRUCT dis, bool disabled, tColour4b tint) const
{
	int w = btn.iconW, h = btn.iconH;
	int numPixels = w * h;
	if (numPixels <= 0 || btn.iconPixels.GetNumElements() < numPixels * 4) return;

	uint8 br = GetRValue(bgColor_), bgg = GetGValue(bgColor_), bgb = GetBValue(bgColor_);
	tColour4b effectiveTint = disabled ? DimColor(tint) : tint;
	uint8 tr = effectiveTint.R, tg = effectiveTint.G, tb = effectiveTint.B;

	// Software alpha blend: where a==0 use bg; where a>0 blend tint over bg.
	// Source is bottom-up; output is top-down. Result is fully opaque (a=255).
	tArray<uint8> pixels;
	pixels.ResizeTo(numPixels * 4);
	uint8 const* src = btn.iconPixels.GetElements();

	for (int row = 0; row < h; row++)
	{
		uint8* dstRow = pixels.GetElements() + row * w * 4;
		uint8 const* srcRow = src + (h - 1 - row) * w * 4;
		for (int col = 0; col < w; col++)
		{
			uint8 a = srcRow[col * 4 + 3];
			if (a == 0)
			{
				dstRow[col*4]   = br;
				dstRow[col*4+1] = bgg;
				dstRow[col*4+2] = bgb;
			}
			else
			{
				uint8 invA = 255 - a;
				dstRow[col*4]   = (uint8)((tr * a + br * invA) / 255);
				dstRow[col*4+1] = (uint8)((tg * a + bgg * invA) / 255);
				dstRow[col*4+2] = (uint8)((tb * a + bgb * invA) / 255);
			}
			dstRow[col*4+3] = 255;
		}
	}

	// Fully-opaque 32-bit top-down DIB; simple SRCCOPY blit.
	BITMAPINFO bi = {};
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = -h;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;

	void* bits = nullptr;
	HDC memDC = CreateCompatibleDC(hdc);
	HBITMAP dib = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!memDC || !dib) {
		if (memDC) DeleteDC(memDC);
		if (dib)   DeleteObject(dib);
		return;
	}
	std::memcpy(bits, pixels.GetElements(), pixels.GetNumElements());
	HGDIOBJ old = SelectObject(memDC, dib);

	RECT rc = dis->rcItem;
	int x = rc.left + ((rc.right - rc.left) - w) / 2;
	int y = rc.top  + ((rc.bottom - rc.top)  - h) / 2;

	BitBlt(hdc, x, y, w, h, memDC, 0, 0, SRCCOPY);

	SelectObject(memDC, old);
	DeleteObject(dib);
	DeleteDC(memDC);
}

