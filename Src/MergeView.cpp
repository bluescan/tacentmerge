#include "MergeView.h"
#include "Editor.h"
#include "ScrollbarStrip.h"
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
`ttString JoinLines(tArray<tString> const& lines)
`t{
`t`ttString out;
`t`tfor (int i = 0; i < lines.GetNumElements(); i++)
`t`t{
`t`t`tif (i > 0) out.Append("\n");
`t`t`tout.Append(lines[i]);
`t`t}
`t`treturn out;
`t}
}

MergeView::MergeView(WinHwnd parent, tString const& fontName, Theme::Mode theme,
`t`t`t`t`t`t`t`t`t`t tString const& remotePath, tString const& remoteText,
`t`t`t`t`t`t`t`t`t`t tString const& commonPath, tString const& commonText,
`t`t`t`t`t`t`t`t`t`t tString const& localPath, tString const& localText,
`t`t`t`t`t`t`t`t`t`t int mode, bool resultPanel)
`t: parent_(parent), fontName_(fontName), themeMode_(theme), mode_(mode), resultPanel_(resultPanel)
{
`ttextRemote_ = remoteText;
`ttextCommon_ = commonText;
`ttextLocal_ = localText;
`tremote_.path = remotePath;
`tcommon_.path = commonPath;
`tlocal_.path = localPath;

`tBuildPanels();
`tRebuildDiff();
}

MergeView::~MergeView()
{
`tif (remote_.sb) DestroyWindow(remote_.sb);
`tif (common_.sb) DestroyWindow(common_.sb);
`tif (local_.sb) DestroyWindow(local_.sb);
`tif (result_.sb) DestroyWindow(result_.sb);
`tif (remote_.hwnd) DestroyWindow(remote_.hwnd);
`tif (common_.hwnd) DestroyWindow(common_.hwnd);
`tif (local_.hwnd) DestroyWindow(local_.hwnd);
`tif (result_.hwnd) DestroyWindow(result_.hwnd);
`tif (remote_.hwnd) DestroyWindow(remote_.hwnd);
`tif (common_.hwnd) DestroyWindow(common_.hwnd);
`tif (local_.hwnd) DestroyWindow(local_.hwnd);
`tif (result_.hwnd) DestroyWindow(result_.hwnd);
}

void MergeView::BuildPanels()
{
`tauto CreatePanel = [this](MvPanelState* P, tString const& path, tString const& text, bool readOnly)
`t{
`t`tP->path = path;
`t`tP->hwnd = Editor::Create(parent_);
`t`tif (!P->hwnd) return;
`t`tApplyThemeTo(P->hwnd, path);
`t`tEditor::SetText(P->hwnd, text);
`t`tEditor::SetReadOnly(P->hwnd, readOnly);
`t`t// The native vertical scrollbar is replaced by our own owner-drawn strip
`t`t// (ScrollStrip), so hide it. Wheel/keyboard scrolling still work in
`t`t// Scintilla, and the strip handles drag/track-click scrolling.
`t`tEditor::SetVerticalScrollbarVisible(P->hwnd, false);
`t`tEditor::Send(P->hwnd, M::SetHScrollBar, 0);
`t`tP->sb = ScrollbarStrip::Create(parent_, P->hwnd, themeMode_);
`t`tEditor::Send(P->hwnd, M::SetCurrentPos, 0);
`t};

`tif (mode_ == 1)
`t{
`t`tCreatePanel(&local_, local_.path, textLocal_, false);
`t`tlocal_.readOnly = false;
`t}
`telse if (mode_ == 2)
`t{
`t`tCreatePanel(&remote_, remote_.path, textRemote_, true);
`t`tCreatePanel(&local_, local_.path, textLocal_, true);
`t`tif (resultPanel_)
`t`t{
`t`t`t// The result starts out equal to fileLocal; it is the only editable panel.
`t`t`tCreatePanel(&result_, local_.path, textLocal_, false);
`t`t`tresult_.readOnly = false;
`t`t}
`t}
`telse
`t{
`t`tCreatePanel(&remote_, remote_.path, textRemote_, true);
`t`tCreatePanel(&local_, local_.path, textLocal_, true);
`t`tif (resultPanel_)
`t`t{
`t`t`tCreatePanel(&common_, common_.path, textCommon_, true);
`t`t`tCreatePanel(&result_, local_.path, textCommon_, false);
`t`t`tresult_.readOnly = false;
`t`t`tshowingBase_ = true;
`t`t}
`t`telse
`t`t{
`t`t`t// The middle IS the merge result; it starts out equal to the common base.
`t`t`tCreatePanel(&result_, local_.path, textCommon_, false);
`t`t`tresult_.readOnly = false;
`t`t}
`t}
}

void MergeView::ApplyThemeTo(WinHwnd h, tString const& path)
{
`tif (!h) return;
`tEditor::SetLexer(h, Theme::LexerForFile(path));
`tTheme::ApplyTheme(h, fontName_, themeMode_);
`tEditor::SetTabWidth(h, 4);
}

void MergeView::ApplyThemeToAll()
{
`tif (remote_.hwnd) ApplyThemeTo(remote_.hwnd, remote_.path);
`tif (common_.hwnd) ApplyThemeTo(common_.hwnd, common_.path);
`tif (local_.hwnd)  ApplyThemeTo(local_.hwnd,  local_.path);
`tif (result_.hwnd) ApplyThemeTo(result_.hwnd, result_.path);
}

void MergeView::SetTheme(Theme::Mode theme)
{
`tif (themeMode_ == theme) return;
`tthemeMode_ = theme;
`tApplyThemeToAll();
`tif (remote_.sb) ScrollbarStrip::SetTheme(remote_.sb, theme);
`tif (common_.sb) ScrollbarStrip::SetTheme(common_.sb, theme);
`tif (local_.sb)  ScrollbarStrip::SetTheme(local_.sb, theme);
`tif (result_.sb) ScrollbarStrip::SetTheme(result_.sb, theme);
`tif (parent_) InvalidateRect(parent_, nullptr, false);
}

void MergeView::RebuildDiff()
{
`trows_ = tArray<Row>();
`tif (mode_ >= 2 && remote_.hwnd && local_.hwnd)
`t`trows_ = Diff::DiffLines(textRemote_, textLocal_);
}

DiffStats MergeView::Stats() const
{
`treturn Diff::StatsOf(rows_);
}

tString MergeView::TitleText() const
{
`ttString t = "TacentMerge";
`tt.Append(" - ");
`tif (mode_ == 1)
`t{
`t`tt.Append(local_.path);
`t}
`telse if (mode_ == 2)
`t{
`t`tt.Append(remote_.path);
`t`tt.Append("  |  ");
`t`tt.Append(local_.path);
`t}
`telse
`t{
`t`tt.Append(remote_.path);
`t`tt.Append("  |  ");
`t`tt.Append(common_.path);
`t`tt.Append("  |  ");
`t`tt.Append(local_.path);
`t}
`treturn t;
}

MvPanelState const& MergeView::Panel(MvPanel p) const
{
`tswitch (p)
`t{
`t`tcase MvPanel::Remote: return remote_;
`t`tcase MvPanel::Common: return common_;
`t`tcase MvPanel::Local: return local_;
`t`tcase MvPanel::Result: return result_;
`t}
`treturn local_;
}

bool MergeView::HasResult() const
{
`tif (mode_ == 1) return true;               // The single panel is the result.
`tif (mode_ == 2) return resultPanel_;
`treturn true;                               // 3-way always has a result.
}

tString MergeView::ResultText() const
{
`tWinHwnd h = (mode_ == 1) ? local_.hwnd : result_.hwnd;
`tif (!h) return tString();
`treturn Editor::GetText(h);
}

void MergeView::SetResultText(tString const& text)
{
`tWinHwnd h = (mode_ == 1) ? local_.hwnd : result_.hwnd;
`tif (!h) return;
`tEditor::SetText(h, text);
}

int MergeView::AutoMerge(int& numConflicts)
{
`tnumConflicts = 0;
`tif (mode_ != 3) return -1;
`ttArray<tString> base = Diff::SplitLines(textCommon_);
`ttArray<tString> rem = Diff::SplitLines(textRemote_);
`ttArray<tString> loc = Diff::SplitLines(textLocal_);
`ttArray<tString> merged = ThreeWayMerge(base, rem, loc, numConflicts,
`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t tSystem::tGetFileBaseName(remote_.path),
`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t tSystem::tGetFileBaseName(local_.path));
`tSetResultText(JoinLines(merged));
`tif (resultPanel_ && showingBase_) Flip();
`treturn numConflicts;
}

void MergeView::Flip()
{
`tif (!CanFlip()) return;
`tshowingBase_ = !showingBase_;
`tOnSize();
`tInvalidateRect(parent_, nullptr, false);
}

bool MergeView::AnyCollapsed() const
{
`treturn remote_.collapsed || local_.collapsed;
}

bool MergeView::OwnsWindow(WinHwnd h) const
{
`treturn (h == remote_.hwnd) || (h == common_.hwnd) || (h == local_.hwnd) || (h == result_.hwnd);
}


void MergeView::OnSize()
{
`tWinRect rc;
`tGetClientRect(parent_, &rc);
`tint W = rc.right;
`tint H = rc.bottom;
`tif (W < 40 || H < 40) return;

`t// The ordered list of visible panels for the current layout. In the 3-way
`t// view the middle is the common base, or the editable result when the result
`t// panel is in use and flipped to it.
`ttArray<MvPanel> panels;
`tif (mode_ == 1)
`t{
`t`tpanels.Append(MvPanel::Local);
`t}
`telse if (mode_ == 2)
`t{
`t`tpanels.Append(MvPanel::Remote);
`t`tif (resultPanel_) panels.Append(MvPanel::Result);
`t`tpanels.Append(MvPanel::Local);
`t}
`telse
`t{
`t`tpanels.Append(MvPanel::Remote);
`t`tpanels.Append((resultPanel_ && showingBase_) ? MvPanel::Common : MvPanel::Result);
`t`tpanels.Append(MvPanel::Local);
`t}

`tint nPanels = panels.GetNumElements();
`tif (nPanels == 0) return;

`tauto HwndFor = [this](MvPanel p) -> WinHwnd
`t{
`t`tswitch (p)
`t`t{
`t`t`tcase MvPanel::Remote: return remote_.hwnd;
`t`t`tcase MvPanel::Common: return common_.hwnd;
`t`t`tcase MvPanel::Local:  return local_.hwnd;
`t`t`tcase MvPanel::Result: return result_.hwnd;
`t`t}
`t`treturn nullptr;
`t};

`t// Each panel cell holds the editor plus a thin owner-drawn scrollbar strip on
`t// its right edge.
`tauto SbFor = [this](MvPanel p) -> WinHwnd
`t{
`t`tswitch (p)
`t`t{
`t`t`tcase MvPanel::Remote: return remote_.sb;
`t`t`tcase MvPanel::Common: return common_.sb;
`t`t`tcase MvPanel::Local:  return local_.sb;
`t`t`tcase MvPanel::Result: return result_.sb;
`t`t}
`t`treturn nullptr;
`t};

`tint stripW = ScrollbarStrip::Width();
`tint cellW = W / nPanels;
`tif (cellW < 60) cellW = 60;
`tint x = 0;
`tfor (int i = 0; i < nPanels; i++)
`t{
`t`tint w = (i == nPanels - 1) ? (W - x) : cellW; // last panel absorbs rounding
`t`tWinHwnd h = HwndFor(panels[i]);
`t`tWinHwnd sb = SbFor(panels[i]);
`t`tint editorW = w - stripW;
`t`tif (editorW < 20) editorW = 20;
`t`tif (h) SetWindowPos(h, nullptr, x, 0, editorW, H, SWP_NOZORDER);
`t`tif (sb) SetWindowPos(sb, nullptr, x + w - stripW, 0, stripW, H, SWP_NOZORDER);
`t`tx += w;
`t}

`t// Show the panels (and their strips) in this layout, hide the rest (the
`t// middle base/result pair toggles with Flip()).
`tstruct HPair { WinHwnd ed; WinHwnd sb; };
`tHPair all[4] = {
`t`t{ remote_.hwnd, remote_.sb },
`t`t{ common_.hwnd, common_.sb },
`t`t{ local_.hwnd,  local_.sb },
`t`t{ result_.hwnd, result_.sb },
`t};
`tfor (int i = 0; i < 4; i++)
`t{
`t`tif (!all[i].ed && !all[i].sb) continue;
`t`tbool vis = false;
`t`tfor (int j = 0; j < nPanels; j++)
`t`t`tif (HwndFor(panels[j]) == all[i].ed) { vis = true; break; }
`t`tif (all[i].ed) ShowWindow(all[i].ed, vis ? SW_SHOWNOACTIVATE : SW_HIDE);
`t`tif (all[i].sb) ShowWindow(all[i].sb, vis ? SW_SHOWNOACTIVATE : SW_HIDE);
`t}

`tInvalidateRect(parent_, nullptr, false);
`tInvalidateStrips();
}

void MergeView::CollapseAll()
{
`tif (mode_ >= 2)
`t{
`t`tCollapsePanel(MvPanel::Remote);
`t`tCollapsePanel(MvPanel::Local);
`t}
}

void MergeView::ExpandPanel(MvPanel p)
{
`tif (p != MvPanel::Remote && p != MvPanel::Local) return;
`tMvPanelState* P = (p == MvPanel::Remote) ? &remote_ : &local_;
`tif (!P->collapsed) return;
`tExpandPanelCore(p);
}

void MergeView::ExpandPanelCore(MvPanel p)
{
`tMvPanelState* P = (p == MvPanel::Remote) ? &remote_ : &local_;
`tif (!P || !P->hwnd) return;
`tP->collapsed = false;
`tP->srcToDisp = tArray<int>();
`tP->dispToSrc = tArray<int>();
`tP->hunkLine = tArray<int>();
`ttString text = (p == MvPanel::Remote) ? textRemote_ : textLocal_;
`tEditor::SetText(P->hwnd, text);
`tEditor::Send(P->hwnd, M::SetCurrentPos, 0);
`tOnSize();
`tInvalidateRect(parent_, nullptr, false);
`tRefreshStrips();
}

void MergeView::CollapsePanel(MvPanel p)
{
`tif (p != MvPanel::Remote && p != MvPanel::Local) return;
`tMvPanelState* P = (p == MvPanel::Remote) ? &remote_ : &local_;
`tif (!P || !P->hwnd) return;
`tbool isA = (p == MvPanel::Remote);
`ttArray<tString> srcLines = Diff::SplitLines(isA ? textRemote_ : textLocal_);
`tint numSrc = srcLines.GetNumElements();

`ttArray<tString> disp;
`ttArray<int> s2d, d2s, hunk, isPlaceholder;
`thunk.ResizeTo(numSrc);
`tint dispLine = 0;
`tint cursor = 0;
`tfor (int i = 0; i < rows_.GetNumElements(); i++)
`t{
`t`tRow const& r = rows_[i];
`t`tbool mine = (r.side == Side::None) || ((r.side == Side::A) == isA);
`t`tif (mine)
`t`t{
`t`t`tint s0 = isA ? r.aStart : r.bStart;
`t`t`tint cnt = isA ? r.aCount : r.bCount;
`t`t`tif (r.common())
`t`t`t{
`t`t`t`tfor (int q = 0; q < cnt; q++)
`t`t`t`t{
`t`t`t`t`ts2d.Append(dispLine + q);
`t`t`t`t`td2s.Append(s0 + q);
`t`t`t`t`tisPlaceholder.Append(0);
`t`t`t`t`tdisp.Append(srcLines[s0 + q]);
`t`t`t`t}
`t`t`t`tdispLine += cnt;
`t`t`t}
`t`t`telse
`t`t`t{
`t`t`t`t// This side's unique lines: one placeholder row.
`t`t`t`tchar num[24];
`t`t`t`tsprintf_s(num, sizeof(num), "%d", cnt);
`t`t`t`ttString ph = "\xE2\x80\xA6 ";
`t`t`t`tph.Append(num);
`t`t`t`tfor (int q = 0; q < cnt; q++)
`t`t`t`t{
`t`t`t`t`ts2d.Append(dispLine);
`t`t`t`t`thunk[s0 + q] = 1;
`t`t`t`t}
`t`t`t`td2s.Append(s0);
`t`t`t`tisPlaceholder.Append(1);
`t`t`t`tdisp.Append(ph);
`t`t`t`tdispLine++;
`t`t`t}
`t`t}
`t`telse
`t`t{
`t`t`t// Other side's insertion: one placeholder row at the boundary.
`t`t`td2s.Append(cursor);
`t`t`tisPlaceholder.Append(1);
`t`t`tdisp.Append("\xE2\x80\xA6");
`t`t`tdispLine++;
`t`t}
`t`tif (r.common()) cursor += (isA ? r.aCount : r.bCount);
`t`telse if ((r.side == Side::A) == isA) cursor += (isA ? r.aCount : r.bCount);
`t}

`tEditor::SetText(P->hwnd, JoinLines(disp));
`t// Style placeholder rows.
`tfor (int i = 0; i < dispLine; i++)
`t{
`t`tif (!isPlaceholder[i]) continue;
`t`tint pos = int(Editor::Send(P->hwnd, M::PositionFromLine, i));
`t`tint end = int(Editor::Send(P->hwnd, M::GetLineEndPosition, i));
`t`tEditor::Send(P->hwnd, M::SetCurrentPos, pos);
`t`tEditor::Send(P->hwnd, M::SetStyling, end - pos, 10);
`t}
`tEditor::Send(P->hwnd, M::SetCurrentPos, 0);

`tP->collapsed = true;
`tP->srcToDisp = s2d;
`tP->dispToSrc = d2s;
`tP->hunkLine = hunk;
`tOnSize();
`tInvalidateRect(parent_, nullptr, false);
`tRefreshStrips();
}

