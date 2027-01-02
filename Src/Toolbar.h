#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>
#include <Foundation/tArray.h>
#include <Math/tColour.h>

// A horizontal row of icon-only push buttons (BS_OWNERDRAW).
//
// Each button's icon is a pure-white SVG shape rasterized once at a fixed
// pixel size and tinted with the current theme colour at draw time.  The
// rasterized RGBA pixels are cached on disk as a small tChunk .bin file so
// that LunaSVG does not need to re-parse the SVG on every launch.
//
// Cache .bin layout (tChunk, little-endian):
//   1) kIcon_Version  (0x0A001000)  uint32  cache format version (currently 1)
//   2) kIcon_Info     (0x0A002000)  int32 width, int32 height, uint32 pixelFormat (1 = RGBA8 straight)
//   3) kIcon_Pixels   (0x0A003000)  width*height*4 bytes of straight 8-bit RGBA (bottom-up, OpenGL order)
class Toolbar
{
public:
	struct ButtonDef
	{
		int id = 0;
		tString label;
		tString svgFile;
		WinHwnd hWnd = nullptr;
		int iconW = 0, iconH = 0;
		tArray<uint8> iconPixels;
	};

	Toolbar(WinHwnd parent, WinHInstance hInst, int iconSize = 48, int btnSize = 64);
	~Toolbar();

	void AddButton(int id, tString const& label, tString const& svgFile);
	void Build();
	void Layout();
	void SetIconColor(tColour4b color);
	void SetBgColor(COLORREF color);
	void Invalidate();

	// Call from the parent's WndProc on WM_DRAWITEM.
	bool OnDrawItem(LPDRAWITEMSTRUCT dis);
	
	// Call from the parent's WndProc on WM_TIMER (timer ID 99) for tooltip polling.
	void UpdateTooltip();

	// Returns the tooltip popup hwnd (for WM_CTLCOLORSTATIC handling).
	WinHwnd TipPopup() const { return hTipPopup_; }
	
	// Centre-x of a button in parent client coords (calculated from layout).
	int ButtonCenterX(int idx) const;
	
	// Custom-painted tooltip window procedure.
	static LRESULT CALLBACK TipWndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l);

	int Count() const { return buttons_.GetNumElements(); }
	ButtonDef const& At(int i) const { return buttons_[i]; }

private:
	void LoadIcon(ButtonDef& btn);
	void DeleteIcon(ButtonDef& btn);
	void DrawIcon(HDC hdc, ButtonDef const& btn, LPDRAWITEMSTRUCT dis, bool disabled, tColour4b tint) const;

	static tString CacheFilePath(int w, int h, tString const& svgName);
	static void EnsureCacheDir();
	bool TryLoadFromCache(tString const& path, int& w, int& h, tArray<uint8>& pixels) const;
	bool SaveToCache(tString const& path, int w, int h, tArray<uint8> const& pixels) const;

	WinHwnd parent_ = nullptr;
	WinHInstance hInst_ = nullptr;
	int iconSize_ = 48;
	int btnSize_ = 64;
	int padding_ = 8;
	tColour4b iconColor_ = tColour4b(220, 220, 220, 255);
	COLORREF bgColor_ = RGB(30, 30, 30);
	tArray<ButtonDef> buttons_;
	
	// Manual tooltip state
	WinHwnd hTipPopup_ = nullptr;
	int tipButtonIdx_ = -1;
	unsigned tipTicks_ = 0;
	WinHFont tipFont_ = nullptr;
	int hoverIdx_ = -1;
	unsigned int tipClass_ = 0;
};
