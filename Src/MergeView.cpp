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

  // Display line for a source line; identity while expanded.
  int DispOf(MvPanelState const& p, int src)
  {
    if (p.srcToDisp.GetNumElements() == 0) return src;
    if (src < 0 || src >= p.srcToDisp.GetNumElements()) return -1;
    return p.srcToDisp[src];
  }

  // tColour4b (sRGB 0-255) -> Win32 COLORREF.
  static WinColorRef CRef(tColour4b const& c) { return RGB(c.R, c.G, c.B); }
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

  slotPanels_ = tArray<int>();
  slotRects_ = tArray<WinRect>();

  if (mode_ == 1)
  {
    slotPanels_.Append((int)MvPanel::Local);
  }
  else if (mode_ == 2)
  {
    slotPanels_.Append((int)MvPanel::Remote);
    slotPanels_.Append(-1);
    if (resultPanel_) slotPanels_.Append((int)MvPanel::Result);
    slotPanels_.Append(-1);
    slotPanels_.Append((int)MvPanel::Local);
  }
  else
  {
    slotPanels_.Append((int)MvPanel::Remote);
    slotPanels_.Append(-1);
    int middle = (resultPanel_ && showingBase_) ? (int)MvPanel::Common : (int)MvPanel::Result;
    slotPanels_.Append(middle);
    slotPanels_.Append(-1);
    slotPanels_.Append((int)MvPanel::Local);
  }

  auto HwndFor = [this](int slot) -> WinHwnd
  {
    switch ((MvPanel)slot)
    {
      case MvPanel::Remote: return remote_.hwnd;
      case MvPanel::Common: return common_.hwnd;
      case MvPanel::Local: return local_.hwnd;
      case MvPanel::Result: return result_.hwnd;
    }
    return nullptr;
  };

  int n = slotPanels_.GetNumElements();
  int nPanels = 0;
  for (int i = 0; i < n; i++) if (slotPanels_[i] >= 0) nPanels++;
  if (nPanels == 0) return;

  int stripW = (nPanels > 1) ? tMath::tMax(12, W / 64) : 0;
  int totalStrips = stripW * (nPanels - 1);
  int panelW = (W - totalStrips) / nPanels;
  if (panelW < 60) panelW = 60;

  int x = 0;
  for (int i = 0; i < n; i++)
  {
    WinRect r = {};
    if (slotPanels_[i] >= 0)
    {
      WinHwnd h = HwndFor(slotPanels_[i]);
      r.left = x;
      r.top = 0;
      r.right = x + panelW;
      r.bottom = H;
      if (h) SetWindowPos(h, nullptr, x, 0, panelW, H, SWP_NOZORDER);
      x += panelW;
    }
    else
    {
      r.left = x;
      r.top = 0;
      r.right = x + stripW;
      r.bottom = H;
      x += stripW;
    }
    slotRects_.Append(r);
  }

  // Show/hide windows per layout (the middle base/result pair toggles).
  auto SyncVisibility = [this, &HwndFor](WinHwnd h)
  {
    if (!h) return;
    bool vis = false;
    for (int i = 0; i < slotPanels_.GetNumElements(); i++)
      if (HwndFor(slotPanels_[i]) == h) { vis = true; break; }
    ShowWindow(h, vis ? SW_SHOWNOACTIVATE : SW_HIDE);
  };
  SyncVisibility(remote_.hwnd);
  SyncVisibility(common_.hwnd);
  SyncVisibility(local_.hwnd);
  SyncVisibility(result_.hwnd);

  InvalidateRect(parent_, nullptr, false);
}

