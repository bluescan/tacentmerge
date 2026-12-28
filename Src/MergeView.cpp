#include "MergeView.h"
#include "Editor.h"
#include "Theme.h"
#include "Merge.h"
#include <windows.h>
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <Foundation/tStandard.h>
#include <Foundation/tFundamentals.h>
#include <System/tFile.h>
#include <algorithm>

using namespace tStd;
using M = Scintilla::Message;

namespace
{
  tString JoinLines(tArray<tString> const& lines)
  {
    tString out;
    for (int i = 0; i < lines.GetNumElements(); i++)
    {
      if (i > 0) out.Append("\n");
      out.Append(lines[i]);
    }
    return out;
  }
}

MergeView::MergeView(WinHwnd parent, tString const& fontName, Theme::Mode theme,
                     tString const& remotePath, tString const& remoteText,
                     tString const& commonPath, tString const& commonText,
                     tString const& localPath, tString const& localText,
                     int mode, bool resultPanel)
  : parent_(parent), fontName_(fontName), themeMode_(theme), mode_(mode), resultPanel_(resultPanel)
{
  textRemote_ = remoteText;
  textCommon_ = commonText;
  textLocal_ = localText;
  remote_.path = remotePath;
  common_.path = commonPath;
  local_.path = localPath;

  BuildPanels();
  RebuildDiff();
}

MergeView::~MergeView()
{
  if (remote_.hwnd) DestroyWindow(remote_.hwnd);
  if (common_.hwnd) DestroyWindow(common_.hwnd);
  if (local_.hwnd) DestroyWindow(local_.hwnd);
  if (result_.hwnd) DestroyWindow(result_.hwnd);
}

void MergeView::BuildPanels()
{
  auto CreatePanel = [this](tString const& path, tString const& text, bool readOnly) -> WinHwnd
  {
    WinHwnd h = Editor::Create(parent_);
    if (!h) return nullptr;
    ApplyThemeTo(h, path);
    Editor::SetText(h, text);
    Editor::SetReadOnly(h, readOnly);
    // Keep the native vertical scrollbar (created via WS_VSCROLL): it is
    // subclassed by Theme::ApplyWindowTheme to draw with the theme and to show
    // the diff markers, and it gives the user a working scroll bar to drag.
    Editor::Send(h, M::SetCurrentPos, 0);
    return h;
  };

  if (mode_ == 1)
  {
    local_.hwnd = CreatePanel(local_.path, textLocal_, false);
    local_.readOnly = false;
  }
  else if (mode_ == 2)
  {
    remote_.hwnd = CreatePanel(remote_.path, textRemote_, true);
    local_.hwnd = CreatePanel(local_.path, textLocal_, true);
    if (resultPanel_)
    {
      // The result starts out equal to fileLocal; it is the only editable panel.
      result_.hwnd = CreatePanel(local_.path, textLocal_, false);
      result_.readOnly = false;
    }
  }
  else
  {
    remote_.hwnd = CreatePanel(remote_.path, textRemote_, true);
    local_.hwnd = CreatePanel(local_.path, textLocal_, true);
    if (resultPanel_)
    {
      common_.hwnd = CreatePanel(common_.path, textCommon_, true);
      result_.hwnd = CreatePanel(local_.path, textCommon_, false);
      result_.readOnly = false;
      showingBase_ = true;
    }
    else
    {
      // The middle IS the merge result; it starts out equal to the common base.
      result_.hwnd = CreatePanel(local_.path, textCommon_, false);
      result_.readOnly = false;
    }
  }
}

void MergeView::ApplyThemeTo(WinHwnd h, tString const& path)
{
  if (!h) return;
  Editor::SetLexer(h, Theme::LexerForFile(path));
  Theme::ApplyTheme(h, fontName_, themeMode_);
  Editor::SetTabWidth(h, 4);
}

void MergeView::ApplyThemeToAll()
{
  if (remote_.hwnd) ApplyThemeTo(remote_.hwnd, remote_.path);
  if (common_.hwnd) ApplyThemeTo(common_.hwnd, common_.path);
  if (local_.hwnd)  ApplyThemeTo(local_.hwnd,  local_.path);
  if (result_.hwnd) ApplyThemeTo(result_.hwnd, result_.path);
}

