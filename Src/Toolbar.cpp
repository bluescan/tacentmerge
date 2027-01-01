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
}

Toolbar::Toolbar(WinHwnd parent, WinHInstance hInst, int iconSize, int btnSize)
	: parent_(parent), hInst_(hInst), iconSize_(iconSize), btnSize_(btnSize)
{
	EnsureCacheDir();
}

Toolbar::~Toolbar()
{
	for (int i = 0; i < buttons_.GetNumElements(); i++)
	{
		if (buttons_[i].hwnd) DestroyWindow(buttons_[i].hwnd);
		DeleteIcon(buttons_[i]);
	}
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
		if (buttons_[i].hwnd) continue;
		tArray<char16_t> w = ToWide(buttons_[i].label);
		buttons_[i].hwnd = CreateWindowExW(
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

void Toolbar::Layout()
{
	int x = pad_, y = pad_;
	for (int i = 0; i < buttons_.GetNumElements(); i++)
	{
		if (!buttons_[i].hwnd) continue;
		MoveWindow(buttons_[i].hwnd, x, y, btnSize_, btnSize_, TRUE);
		x += btnSize_ + 2;
	}
}

void Toolbar::SetIconColor(tColour4b color)
{
	iconColor_ = color;
	Invalidate();
}

void Toolbar::Invalidate()
{
	for (int i = 0; i < buttons_.GetNumElements(); i++)
		if (buttons_[i].hwnd) InvalidateRect(buttons_[i].hwnd, nullptr, TRUE);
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
		if (dis->hwndItem != buttons_[i].hwnd) continue;

		HDC hdc = dis->hDC;
		bool pressed  = (dis->itemState & ODS_SELECTED) != 0;
		bool disabled = (dis->itemState & ODS_DISABLED) != 0;
		bool hot      = (dis->itemState & ODS_HOTLIGHT) != 0;

		// Flat button background.
		COLORREF bg;
		if (disabled)     bg = RGB(50, 50, 52);
		else if (pressed) bg = RGB(55, 55, 60);
		else if (hot)     bg = RGB(52, 52, 56);
		else              bg = RGB(45, 45, 48);

		HBRUSH fillBrush = CreateSolidBrush(bg);
		FillRect(hdc, &dis->rcItem, fillBrush);
		DeleteObject(fillBrush);

		// Icon or text fallback.
		ButtonDef const& btn = buttons_[i];
		if (btn.iconW > 0 && btn.iconPixels.GetNumElements() > 0)
			DrawIcon(hdc, btn, dis, disabled);
		else
		{
			tArray<char16_t> w = ToWide(btn.label);
			SetBkMode(hdc, TRANSPARENT);
			SetTextColor(hdc, disabled ? RGB(100,100,100) : RGB(200,200,200));
			DrawTextW(hdc, reinterpret_cast<LPCWSTR>(w.GetElements()), -1,
				&dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
		}

		// 1 px border.
		COLORREF bc = disabled ? RGB(58,58,60) : RGB(80,80,84);
		HBRUSH bb = CreateSolidBrush(bc);
		RECT rc = dis->rcItem;
		RECT top    = { rc.left, rc.top, rc.right, rc.top + 1 };
		RECT bottom = { rc.left, rc.bottom-1, rc.right, rc.bottom };
		RECT left   = { rc.left, rc.top, rc.left+1, rc.bottom };
		RECT right  = { rc.right-1, rc.top, rc.right, rc.bottom };
		FillRect(hdc, &top, bb);   FillRect(hdc, &bottom, bb);
		FillRect(hdc, &left, bb);  FillRect(hdc, &right, bb);
		DeleteObject(bb);

		return true;
	}
	return false;
}

void Toolbar::DrawIcon(HDC hdc, ButtonDef const& btn, LPDRAWITEMSTRUCT dis, bool disabled) const
{
	int w = btn.iconW, h = btn.iconH;
	int numPixels = w * h;
	if (numPixels <= 0 || btn.iconPixels.GetNumElements() < numPixels * 4) return;

	tColour4b tint = disabled ? DimColor(iconColor_) : iconColor_;
	tArray<uint8> tinted;
	tinted.ResizeTo(numPixels * 4);
	uint8 const* src = btn.iconPixels.GetElements();

	// Source is bottom-up; dest is top-down.
	for (int row = 0; row < h; row++)
	{
		uint8* dstRow = tinted.GetElements() + row * w * 4;
		uint8 const* srcRow = src + (h - 1 - row) * w * 4;
		for (int col = 0; col < w; col++)
		{
			uint8 a = srcRow[col * 4 + 3];
			if (a == 0) {
				dstRow[col*4] = dstRow[col*4+1] = dstRow[col*4+2] = dstRow[col*4+3] = 0;
			} else {
				dstRow[col*4] = tint.R;
				dstRow[col*4+1] = tint.G;
				dstRow[col*4+2] = tint.B;
				dstRow[col*4+3] = a;
			}
		}
	}

	// 32-bit top-down DIB.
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
	std::memcpy(bits, tinted.GetElements(), tinted.GetNumElements());
	HGDIOBJ old = SelectObject(memDC, dib);

	RECT rc = dis->rcItem;
	int x = rc.left + ((rc.right - rc.left) - w) / 2;
	int y = rc.top  + ((rc.bottom - rc.top)  - h) / 2;

	BitBlt(hdc, x, y, w, h, memDC, 0, 0, SRCALPHA);

	SelectObject(memDC, old);
	DeleteObject(dib);
	DeleteDC(memDC);
}

