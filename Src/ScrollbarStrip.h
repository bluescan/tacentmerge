#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include "Theme.h"

// ScrollbarStrip: a thin, owner-drawn, interactive vertical scrollbar strip
// for one Scintilla panel.
//
// The native Scintilla/Win32 vertical scrollbar cannot (a) be theme-coloured on
// Windows 11 child windows (DWM immersive-dark does not reach it) or (b) show
// per-position diff markers, so each panel gets its own strip instead. The
// strip is a real child window (sibling of the panel) that paints a themed
// track + thumb, paints per-type diff markers, and drives the panel's scroll
// position through Scintilla (drag / track click / wheel). It is fully
// self-contained so it can be reproduced with an equivalent widget on other
// platforms (GTK, T12).
namespace ScrollbarStrip
{
`t// Diff marker type; each maps to a distinct colour (see ScrollbarStrip.cpp).
`tenum class Mark
`t{
`t`tAddition,   // content present on this side (green)
`t`tDeletion,   // content only on this side / removed (red)
`t`tModified,   // changed in place (amber)
`t`tNeutral,    // uncoloured position
`t};

`t// One marker on the track: frac is 0..1 (top..bottom of the panel), type
`t// selects the colour.
`tstruct Marker
`t{
`t`tfloat frac;
`t`tMark type;
`t`tint height = 4;   // pixel height of the tick (default 4)
`t};

`t// Width of the strip in pixels (a thin VSCode-like bar).
`tint Width();

`t// Create the strip as a child of `parent`, bound to the Scintilla `panel`.
`t// Returns the strip window, or null on failure.
`tWinHwnd Create(WinHwnd parent, WinHwnd panel, Theme::Mode mode);

`t// Replace the marker set (m length n); null/0 clears them.
`tvoid SetMarkers(WinHwnd strip, Marker const* m, int n);

`t// Switch the colour theme and repaint.
`tvoid SetTheme(WinHwnd strip, Theme::Mode mode);

`t// Force a repaint (e.g. after the panel scrolled so the thumb moves).
`tvoid Invalidate(WinHwnd strip);
}