void MergeView::SetTheme(Theme::Mode theme)
{
  if (themeMode_ == theme) return;
  themeMode_ = theme;
  ApplyThemeToAll();
  if (parent_) InvalidateRect(parent_, nullptr, false); // repaint strips with new colours
}

void MergeView::RebuildDiff()
{
  rows_ = tArray<Row>();
  if (mode_ >= 2 && remote_.hwnd && local_.hwnd)
    rows_ = Diff::DiffLines(textRemote_, textLocal_);
}

DiffStats MergeView::Stats() const
{
  return Diff::StatsOf(rows_);
}

tString MergeView::TitleText() const
{
  tString t = "TacentMerge";
  t.Append(" - ");
  if (mode_ == 1)
  {
    t.Append(local_.path);
  }
  else if (mode_ == 2)
  {
    t.Append(remote_.path);
    t.Append("  |  ");
    t.Append(local_.path);
  }
  else
  {
    t.Append(remote_.path);
    t.Append("  |  ");
    t.Append(common_.path);
    t.Append("  |  ");
    t.Append(local_.path);
  }
  return t;
}

MvPanelState const& MergeView::Panel(MvPanel p) const
{
  switch (p)
  {
    case MvPanel::Remote: return remote_;
    case MvPanel::Common: return common_;
    case MvPanel::Local: return local_;
    case MvPanel::Result: return result_;
  }
  return local_;
}

bool MergeView::HasResult() const
{
  if (mode_ == 1) return true;               // The single panel is the result.
  if (mode_ == 2) return resultPanel_;
  return true;                               // 3-way always has a result.
}

tString MergeView::ResultText() const
{
  WinHwnd h = (mode_ == 1) ? local_.hwnd : result_.hwnd;
  if (!h) return tString();
  return Editor::GetText(h);
}

void MergeView::SetResultText(tString const& text)
{
  WinHwnd h = (mode_ == 1) ? local_.hwnd : result_.hwnd;
  if (!h) return;
  Editor::SetText(h, text);
}

int MergeView::AutoMerge(int& numConflicts)
{
  numConflicts = 0;
  if (mode_ != 3) return -1;
  tArray<tString> base = Diff::SplitLines(textCommon_);
  tArray<tString> rem = Diff::SplitLines(textRemote_);
  tArray<tString> loc = Diff::SplitLines(textLocal_);
  tArray<tString> merged = ThreeWayMerge(base, rem, loc, numConflicts,
                                         tSystem::tGetFileBaseName(remote_.path),
                                         tSystem::tGetFileBaseName(local_.path));
  SetResultText(JoinLines(merged));
  if (resultPanel_ && showingBase_) Flip();
  return numConflicts;
}

void MergeView::Flip()
{
  if (!CanFlip()) return;
  showingBase_ = !showingBase_;
  OnSize();
  InvalidateRect(parent_, nullptr, false);
}

bool MergeView::AnyCollapsed() const
{
  return remote_.collapsed || local_.collapsed;
}

bool MergeView::OwnsWindow(WinHwnd h) const
{
  return (h == remote_.hwnd) || (h == common_.hwnd) || (h == local_.hwnd) || (h == result_.hwnd);
}


