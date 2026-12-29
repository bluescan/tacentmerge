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
  // Diff marker type; each maps to a distinct colour (see ScrollbarStrip.cpp).
  enum class Mark
  {
    Addition,   // content present on this side (green)
    Deletion,   // content only on this side / removed (red)
    Modified,   // changed in place (amber)
    Neutral,    // uncoloured position
  };

  // One marker on the track: frac is 0..1 (top..bottom of the panel), type
  // selects the colour.
  struct Marker
  {
    float frac;
    Mark type;
    int height = 4;   // pixel height of the tick (default 4)
  };

  // Width of the strip in pixels (a thin VSCode-like bar).
  int Width();

  // Create the strip as a child of `parent`, bound to the Scintilla `panel`.
  // Returns the strip window, or null on failure.
  WinHwnd Create(WinHwnd parent, WinHwnd panel, Theme::Mode mode);

  // Replace the marker set (m length n); null/0 clears them.
  void SetMarkers(WinHwnd strip, Marker const* m, int n);

  // Switch the colour theme and repaint.
  void SetTheme(WinHwnd strip, Theme::Mode mode);

  // Force a repaint (e.g. after the panel scrolled so the thumb moves).
  void Invalidate(WinHwnd strip);
}