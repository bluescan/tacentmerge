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
// pixel size (default 16×16) and tinted with the current theme colour at
// draw time.  The rasterized RGBA pixels are cached on disk as a small
// tChunk .bin file so that LunaSVG does not need to re-parse the SVG on
// every launch.  The cache key is a 256-bit (Jenkins) hash of the
// requested width, height, and the SVG file name, rendered as 64 uppercase
// hex characters.  The cache directory is <ProgramDir>/Cache/ and is
// created automatically on first use.
//
// Cache .bin layout (tChunk, little-endian):
//   1) kIcon_Version  (0x0A001000)  uint32  cache format version (currently 1)
//   2) kIcon_Info     (0x0A002000)  int32 width, int32 height, uint32 pixelFormat (1 = RGBA8 straight)
//   3) kIcon_Pixels   (0x0A003000)  width*height*4 bytes of straight 8-bit RGBA (bottom-up, OpenGL order)
//
// Chunk major ID 0xA is allocated to TacentMerge (product-specific slot).
class Toolbar
{
public:
	struct ButtonDef
	{
		int id = 0;
		tString label;
		tString svgFile;      // File name only (e.g. "NextDiff.svg"); looked up under Assets/Icons/
		WinHwnd hwnd = nullptr;
		int iconW = 0, iconH = 0;
		tArray<uint8> iconPixels;   // RGBA, bottom-up (tImage row order); empty if no icon
	};

	// iconSize is the rasterization dimension (width; height follows from aspect ratio).
	// btnSize is the square button size in pixels (default 28).
	Toolbar(WinHwnd parent, WinHInstance hInst, int iconSize = 16, int btnSize = 28);
	~Toolbar();

	void AddButton(int id, tString const& label, tString const& svgFile);
	void Build();           // Create all button child-windows.
	void Layout();          // Re-position buttons in a horizontal row at the top.
	void SetIconColor(tColour4b color);
	void Invalidate();      // Redraw every button.

	// Call from the parent's WndProc on WM_DRAWITEM.
	// Returns true if the draw item belongs to this toolbar (and was handled).
	bool OnDrawItem(LPDRAWITEMSTRUCT dis);

	int Count() const { return buttons_.GetNumElements(); }
	ButtonDef const& At(int i) const { return buttons_[i]; }

private:
	void LoadIcon(ButtonDef& btn);
	void DeleteIcon(ButtonDef& btn);
	void DrawIcon(HDC hdc, ButtonDef const& btn, LPDRAWITEMSTRUCT dis, bool disabled) const;

	// Returns the full path <ProgramDir>/Cache/<64hex>.bin for the given key.
	static tString CacheFilePath(int w, int h, tString const& svgName);
	static void EnsureCacheDir();
	bool TryLoadFromCache(tString const& path, int& w, int& h, tArray<uint8>& pixels) const;
	bool SaveToCache(tString const& path, int w, int h, tArray<uint8> const& pixels) const;

	WinHwnd parent_ = nullptr;
	WinHInstance hInst_ = nullptr;
	int iconSize_ = 16;
	int btnSize_ = 28;
	int pad_ = 8;
	tColour4b iconColor_ = tColour4b(220, 220, 220, 255);
	tArray<ButtonDef> buttons_;
};