void MergeView::OnSize()
{
  WinRect rc;
  GetClientRect(parent_, &rc);
  int W = rc.right;
  int H = rc.bottom;
  if (W < 40 || H < 40) return;

  // The ordered list of visible panels for the current layout. In the 3-way
  // view the middle is the common base, or the editable result when the result
  // panel is in use and flipped to it.
  tArray<MvPanel> panels;
  if (mode_ == 1)
  {
    panels.Append(MvPanel::Local);
  }
  else if (mode_ == 2)
  {
    panels.Append(MvPanel::Remote);
    if (resultPanel_) panels.Append(MvPanel::Result);
    panels.Append(MvPanel::Local);
  }
  else
  {
    panels.Append(MvPanel::Remote);
    panels.Append((resultPanel_ && showingBase_) ? MvPanel::Common : MvPanel::Result);
    panels.Append(MvPanel::Local);
  }

  int nPanels = panels.GetNumElements();
  if (nPanels == 0) return;

  auto HwndFor = [this](MvPanel p) -> WinHwnd
  {
    switch (p)
    {
      case MvPanel::Remote: return remote_.hwnd;
      case MvPanel::Common: return common_.hwnd;
      case MvPanel::Local:  return local_.hwnd;
      case MvPanel::Result: return result_.hwnd;
    }
    return nullptr;
  };

  // Lay the panels out edge-to-edge. Each editor owns its own (owner-drawn)
  // vertical scrollbar, so no gap is left for the old diff "strips".
  int editorW = W / nPanels;
  if (editorW < 40) editorW = 40;
  int x = 0;
  for (int i = 0; i < nPanels; i++)
  {
    WinHwnd h = HwndFor(panels[i]);
    int w = (i == nPanels - 1) ? (W - x) : editorW; // last panel absorbs rounding
    if (h) SetWindowPos(h, nullptr, x, 0, w, H, SWP_NOZORDER);
    x += w;
  }

  // Show the panels in this layout and hide any that are not part of it (the
  // middle base/result pair toggles with Flip()).
  WinHwnd all[4] = { remote_.hwnd, common_.hwnd, local_.hwnd, result_.hwnd };
  for (int i = 0; i < 4; i++)
  {
    if (!all[i]) continue;
    bool vis = false;
    for (int j = 0; j < nPanels; j++)
      if (HwndFor(panels[j]) == all[i]) { vis = true; break; }
    ShowWindow(all[i], vis ? SW_SHOWNOACTIVATE : SW_HIDE);
  }

  InvalidateRect(parent_, nullptr, false);
}

void MergeView::CollapseAll()
{
  if (mode_ >= 2)
  {
    CollapsePanel(MvPanel::Remote);
    CollapsePanel(MvPanel::Local);
  }
}

void MergeView::ExpandPanel(MvPanel p)
{
  if (p != MvPanel::Remote && p != MvPanel::Local) return;
  MvPanelState* P = (p == MvPanel::Remote) ? &remote_ : &local_;
  if (!P->collapsed) return;
  ExpandPanelCore(p);
}

void MergeView::ExpandPanelCore(MvPanel p)
{
  MvPanelState* P = (p == MvPanel::Remote) ? &remote_ : &local_;
  if (!P || !P->hwnd) return;
  P->collapsed = false;
  P->srcToDisp = tArray<int>();
  P->dispToSrc = tArray<int>();
  P->hunkLine = tArray<int>();
  tString text = (p == MvPanel::Remote) ? textRemote_ : textLocal_;
  Editor::SetText(P->hwnd, text);
  Editor::Send(P->hwnd, M::SetCurrentPos, 0);
  OnSize();
  InvalidateRect(parent_, nullptr, false);
  RefreshScrollbarMarkers();
}

void MergeView::CollapsePanel(MvPanel p)
{
  if (p != MvPanel::Remote && p != MvPanel::Local) return;
  MvPanelState* P = (p == MvPanel::Remote) ? &remote_ : &local_;
  if (!P || !P->hwnd) return;
  bool isA = (p == MvPanel::Remote);
  tArray<tString> srcLines = Diff::SplitLines(isA ? textRemote_ : textLocal_);
  int numSrc = srcLines.GetNumElements();

  tArray<tString> disp;
  tArray<int> s2d, d2s, hunk, isPlaceholder;
  hunk.ResizeTo(numSrc);
  int dispLine = 0;
  int cursor = 0;
  for (int i = 0; i < rows_.GetNumElements(); i++)
  {
    Row const& r = rows_[i];
    bool mine = (r.side == Side::None) || ((r.side == Side::A) == isA);
    if (mine)
    {
      int s0 = isA ? r.aStart : r.bStart;
      int cnt = isA ? r.aCount : r.bCount;
      if (r.common())
      {
        for (int q = 0; q < cnt; q++)
        {
          s2d.Append(dispLine + q);
          d2s.Append(s0 + q);
          isPlaceholder.Append(0);
          disp.Append(srcLines[s0 + q]);
        }
        dispLine += cnt;
      }
      else
      {
        // This side's unique lines: one placeholder row.
        char num[24];
        sprintf_s(num, sizeof(num), "%d", cnt);
        tString ph = "\xE2\x80\xA6 ";
        ph.Append(num);
        for (int q = 0; q < cnt; q++)
        {
          s2d.Append(dispLine);
          hunk[s0 + q] = 1;
        }
        d2s.Append(s0);
        isPlaceholder.Append(1);
        disp.Append(ph);
        dispLine++;
      }
    }
    else
    {
      // Other side's insertion: one placeholder row at the boundary.
      d2s.Append(cursor);
      isPlaceholder.Append(1);
      disp.Append("\xE2\x80\xA6");
      dispLine++;
    }
    if (r.common()) cursor += (isA ? r.aCount : r.bCount);
    else if ((r.side == Side::A) == isA) cursor += (isA ? r.aCount : r.bCount);
  }

  Editor::SetText(P->hwnd, JoinLines(disp));
  // Style placeholder rows.
  for (int i = 0; i < dispLine; i++)
  {
    if (!isPlaceholder[i]) continue;
    int pos = int(Editor::Send(P->hwnd, M::PositionFromLine, i));
    int end = int(Editor::Send(P->hwnd, M::GetLineEndPosition, i));
    Editor::Send(P->hwnd, M::SetCurrentPos, pos);
    Editor::Send(P->hwnd, M::SetStyling, end - pos, 10);
  }
  Editor::Send(P->hwnd, M::SetCurrentPos, 0);

  P->collapsed = true;
  P->srcToDisp = s2d;
  P->dispToSrc = d2s;
  P->hunkLine = hunk;
  OnSize();
  InvalidateRect(parent_, nullptr, false);
  RefreshScrollbarMarkers();
}