int MergeView::FirstVisibleSourceLine(MvPanelState const& p) const
{
`tint firstVis = Editor::FirstVisibleLine(p.hwnd);
`tif (firstVis < 0) firstVis = 0;
`tif (p.srcToDisp.GetNumElements() == 0) return firstVis; // Expanded: identity.
`tif (firstVis >= p.dispToSrc.GetNumElements()) firstVis = p.dispToSrc.GetNumElements() - 1;
`treturn p.dispToSrc[firstVis];
}

void MergeView::RefreshStrips()
{
`tif (mode_ < 2) return;
`tauto apply = [&](MvPanelState const& P, bool isA)
`t{
`t`tif (!P.sb) return;
`t`tint total = Editor::GetLineCount(P.hwnd);
`t`tif (total < 1) total = 1;
`t`tbool collapsed = (P.srcToDisp.GetNumElements() > 0);
`t`t// Remote (side A) unique lines -> deletion colour; local (side B) unique
`t`t// lines -> addition colour. (git old->new convention: left is "old".)
`t`tScrollbarStrip::Mark type = isA ? ScrollbarStrip::Mark::Deletion
`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t`t: ScrollbarStrip::Mark::Addition;
`t`ttArray<ScrollbarStrip::Marker> mks;
`t`tfor (int i = 0; i < rows_.GetNumElements(); i++)
`t`t{
`t`t`tRow const& r = rows_[i];
`t`t`tif (r.common()) continue;
`t`t`tbool mine = (r.side == Side::A) ? isA : ((r.side == Side::B) && !isA);
`t`t`tif (!mine) continue;
`t`t`tint s0 = isA ? r.aStart : r.bStart;
`t`t`tint cnt = isA ? r.aCount : r.bCount;
`t`t`tif (cnt < 1) continue;
`t`t`t// One marker per run, positioned at the middle of the run.
`t`t`tint midSrc = s0 + cnt / 2;
`t`t`tint disp = midSrc;
`t`t`tif (collapsed && midSrc < P.srcToDisp.GetNumElements()) disp = P.srcToDisp[midSrc];
`t`t`tif (disp < 0) disp = 0;
`t`t`tif (disp >= total) disp = total - 1;
`t`t`tScrollbarStrip::Marker mk;
`t`t`tmk.frac = (float)((disp + 0.5) / total);
`t`t`tmk.type = type;
`t`t`tmk.height = 6;
`t`t`tmks.Append(mk);
`t`t}
`t`tScrollbarStrip::SetMarkers(P.sb, mks.GetElements(), mks.GetNumElements());
`t};
`tapply(remote_, true);
`tapply(local_, false);
}

void MergeView::InvalidateStrips()
{
`tif (remote_.sb) ScrollbarStrip::Invalidate(remote_.sb);
`tif (common_.sb) ScrollbarStrip::Invalidate(common_.sb);
`tif (local_.sb)  ScrollbarStrip::Invalidate(local_.sb);
`tif (result_.sb) ScrollbarStrip::Invalidate(result_.sb);
}

void MergeView::SyncScrolls(MvPanel from)
{
`tMvPanelState const& P = (from == MvPanel::Remote) ? remote_ : local_;
`tMvPanelState const& O = (from == MvPanel::Remote) ? local_ : remote_;
`tif (!O.hwnd) return;

`tint src = FirstVisibleSourceLine(P);
`tint target = 0;
`tif (O.srcToDisp.GetNumElements() == 0)
`t{
`t`ttarget = src;
`t}
`telse
`t{
`t`ttarget = 0;
`t`tbool found = false;
`t`tfor (int s = 0; s < O.srcToDisp.GetNumElements(); s++)
`t`t{
`t`t`tif (s < src) continue;
`t`t`tif (O.srcToDisp[s] >= 0) { target = O.srcToDisp[s]; found = true; break; }
`t`t`tif (O.dispToSrc.GetNumElements() > 0) target = O.dispToSrc[s];
`t`t}
`t`tif (!found && O.dispToSrc.GetNumElements() > 0)
`t`t`ttarget = O.dispToSrc[O.dispToSrc.GetNumElements() - 1];
`t}

`tscrolling_ = true;
`tEditor::SetVerticalScroll(O.hwnd, target);
`tscrolling_ = false;
}

void MergeView::OnNotify(WinHwnd from, int code)
{
`tif (code == SCN_UPDATEUI)
`t{
`t`tbool isRemote = (from == remote_.hwnd);
`t`tbool isLocal = (from == local_.hwnd);
`t`tif (isRemote || isLocal)
`t`t{
`t`t`tMvPanel which = isRemote ? MvPanel::Remote : MvPanel::Local;
`t`t`tMvPanelState const& P = isRemote ? remote_ : local_;
`t`t`tif (P.collapsed)
`t`t`t{
`t`t`t`t// Auto-expand when the caret lands on a placeholder row.
`t`t`t`tint caretPos = int(Editor::Send(from, M::GetCurrentPos));
`t`t`t`tint caret = int(Editor::Send(from, M::LineFromPosition, caretPos));
`t`t`t`tif (caret >= 0 && caret < P.dispToSrc.GetNumElements())
`t`t`t`t{
`t`t`t`t`tint src = P.dispToSrc[caret];
`t`t`t`t`tif (src >= 0 && src < P.hunkLine.GetNumElements() && P.hunkLine[src])
`t`t`t`t`t{
`t`t`t`t`t`tExpandPanel(which);
`t`t`t`t`t`treturn;
`t`t`t`t`t}
`t`t`t`t}
`t`t`t`tif (!scrolling_) SyncScrolls(which);
`t`t`t}
`t`t}
`t`t// Keep every strip's thumb in sync with its panel's scroll position.
`t`tInvalidateStrips();
`t}
}
