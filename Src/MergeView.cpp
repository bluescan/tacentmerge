#include "MergeView.h"
#include "Editor.h"
#include "ScrollbarStrip.h"
#include "ChangeMapStrip.h"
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
	RefreshChangeMaps();
}


MergeView::~MergeView()
{
	if (remote_.cm) DestroyWindow(remote_.cm);
	if (common_.cm) DestroyWindow(common_.cm);
	if (local_.cm) DestroyWindow(local_.cm);
	if (result_.cm) DestroyWindow(result_.cm);
	if (remote_.sb) DestroyWindow(remote_.sb);
	if (common_.sb) DestroyWindow(common_.sb);
	if (local_.sb) DestroyWindow(local_.sb);
	if (result_.sb) DestroyWindow(result_.sb);
	if (remote_.hwnd) DestroyWindow(remote_.hwnd);
	if (common_.hwnd) DestroyWindow(common_.hwnd);
	if (local_.hwnd) DestroyWindow(local_.hwnd);
	if (result_.hwnd) DestroyWindow(result_.hwnd);
	if (remote_.hwnd) DestroyWindow(remote_.hwnd);
	if (common_.hwnd) DestroyWindow(common_.hwnd);
	if (local_.hwnd) DestroyWindow(local_.hwnd);
	if (result_.hwnd) DestroyWindow(result_.hwnd);
}


void MergeView::SetTopMargin(int h)
{
	topMargin_ = h;
	OnSize();
}