int MergeView::FirstVisibleSourceLine(MvPanelState const& p) const
{
  int firstVis = Editor::FirstVisibleLine(p.hwnd);
  if (firstVis < 0) firstVis = 0;
  if (p.srcToDisp.GetNumElements() == 0) return firstVis; // Expanded: identity.
  if (firstVis >= p.dispToSrc.GetNumElements()) firstVis = p.dispToSrc.GetNumElements() - 1;
  return p.dispToSrc[firstVis];
}

void MergeView::RefreshScrollbarMarkers()
{
  auto vscrollOf = [](WinHwnd panel) -> HWND
  {
    for (HWND s = FindWindowExW(panel, nullptr, L"ScrollBar", nullptr);
         s; s = FindWindowExW(panel, s, L"ScrollBar", nullptr))
      if (!(GetWindowLongPtrW(s, GWL_STYLE) & SBS_HORZ)) return s;
    return nullptr;
  };

  auto dbg = [](const char* msg)
  {
    FILE* f = fopen("C:\\ClinePads\\Task20261226_MergeTheme\\markers.log", "a");
    if (f) { fputs(msg, f); fclose(f); }
  };
  dbg("=== RefreshScrollbarMarkers enter ===\n");
  dbg("=== mode_=");
  { FILE* f = fopen("C:\\ClinePads\\Task20261226_MergeTheme\\markers.log", "a"); if (f){ fprintf(f, "%d\n", mode_); fclose(f);} }

  auto apply = [&](MvPanelState const& P, bool isA)
  {
    { FILE* f = fopen("C:\\ClinePads\\Task20261226_MergeTheme\\markers.log", "a");
      if (f) { fprintf(f, "apply %s P.hwnd=%p\n", isA ? "A" : "B", (void*)P.hwnd); fclose(f); } }
    if (!P.hwnd) return;
    HWND vsc = vscrollOf(P.hwnd);
    { FILE* f = fopen("C:\\ClinePads\\Task20261226_MergeTheme\\markers.log", "a");
      if (f) { fprintf(f, "  %s vsc=%p\n", isA ? "A" : "B", (void*)vsc); fclose(f); } }
    // Diagnostic: dump the child hierarchy (2 levels) so we see the real structure.
    {
      auto one = [&](HWND win, int depth)
      {
        wchar_t cls[256] = {0}; GetClassNameW(win, cls, 256);
        LONGLONG st = GetWindowLongPtrW(win, GWL_STYLE);
        FILE* f = fopen("C:\\ClinePads\\Task20261226_MergeTheme\\markers.log", "a");
        if (f) { fprintf(f, "%*s%ls(%p) style=0x%llX %s\n", depth * 2, "", cls, (void*)win, st, isA ? "[A]" : "[B]"); fclose(f); }
      };
      for (HWND c = FindWindowExW(P.hwnd, nullptr, nullptr, nullptr);
           c; c = FindWindowExW(P.hwnd, c, nullptr, nullptr))
      {
        one(c, 0);
        for (HWND c2 = FindWindowExW(c, nullptr, nullptr, nullptr);
             c2; c2 = FindWindowExW(c, c2, nullptr, nullptr))
          one(c2, 1);
      }
    }
    if (!vsc) return;
    int total = Editor::GetLineCount(P.hwnd);
    if (total < 1) total = 1;
    const bool collapsed = (P.srcToDisp.GetNumElements() > 0);

    tArray<float> fracs;
    int lastDisp = -1;
    for (int i = 0; i < rows_.GetNumElements(); i++)
    {
      Row const& r = rows_[i];
      if (r.common()) continue;
      const bool mine = (r.side == Side::A) ? isA : ((r.side == Side::B) && !isA);
      if (!mine) continue;
      const int s0 = isA ? r.aStart : r.bStart;
      const int cnt = isA ? r.aCount : r.bCount;
      for (int q = 0; q < cnt; q++)
      {
        int src = s0 + q;
        int disp = src;
        if (collapsed && src < P.srcToDisp.GetNumElements()) disp = P.srcToDisp[src];
        if (disp < 0) disp = 0;
        if (disp >= total) disp = total - 1;
        if (disp == lastDisp) continue; // a collapsed run folds to one tick
        lastDisp = disp;
        fracs.Append((float)((disp + 0.5) / total));
      }
    }
    Theme::SetScrollbarMarkers(vsc, fracs.GetElements(), fracs.GetNumElements());
    {
      FILE* f = fopen("C:\\ClinePads\\Task20261226_MergeTheme\\markers.log", "a");
      if (f)
      {
        fprintf(f, "%s vsc=%p total=%d count=%d fr=", (isA ? "A" : "B"), (void*)vsc, total, fracs.GetNumElements());
        float const* fe = fracs.GetElements();
        for (int i = 0; i < fracs.GetNumElements(); i++) fprintf(f, "%.3f ", fe[i]);
        fprintf(f, "\n");
        fclose(f);
      }
    }
  };

  if (mode_ >= 2)
  {
    apply(remote_, true);
    apply(local_, false);
  }
}

