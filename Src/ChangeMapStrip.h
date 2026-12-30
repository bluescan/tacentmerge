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
// panel. Each non-common diff row is drawn as a line from the left edge (its
// position in the left file) to the right edge (its position in the right file).
// A-only rows are red (left half), B-only rows are green (right half), and
// adjacent A+B pairs (modifications) are connected with amber lines and a
// semi-transparent fill between them.
//
// This is the SECOND of two vertical indicators (the first being the
// ScrollbarStrip with diff ticks). In a 3-panel layout there are two change-
// map strips: one between Remote and Middle, one between Middle and Local.
//
namespace ChangeMapStrip
{
	// One segment to draw: a line from (leftFrac, type) to (rightFrac).
	// leftFrac / rightFrac are 0..1 vertical fractions (top=0, bottom=1).
	struct Seg
	{
		float leftFrac = 0;    // position in left panel (0..1); -1 if no left
		float rightFrac = 0;   // position in right panel (0..1); -1 if no right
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