void MergeView::DrawStrips()
{
  int n = slotPanels_.GetNumElements();
  if (n < 3) return;
  HDC dc = GetDC(parent_);
  if (!dc) return;

  Theme::Colours const& c = Theme::Table(themeMode_);
  HBRUSH neutral = CreateSolidBrush(CRef(c.stripNeutral));
  HBRUSH red = CreateSolidBrush(CRef(c.stripRed));
  HBRUSH green = CreateSolidBrush(CRef(c.stripGreen));

  for (int i = 1; i < n - 1; i++)
  {
    if (slotPanels_[i] != -1) continue;
    int left = slotPanels_[i - 1];
    int right = slotPanels_[i + 1];
    if (left == (int)MvPanel::Remote || right == (int)MvPanel::Remote)
      DrawSideStrip(dc, MvPanel::Remote, slotRects_[i]);
    else if (left == (int)MvPanel::Local || right == (int)MvPanel::Local)
      DrawSideStrip(dc, MvPanel::Local, slotRects_[i]);
    else
      FillRect(dc, &slotRects_[i], neutral);
  }

  DeleteObject(neutral);
  DeleteObject(red);
  DeleteObject(green);
  ReleaseDC(parent_, dc);
}

void MergeView::DrawSideStrip(HDC dc, MvPanel side, WinRect const& gap)
{
  bool isA = (side == MvPanel::Remote);
  MvPanelState const& P = isA ? remote_ : local_;
  WinHwnd h = P.hwnd;
  if (!h) return;

  Theme::Colours const& c = Theme::Table(themeMode_);
  HBRUSH neutral = CreateSolidBrush(CRef(c.stripNeutral));
  HBRUSH red = CreateSolidBrush(CRef(c.stripRed));
  HBRUSH green = CreateSolidBrush(CRef(c.stripGreen));

  int lineH = int(Editor::Send(h, M::TextHeight)) + 1;

  // Build segments relative to this side:
  //   type 0: common (neutral), 1: this side's unique lines (red),
  //   type 2: other side's insertion at a boundary (green).
  tArray<int> segType, segS0, segS1;
  int cursor = 0;
  for (int i = 0; i < rows_.GetNumElements(); i++)
  {
    Row const& r = rows_[i];
    bool mine = (r.side == Side::None) || ((r.side == Side::A) == isA);
    if (mine)
    {
      int s0 = isA ? r.aStart : r.bStart;
      int cnt = isA ? r.aCount : r.bCount;
      segType.Append(r.common() ? 0 : 1);
      segS0.Append(s0);
      segS1.Append(s0 + cnt);
    }
    else
    {
      segType.Append(2);
      segS0.Append(cursor);
      segS1.Append(cursor);
    }
    if (r.common()) cursor += (isA ? r.aCount : r.bCount);
    else if ((r.side == Side::A) == isA) cursor += (isA ? r.aCount : r.bCount);
  }

  for (int s = 0; s < segType.GetNumElements(); s++)
  {
    int type = segType[s];
    int top = -1, bottom = -1;
    if (type == 2)
    {
      int disp = DispOf(P, segS0[s]);
      if (disp < 0) continue;
      int y = int(Editor::Send(h, M::VisibleFromDocLine, disp));
      if (y < 0) continue;
      top = y - 4;
      bottom = y;
    }
    else
    {
      int d0 = DispOf(P, segS0[s]);
      int d1 = DispOf(P, segS1[s] - 1);
      if (d0 < 0 || d1 < 0 || d1 < d0) continue;
      int y0 = int(Editor::Send(h, M::VisibleFromDocLine, d0));
      int y1 = int(Editor::Send(h, M::VisibleFromDocLine, d1));
      if (y0 < 0 || y1 < 0) continue;
      top = y0;
      bottom = y1 + lineH;
    }
    if (bottom <= top) continue;
    WinRect r = { gap.left, top, gap.right, bottom };
    if (r.bottom < gap.top || r.top > gap.bottom) continue;
    if (r.top < gap.top) r.top = gap.top;
    if (r.bottom > gap.bottom) r.bottom = gap.bottom;
    FillRect(dc, &r, (type == 0) ? neutral : ((type == 1) ? red : green));
  }

  DeleteObject(neutral);
  DeleteObject(red);
  DeleteObject(green);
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
}

int MergeView::FirstVisibleSourceLine(MvPanelState const& p) const
{
  int firstVis = Editor::FirstVisibleLine(p.hwnd);
  if (firstVis < 0) firstVis = 0;
  if (p.srcToDisp.GetNumElements() == 0) return firstVis; // Expanded: identity.
  if (firstVis >= p.dispToSrc.GetNumElements()) firstVis = p.dispToSrc.GetNumElements() - 1;
  return p.dispToSrc[firstVis];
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