void MergeView::SyncScrolls(MvPanel from)
{
  MvPanelState const& P = (from == MvPanel::Remote) ? remote_ : local_;
  MvPanelState const& O = (from == MvPanel::Remote) ? local_ : remote_;
  if (!O.hwnd) return;

  int src = FirstVisibleSourceLine(P);
  int target = 0;
  if (O.srcToDisp.GetNumElements() == 0)
  {
    target = src;
  }
  else
  {
    target = 0;
    bool found = false;
    for (int s = 0; s < O.srcToDisp.GetNumElements(); s++)
    {
      if (s < src) continue;
      if (O.srcToDisp[s] >= 0) { target = O.srcToDisp[s]; found = true; break; }
      if (O.dispToSrc.GetNumElements() > 0) target = O.dispToSrc[s];
    }
    if (!found && O.dispToSrc.GetNumElements() > 0)
      target = O.dispToSrc[O.dispToSrc.GetNumElements() - 1];
  }

  scrolling_ = true;
  Editor::SetVerticalScroll(O.hwnd, target);
  scrolling_ = false;
}

void MergeView::OnNotify(WinHwnd from, int code)
{
  if (code == SCN_UPDATEUI)
  {
    bool isRemote = (from == remote_.hwnd);
    bool isLocal = (from == local_.hwnd);
    if (isRemote || isLocal)
    {
      MvPanel which = isRemote ? MvPanel::Remote : MvPanel::Local;
      MvPanelState const& P = isRemote ? remote_ : local_;
      if (P.collapsed)
      {
        // Auto-expand when the caret lands on a placeholder row.
        int caretPos = int(Editor::Send(from, M::GetCurrentPos));
        int caret = int(Editor::Send(from, M::LineFromPosition, caretPos));
        if (caret >= 0 && caret < P.dispToSrc.GetNumElements())
        {
          int src = P.dispToSrc[caret];
          if (src >= 0 && src < P.hunkLine.GetNumElements() && P.hunkLine[src])
          {
            ExpandPanel(which);
            return;
          }
        }
        if (!scrolling_) SyncScrolls(which);
      }
    }
    InvalidateRect(parent_, nullptr, false);
  }
}
