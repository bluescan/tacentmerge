#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tArray.h>
#include "Diff.h"
#include "Theme.h"

// ChangeMapStrip: a vertical strip drawn BETWEEN two adjacent panels that shows
// the line-by-line correspondence (mapping) from the left panel to the right
// panel.
//
// Drawing model (all positions are 0..1 fractions of the strip height):
//   - Common rows: a parallelogram from (left, leftTop..leftBot) to (right, rightTop..rightBot).
//   - Deletion (RED): two edges converging from the left-side range
//     (leftTop..leftBot) to a single anchor point on the right (rightTop==rightBot).
//     The triangle between the edges is filled with the deletion colour.
//   - Addition (GREEN): two edges converging from a single anchor point on the
//     left (leftTop==leftBot) to the right-side range (rightTop..rightBot).
//     The triangle is filled with the addition colour.
//   - Modification (BLUE): a trapezoid from (left, leftTop..leftBot) to
//     (right, rightTop..rightBot), filled with the modification colour.
//
// The "deletion" vs "addition" is relative to a reference panel:
//   2-way:  right panel is the reference.
//   3-way:  middle (common) panel is the reference for both strips.
//
// No vertical edge lines are drawn — only the two diagonal connector edges and
// the fill between them.
//
namespace ChangeMapStrip
{
	// One segment to draw. Positions are 0..1 (top=0, bottom=1); -1 means absent.
	struct Seg
	{
		float leftTop = -1;    // top position on left edge (-1 = no left side)
		float leftBot = -1;    // bottom position on left edge
		float rightTop = -1;   // top position on right edge (-1 = no right side)
		float rightBot = -1;   // bottom position on right edge
		int type = 0;          // 0=common, 1=A-only, 2=B-only, 3=modification
	};

	// Width of the strip in pixels.
	int Width();

	// Create the strip as a child of `parent`.
	// Returns the strip window, or null on failure.
	WinHwnd Create(WinHwnd parent, Theme::Mode mode);

	// Set the segments to draw and repaint.
	void SetSegments(WinHwnd h, Seg const* segs, int n);

	// Switch the colour theme and repaint.
	void SetTheme(WinHwnd h, Theme::Mode mode);

	// Force a repaint.
	void Invalidate(WinHwnd h);
}