void MergeView::BuildPanels()
{
	auto CreatePanel = [this](MvPanelState* P, tString const& path, tString const& text, bool readOnly, bool makeSb = true)
	{
		P->path = path;
		P->hwnd = Editor::Create(parent_);
		if (!P->hwnd) return;
		ApplyThemeTo(P->hwnd, path);
		// Initialize the bar text (painted by the parent in WM_PAINT).
		{
			tString enc = (P->encoding == 2) ? "UTF-32" : (P->encoding == 1) ? "UTF-16" : "UTF-8";
			tString eol = (P->lineEnding == 3) ? "MIX" : (P->lineEnding == 2) ? "CR" : (P->lineEnding == 1) ? "CRLF" : "LF";
			P->statusL = "Ln 1, Col 1";
			P->statusR = enc + "  " + eol;
		}
		Editor::SetText(P->hwnd, text);
		Editor::SetReadOnly(P->hwnd, readOnly);
		// The native vertical scrollbar is replaced by our own owner-drawn strip
		// (ScrollStrip), so hide it. Wheel/keyboard scrolling still work in
		// Scintilla, and the strip handles drag/track-click scrolling.
		Editor::SetVerticalScrollbarVisible(P->hwnd, false);
		Editor::Send(P->hwnd, M::SetHScrollBar, 0);
		if (makeSb)
			P->sb = ScrollbarStrip::Create(parent_, P->hwnd, themeMode_);
		Editor::Send(P->hwnd, M::SetCurrentPos, 0);
		// Detect file encoding (BOM) and line ending.
		{
			tArray<uint8> head;
			if (tSystem::tLoadFileHead(path, 4, head) && head.GetNumElements() >= 2)
			{
				if (head.GetNumElements() >= 4 && head[0] == 0xFF && head[1] == 0xFE && head[2] == 0x00 && head[3] == 0x00)
					P->encoding = 2; // UTF-32LE
				else if (head.GetNumElements() >= 3 && head[0] == 0xEF && head[1] == 0xBB && head[2] == 0xBF)
					P->encoding = 0; // UTF-8 BOM
				else if (head[0] == 0xFF && head[1] == 0xFE)
					P->encoding = 1; // UTF-16LE
				else if (head[0] == 0xFE && head[1] == 0xFF)
					P->encoding = 1; // UTF-16BE
			}
			// Detect line ending from the text content.
			const char* t = text.Chz();
			int len = text.Length();
			bool hasCRLF = false, hasLF = false, hasCR = false;
			for (int i = 0; i < len - 1; i++)
			{
				if (t[i] == '\r')
				{
					if (t[i+1] == '\n') hasCRLF = true;
					else hasCR = true;
				}
				else if (t[i] == '\n') hasLF = true;
				if (hasCRLF && hasLF && hasCR) break;
			}
			int count = (hasCRLF ? 1 : 0) + (hasLF ? 1 : 0) + (hasCR ? 1 : 0);
			if (count > 1) P->lineEnding = 3; // MIX
			else if (hasCRLF) P->lineEnding = 1;
			else if (hasCR) P->lineEnding = 2;
			else P->lineEnding = 0; // LF (default)
		}
	};

	if (mode_ == 1)
	{
		CreatePanel(&local_, local_.path, textLocal_, false);
		local_.readOnly = false;
	}
	else if (mode_ == 2)
	{
		CreatePanel(&remote_, remote_.path, textRemote_, true);
		CreatePanel(&local_, local_.path, textLocal_, true);
		if (resultPanel_)
		{
			// The result starts out equal to fileLocal; it is the only editable panel.
			CreatePanel(&result_, local_.path, textLocal_, false);
			result_.readOnly = false;
		}
	}
	else
	{
		CreatePanel(&remote_, remote_.path, textRemote_, true);
		CreatePanel(&local_, local_.path, textLocal_, true);
		if (resultPanel_)
		{
			// Middle panels: no scrollbar strip (the two outer panels have them).
			CreatePanel(&common_, common_.path, textCommon_, true, /*makeSb=*/false);
			CreatePanel(&result_, local_.path, textCommon_, false, /*makeSb=*/false);
			result_.readOnly = false;
			showingBase_ = true;
		}
		else
		{
			// The middle IS the merge result; it starts out equal to the common base.
			CreatePanel(&result_, local_.path, textCommon_, false, /*makeSb=*/false);
			result_.readOnly = false;
		}
	}

	// Create change-map strips between adjacent panels (2-way: 1 strip; 3-way: 2 strips).
	if (mode_ >= 2)
	{
		// First gap: between left panel (remote) and middle/right panel.
		remote_.cm = ChangeMapStrip::Create(parent_, themeMode_);
		// Second gap (3-way only): between middle and right (local).
		if (mode_ == 3)
		{
			// The change map for the middle->local gap is owned by the middle panel.
			if (resultPanel_ && showingBase_)
				common_.cm = ChangeMapStrip::Create(parent_, themeMode_);
			else
				result_.cm = ChangeMapStrip::Create(parent_, themeMode_);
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
	if (remote_.sb) ScrollbarStrip::SetTheme(remote_.sb, theme);
	if (common_.sb) ScrollbarStrip::SetTheme(common_.sb, theme);
	if (local_.sb)  ScrollbarStrip::SetTheme(local_.sb, theme);
	if (result_.sb) ScrollbarStrip::SetTheme(result_.sb, theme);
	if (remote_.cm) ChangeMapStrip::SetTheme(remote_.cm, theme);
	if (common_.cm) ChangeMapStrip::SetTheme(common_.cm, theme);
	if (result_.cm) ChangeMapStrip::SetTheme(result_.cm, theme);
	if (parent_) InvalidateRect(parent_, nullptr, false);
}


void MergeView::RebuildDiff()
{
	rows_ = tArray<Row>();
	rowsRC_ = tArray<Row>();
	rowsCL_ = tArray<Row>();
	if (mode_ >= 2 && remote_.hwnd && local_.hwnd)
		rows_ = Diff::DiffLines(textRemote_, textLocal_);
	if (mode_ == 3 && textCommon_.Length() > 0)
	{
		rowsRC_ = Diff::DiffLines(textRemote_, textCommon_);
		rowsCL_ = Diff::DiffLines(textCommon_, textLocal_);
	}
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


MvPanelState* MergeView::State(MvPanel p)
{
	switch (p)
	{
		case MvPanel::Remote: return &remote_;
		case MvPanel::Common: return &common_;
		case MvPanel::Local:  return &local_;
		case MvPanel::Result: return &result_;
	}
	return &local_;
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
	int topY = topMargin_;
	if (W < 40 || H < 40 + topY) return;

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

	// Each panel cell holds the editor plus a thin owner-drawn scrollbar strip on
	// its right edge.
	auto SbFor = [this](MvPanel p) -> WinHwnd
	{
		switch (p)
		{
			case MvPanel::Remote: return remote_.sb;
			case MvPanel::Common: return common_.sb;
			case MvPanel::Local:  return local_.sb;
			case MvPanel::Result: return result_.sb;
		}
		return nullptr;
	};


	

	// Layout: [sb] [panel0] [cm] [panel1] [cm] [panel2] [sb]
	// The scrollbar strips are OUTSIDE the panels (far left and far right).
	int stripW = ScrollbarStrip::Width();
	int cmW = (mode_ >= 2) ? ChangeMapStrip::Width() : 0;
	int nGaps = (mode_ >= 3) ? 2 : (mode_ == 2 ? 1 : 0);
	// Account for both outer scrollbars in the width budget.
	int sbTotal = (nPanels >= 2) ? 2 * stripW : 0;
	int cellW = (W - sbTotal - nGaps * cmW) / nPanels;
	if (cellW < 60) cellW = 60;
	int titleH = 34;
	int statusH = 34;
	int editorH = H - topY - titleH - statusH;
	if (editorH < 20) editorH = 20;

	int x = (nPanels >= 2) ? stripW : 0;
	for (int i = 0; i < nPanels; i++)
	{
		int w = cellW;
		if (i == nPanels - 1)
			w = W - x - ((nPanels >= 2) ? stripW : 0);
		WinHwnd h = HwndFor(panels[i]);
		WinHwnd sb = SbFor(panels[i]);
		int editorW = w; // scrollbar is now outside the panel cell
		if (editorW < 20) editorW = 20;
		MvPanelState* P = State(panels[i]);
		if (h) SetWindowPos(h, nullptr, x, topY + titleH, editorW, editorH, SWP_NOZORDER);
		if (P->titleBar) SetWindowPos(P->titleBar, nullptr, x, topY, w, titleH, SWP_NOZORDER);
		int sbHalf = w / 2;
		if (P->statusBarL) SetWindowPos(P->statusBarL, nullptr, x, H - statusH, sbHalf, statusH, SWP_NOZORDER);
		if (P->statusBarR) SetWindowPos(P->statusBarR, nullptr, x + sbHalf, H - statusH, w - sbHalf, statusH, SWP_NOZORDER);
		x += w;

		// Place the change-map strip after this panel (before the next).
		if (i < nPanels - 1 && P->cm)
		{
			SetWindowPos(P->cm, nullptr, x, topY + titleH, cmW, H - topY - titleH - statusH, SWP_NOZORDER);
			ShowWindow(P->cm, SW_SHOWNOACTIVATE);
		}
		else if (P->cm)
		{
			ShowWindow(P->cm, SW_HIDE);
		}
		x += (i < nPanels - 1) ? cmW : 0;
	}

	// Position the scrollbar strips on the outer edges.
	if (nPanels >= 2)
	{
		WinHwnd leftSb = SbFor(panels[0]);
		if (leftSb)
			SetWindowPos(leftSb, nullptr, 0, topY + titleH, stripW, H - topY - titleH - statusH, SWP_NOZORDER);
		WinHwnd rightSb = SbFor(panels[nPanels - 1]);
		if (rightSb)
			SetWindowPos(rightSb, nullptr, W - stripW, topY + titleH, stripW, H - topY - titleH - statusH, SWP_NOZORDER);
		// Hide scrollbars of panels that are NOT the first or last (e.g. middle in 3-way).
		for (int i = 1; i < nPanels - 1; i++)
		{
			WinHwnd sbMid = SbFor(panels[i]);
			if (sbMid) ShowWindow(sbMid, SW_HIDE);
		}
	}

	// Show the panels (and their strips) in this layout, hide the rest (the
	// middle base/result pair toggles with Flip()).
	struct HPair { WinHwnd ed; WinHwnd sb; };
	HPair all[4] = {
		{ remote_.hwnd, remote_.sb },
		{ common_.hwnd, common_.sb },
		{ local_.hwnd,  local_.sb },
		{ result_.hwnd, result_.sb },
	};
	for (int i = 0; i < 4; i++)
	{
		if (!all[i].ed && !all[i].sb) continue;
		bool vis = false;
		for (int j = 0; j < nPanels; j++)
			if (HwndFor(panels[j]) == all[i].ed) { vis = true; break; }
		if (all[i].ed) ShowWindow(all[i].ed, vis ? SW_SHOWNOACTIVATE : SW_HIDE);
		if (all[i].sb) ShowWindow(all[i].sb, vis ? SW_SHOWNOACTIVATE : SW_HIDE);
	}

	InvalidateRect(parent_, nullptr, false);
	InvalidateStrips();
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
	RefreshStrips();
	RefreshChangeMaps();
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
				tString ph;
				tsPrintf(ph, "\xE2\x80\xA6 %d", cnt);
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
	RefreshStrips();
	RefreshChangeMaps();
}


int MergeView::FirstVisibleSourceLine(MvPanelState const& p) const
{
	int firstVis = Editor::FirstVisibleLine(p.hwnd);
	if (firstVis < 0) firstVis = 0;
	if (p.srcToDisp.GetNumElements() == 0) return firstVis; // Expanded: identity.
	if (firstVis >= p.dispToSrc.GetNumElements()) firstVis = p.dispToSrc.GetNumElements() - 1;
	return p.dispToSrc[firstVis];
}


void MergeView::RefreshStrips()
{
	if (mode_ < 2) return;
	auto apply = [&](MvPanelState const& P, bool isA)
	{
		if (!P.sb) return;
		int total = Editor::GetLineCount(P.hwnd);
		if (total < 1) total = 1;
		bool collapsed = (P.srcToDisp.GetNumElements() > 0);
		// Remote (side A) unique lines -> deletion colour; local (side B) unique
		// lines -> addition colour. (git old->new convention: left is "old".)
		ScrollbarStrip::Mark type = isA ? ScrollbarStrip::Mark::Deletion
																		: ScrollbarStrip::Mark::Addition;
		tArray<ScrollbarStrip::Marker> mks;
		for (int i = 0; i < rows_.GetNumElements(); i++)
		{
			Row const& r = rows_[i];
			if (r.common()) continue;
			bool mine = (r.side == Side::A) ? isA : ((r.side == Side::B) && !isA);
			if (!mine) continue;
			int s0 = isA ? r.aStart : r.bStart;
			int cnt = isA ? r.aCount : r.bCount;
			if (cnt < 1) continue;
			// One marker per run, positioned at the middle of the run.
			int midSrc = s0 + cnt / 2;
			int disp = midSrc;
			if (collapsed && midSrc < P.srcToDisp.GetNumElements()) disp = P.srcToDisp[midSrc];
			if (disp < 0) disp = 0;
			if (disp >= total) disp = total - 1;
			ScrollbarStrip::Marker mk;
			mk.frac = (float)((disp + 0.5) / total);
			mk.type = type;
			mk.height = 6;
			mks.Append(mk);
		}
		ScrollbarStrip::SetMarkers(P.sb, mks.GetElements(), mks.GetNumElements());
	};
	apply(remote_, true);
	apply(local_, false);
}


void MergeView::InvalidateStrips()
{
	if (remote_.sb) ScrollbarStrip::Invalidate(remote_.sb);
	if (common_.sb) ScrollbarStrip::Invalidate(common_.sb);
	if (local_.sb)  ScrollbarStrip::Invalidate(local_.sb);
	if (result_.sb) ScrollbarStrip::Invalidate(result_.sb);
}


void MergeView::RefreshChangeMaps()
{
	if (mode_ < 2) return;

	// Determine the visible line range from the first active panel.
	WinHwnd refPanel = remote_.hwnd ? remote_.hwnd : local_.hwnd;
	if (!refPanel) return;
	int lineH = int(Editor::Send(refPanel, M::TextHeight, 0));
	if (lineH < 1) lineH = 14;
	WinRect rcRef;
	GetClientRect(refPanel, &rcRef);
	int visHeight = rcRef.bottom - rcRef.top;
	if (visHeight < 1) visHeight = 1;

	// Map a line to its TOP edge as a fraction of the visible strip [0,1].
	// Uses pixel-accurate Y positions from Scintilla (PointYFromPosition)
	// so that partially-visible lines at the top/bottom are handled correctly.
	// Y is relative to the top of the visible area; negative = above, > visHeight = below.
	auto fracTop = [&](int line) -> float
	{
		int pos = int(Editor::Send(refPanel, M::PositionFromLine, line));
		int y = int(Editor::Send(refPanel, M::PointYFromPosition, 0, pos));
		return (float)y / (float)visHeight;
	};
	auto fracBot = [&](int line) -> float
	{
		int pos = int(Editor::Send(refPanel, M::PositionFromLine, line));
		int y = int(Editor::Send(refPanel, M::PointYFromPosition, 0, pos));
		return (float)(y + lineH) / (float)visHeight;
	};
	// Clamp to [0,1] so partially-visible lines still render.
	auto c01 = [](float f) -> float
	{
		if (f < 0) return 0;
		if (f > 1) return 1;
		return f;
	};

	// Build segments from a diff row list (generic for any pair of files).
	// Semantic types: 0=common, 1=deletion(RED), 2=addition(GREEN), 3=modification(BLUE).
	// refIsB: if true, B is the reference/base. Then A-only = addition, B-only = deletion.
	//          if false, A is the reference/base. Then A-only = deletion, B-only = addition.
	auto buildSegs = [&](tArray<Row> const& rows, bool refIsB) -> tArray<ChangeMapStrip::Seg>
	{
		tArray<ChangeMapStrip::Seg> segs;
		if (rows.GetNumElements() == 0) return segs;
		int posA = 0, posB = 0;
		for (int i = 0; i < rows.GetNumElements(); i++)
		{
			Row const& r = rows[i];
			ChangeMapStrip::Seg s;

			if (r.common())
			{
				float lTop = fracTop(r.aStart);
				float lBot = fracBot(r.aStart + r.aCount - 1);
				float rTop = fracTop(r.bStart);
				float rBot = fracBot(r.bStart + r.bCount - 1);
				posA += r.aCount;
				posB += r.bCount;
				if ((lBot < 0 && rBot < 0) || (lTop > 1 && rTop > 1)) continue;
				s.leftTop = c01(lTop); s.leftBot = c01(lBot);
				s.rightTop = c01(rTop); s.rightBot = c01(rBot);
				s.type = 0;
				segs.Append(s);
			}
			else if (r.side == Side::A)
			{
				if (i + 1 < rows.GetNumElements() && rows[i + 1].side == Side::B)
				{
					// Modification: always type 3 (BLUE).
					Row const& next = rows[i + 1];
					float lTop = fracTop(r.aStart);
					float lBot = fracBot(r.aStart + r.aCount - 1);
					float rTop = fracTop(next.bStart);
					float rBot = fracBot(next.bStart + next.bCount - 1);
					i++;
					posA += r.aCount;
					posB += next.bCount;
					if ((lBot < 0 && rBot < 0) || (lTop > 1 && rTop > 1)) continue;
					s.leftTop = c01(lTop); s.leftBot = c01(lBot);
					s.rightTop = c01(rTop); s.rightBot = c01(rBot);
					s.type = 3;
					segs.Append(s);
				}
				else
				{
					// A-only: if A is reference → deletion (RED); else addition (GREEN).
					float lTop = fracTop(r.aStart);
					float lBot = fracBot(r.aStart + r.aCount - 1);
					float anchor = fracTop(posB);
					posA += r.aCount;
					if (lBot < 0 && anchor < 0) continue;
					if (lTop > 1 && anchor > 1) continue;
					s.leftTop = c01(lTop); s.leftBot = c01(lBot);
					s.rightTop = c01(anchor); s.rightBot = c01(anchor);
					s.type = refIsB ? 2 : 1;  // addition if B is ref, deletion if A is ref
					segs.Append(s);
				}
			}
			else // Side::B
			{
				if (i + 1 < rows.GetNumElements() && rows[i + 1].side == Side::A)
				{
					// Modification (B-then-A ordering): type 3 (BLUE).
					Row const& next = rows[i + 1];
					float lTop = fracTop(next.aStart);
					float lBot = fracBot(next.aStart + next.aCount - 1);
					float rTop = fracTop(r.bStart);
					float rBot = fracBot(r.bStart + r.bCount - 1);
					i++;
					posA += next.aCount;
					posB += r.bCount;
					if ((lBot < 0 && rBot < 0) || (lTop > 1 && rTop > 1)) continue;
					s.leftTop = c01(lTop); s.leftBot = c01(lBot);
					s.rightTop = c01(rTop); s.rightBot = c01(rBot);
					s.type = 3;
					segs.Append(s);
				}
				else
				{
					// B-only: if B is reference → deletion (RED); else addition (GREEN).
					float anchor = fracTop(posA);
					float rTop = fracTop(r.bStart);
					float rBot = fracBot(r.bStart + r.bCount - 1);
					posB += r.bCount;
					if (anchor < 0 && rBot < 0) continue;
					if (anchor > 1 && rTop > 1) continue;
					s.leftTop = c01(anchor); s.leftBot = c01(anchor);
					s.rightTop = c01(rTop); s.rightBot = c01(rBot);
					s.type = refIsB ? 1 : 2;  // deletion if B is ref, addition if A is ref
					segs.Append(s);
				}
			}
		}
		return segs;
	};

	if (mode_ == 2)
	{
		// 2-way: right panel (Local) is the reference. A=Remote, B=Local.
		// refIsB = true → A-only=addition(GREEN), B-only=deletion(RED).
		tArray<ChangeMapStrip::Seg> segs = buildSegs(rows_, /*refIsB=*/true);
		if (remote_.cm)
			ChangeMapStrip::SetSegments(remote_.cm, segs.GetElements(), segs.GetNumElements());
	}
	else // mode_ == 3
	{
		// 3-way: middle panel (Common) is the reference for both strips.
		// Left strip: A=Remote, B=Common. refIsB=true → A-only=GREEN, B-only=RED.
		tArray<ChangeMapStrip::Seg> segsL = buildSegs(rowsRC_, /*refIsB=*/true);
		if (remote_.cm)
			ChangeMapStrip::SetSegments(remote_.cm, segsL.GetElements(), segsL.GetNumElements());

		// Right strip: A=Common, B=Local. refIsB=false → A-only=RED, B-only=GREEN.
		tArray<ChangeMapStrip::Seg> segsR = buildSegs(rowsCL_, /*refIsB=*/false);
		if (common_.cm)
			ChangeMapStrip::SetSegments(common_.cm, segsR.GetElements(), segsR.GetNumElements());
		else if (result_.cm)
			ChangeMapStrip::SetSegments(result_.cm, segsR.GetElements(), segsR.GetNumElements());
	}
}


void MergeView::PaintBars(HDC hdc)
{
	WinRect rc;
	GetClientRect(parent_, &rc);
	int W = rc.right;
	int H = rc.bottom;

	bool dark = (themeMode_ == Theme::Dark);
	COLORREF barBg = dark ? RGB(45, 45, 48) : RGB(240, 240, 240);
	COLORREF fg = dark ? RGB(220, 220, 220) : RGB(30, 30, 30);
	int titleH = 34;
	int statusH = 34;

	// Create the font for bar text.
	tArray<char16_t> wFont;
	int n = fontName_.GetUTF16(nullptr);
	wFont.ResizeTo(n);
	if (n > 0) fontName_.GetUTF16(wFont.GetElements());
	LOGFONTW lf {};
	lf.lfHeight = -18;
	lf.lfWeight = FW_NORMAL;
	lf.lfCharSet = DEFAULT_CHARSET;
	if (n > 0)
	{
		int copyLen = (n < LF_FACESIZE - 1) ? n : LF_FACESIZE - 1;
		wcsncpy_s(lf.lfFaceName, LF_FACESIZE, reinterpret_cast<const wchar_t*>(wFont.GetElements()), copyLen);
	}
	HFONT font = CreateFontIndirectW(&lf);
	HFONT oldFont = (HFONT)SelectObject(hdc, font);

	SetBkColor(hdc, barBg);
	SetTextColor(hdc, fg);
	HBRUSH barBrush = CreateSolidBrush(barBg);

	// Determine which panels are visible and their layout.
	MvPanel panels[4];
	int nPanels = 0;
	if (mode_ == 1)
		panels[nPanels++] = MvPanel::Local;
	else if (mode_ == 2)
	{
		panels[nPanels++] = MvPanel::Remote;
		panels[nPanels++] = MvPanel::Local;
	}
	else
	{
		panels[nPanels++] = MvPanel::Remote;
		if (resultPanel_ && !showingBase_)
			panels[nPanels++] = MvPanel::Result;
		else
			panels[nPanels++] = MvPanel::Common;
		panels[nPanels++] = MvPanel::Local;
	}

	int stripW = ScrollbarStrip::Width();
	int cellW = W / nPanels;
	if (cellW < 60) cellW = 60;
	int x = 0;

	for (int i = 0; i < nPanels; i++)
	{
		int w = (i == nPanels - 1) ? (W - x) : cellW;
		MvPanelState* P = State(panels[i]);

		// Title bar background + text.
		WinRect titleRc = { x, topMargin_, x + w, topMargin_ + titleH };
		FillRect(hdc, &titleRc, barBrush);
		tString baseName = tSystem::tGetFileBaseName(P->path);
		int nWide = baseName.GetUTF16(nullptr);
		tArray<char16_t> wName;
		wName.ResizeTo(nWide);
		if (nWide > 0) baseName.GetUTF16(wName.GetElements());
		WinRect textRc = { x + 4, topMargin_ + 5, x + w - 4, topMargin_ + titleH };
		DrawTextW(hdc, reinterpret_cast<LPCWSTR>(wName.GetElements()), -1, &textRc, DT_VCENTER | DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);

		// Status bar background + left text.
		WinRect statusRc = { x, H - statusH, x + w, H };
		FillRect(hdc, &statusRc, barBrush);
		int nL = P->statusL.GetUTF16(nullptr);
		tArray<char16_t> wL;
		wL.ResizeTo(nL);
		if (nL > 0) P->statusL.GetUTF16(wL.GetElements());
		int half = w / 2;
		WinRect leftRc = { x + 4, H - statusH + 5, x + half, H };
		DrawTextW(hdc, reinterpret_cast<LPCWSTR>(wL.GetElements()), -1, &leftRc, DT_VCENTER | DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);

		// Status bar right text.
		int nR = P->statusR.GetUTF16(nullptr);
		tArray<char16_t> wR;
		wR.ResizeTo(nR);
		if (nR > 0) P->statusR.GetUTF16(wR.GetElements());
		WinRect rightRc = { x + half, H - statusH + 5, x + w - 4, H };
		DrawTextW(hdc, reinterpret_cast<LPCWSTR>(wR.GetElements()), -1, &rightRc, DT_VCENTER | DT_RIGHT | DT_SINGLELINE | DT_NOPREFIX);

		x += w;
	}

	SelectObject(hdc, oldFont);
	DeleteObject(font);
	DeleteObject(barBrush);
}


void MergeView::SyncScrolls(MvPanel from)
{
	// Determine the source line that is first visible in the `from` panel,
	// then scroll every OTHER panel to that same source line.
	int src = FirstVisibleSourceLine(from == MvPanel::Remote ? remote_ :
		(from == MvPanel::Common ? common_ :
		(from == MvPanel::Result ? result_ : local_)));

	auto syncOne = [&](MvPanelState const& O)
	{
		if (!O.hwnd) return;
		int target = src;
		if (O.srcToDisp.GetNumElements() > 0)
		{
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
	};

	if (from == MvPanel::Remote)
	{
		syncOne(local_);
		if (common_.hwnd) syncOne(common_);
		if (result_.hwnd && !(resultPanel_ && showingBase_)) syncOne(result_);
	}
	else if (from == MvPanel::Local)
	{
		syncOne(remote_);
		if (common_.hwnd) syncOne(common_);
		if (result_.hwnd && !(resultPanel_ && showingBase_)) syncOne(result_);
	}
	else
	{
		syncOne(remote_);
		syncOne(local_);
	}
}


void MergeView::OnNotify(WinHwnd from, int code)
{
	if (code == SCN_UPDATEUI)
	{
		// Determine which panel sent the notification.
		MvPanel which = MvPanel::Local;
		if (from == remote_.hwnd) which = MvPanel::Remote;
		else if (from == common_.hwnd) which = MvPanel::Common;
		else if (from == local_.hwnd) which = MvPanel::Local;
		else if (from == result_.hwnd) which = MvPanel::Result;

		MvPanelState const& P = (which == MvPanel::Remote) ? remote_ :
			(which == MvPanel::Common) ? common_ :
			(which == MvPanel::Result) ? result_ : local_;

		// Auto-expand collapsed panels when the caret lands on a placeholder row.
		if (P.collapsed && (which == MvPanel::Remote || which == MvPanel::Local))
		{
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
		}

		// Sync scroll position across all visible panels (unless we are the
		// one doing the programmatic sync).
		if (!scrolling_ && mode_ >= 2)
			SyncScrolls(which);

		// Keep every strip's thumb in sync with its panel's scroll position.
		InvalidateStrips();

		// Update the change map to reflect the new visible range.
		RefreshChangeMaps();

		// Update the status bar text for the panel that sent the notification.
		MvPanelState* SP = (which == MvPanel::Remote) ? &remote_ :
			(which == MvPanel::Common) ? &common_ :
			(which == MvPanel::Result) ? &result_ : &local_;
		{
			int caretPos = int(Editor::Send(from, M::GetCurrentPos));
			int line = int(Editor::Send(from, M::LineFromPosition, caretPos)) + 1;
			int col = int(Editor::Send(from, M::GetColumn, caretPos)) + 1;
			tsPrintf(SP->statusL, "Ln %d, Col %d", line, col);
			WinRect rc;
			GetClientRect(parent_, &rc);
			WinRect statusRc = { 0, rc.bottom - 34, rc.right, rc.bottom };
			InvalidateRect(parent_, &statusRc, false);
		}
	}
}
