#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>
#include <Foundation/tArray.h>
#include "Diff.h"
#include "Theme.h"

// Which logical panel a window belongs to.
enum class MvPanel { Remote, Common, Local, Result };

struct MvPanelState
{
	WinHwnd hwnd = nullptr;
	WinHwnd sb = nullptr;         // owner-drawn scrollbar strip (sibling of hwnd)
	WinHwnd cm = nullptr;         // change-map strip (between this panel and the next)
	WinHwnd titleBar = nullptr;
	WinHwnd statusBarL = nullptr;
	WinHwnd statusBarR = nullptr;
	tString statusL;
	tString statusR;
	tString path;
	bool collapsed = false;
	bool readOnly = true;
	// Detected file properties.
	int encoding = 0;    // 0=UTF-8, 1=UTF-16, 2=UTF-32
	int lineEnding = 0;  // 0=LF, 1=CRLF, 2=CR, 3=MIX
	// Map of source line -> display line while collapsed; -1 for placeholder rows.
	// Identity while expanded (left empty).
	tArray<int> srcToDisp;
	tArray<int> dispToSrc;
	tArray<int> hunkLine; // per source line: 1 if part of a differing hunk.
};

// The merge view: side panels (remote/local), an optional middle (common base,
// merge result or both with flip), and diff "strips" painted in the gaps.
class MergeView
{
public:
	MergeView(WinHwnd parent, tString const& fontName, Theme::Mode theme,
						tString const& remotePath, tString const& remoteText,
						tString const& commonPath, tString const& commonText,
						tString const& localPath, tString const& localText,
						int mode, bool resultPanel);
	~MergeView();

	WinHwnd Parent() const { return parent_; }
	void SetTheme(Theme::Mode theme);
	void SetTopMargin(int h);
	Theme::Mode ThemeMode() const { return themeMode_; }
	void OnSize();
	void OnNotify(WinHwnd from, int code);
	bool OwnsWindow(WinHwnd h) const;

	int Mode() const { return mode_; }
	bool HasResult() const;
	tString ResultText() const;
	void SetResultText(tString const& text);
	bool ResultDirty(tString const& initial) const { return ResultText() != initial; }

	// 3-way auto merge: combines remote and local over the common base.
	bool CanAutoMerge() const { return mode_ == 3; }
	int AutoMerge(int& numConflicts);

	// 3-way + --resultpanel: the middle can show the base or the result.
	bool CanFlip() const { return mode_ == 3 && resultPanel_; }
	bool ShowingBase() const { return showingBase_; }
	void Flip();

	void ExpandPanel(MvPanel p);
	void CollapsePanel(MvPanel p);
	void CollapseAll();
	bool AnyCollapsed() const;

	DiffStats Stats() const;
	// Recompute the per-panel diff markers and push them to the strips.
	void RefreshStrips();
	// Repaint every strip (e.g. after a panel scrolls, so thumbs stay in sync).
	void InvalidateStrips();
	// Populate the change-map strips between panels from the diff rows.
	void RefreshChangeMaps();
	// Paint the title and status bars (called from parent WM_PAINT).
	void PaintBars(HDC hdc);
	tString TitleText() const;
	MvPanelState const& Panel(MvPanel p) const;
	MvPanelState* State(MvPanel p);

private:
	void BuildPanels();
	void ApplyThemeTo(WinHwnd h, tString const& path);
	void ApplyThemeToAll();
	void RebuildDiff();
	void ExpandPanelCore(MvPanel p);
	int FirstVisibleSourceLine(MvPanelState const& p) const;
	void SyncScrolls(MvPanel from);

	WinHwnd parent_ = nullptr;
	tString fontName_;
	Theme::Mode themeMode_ = Theme::Dark;
	tString textRemote_, textCommon_, textLocal_; // Original input texts.
	int topMargin_ = 0;
	int mode_ = 0;
	bool resultPanel_ = false;

	MvPanelState remote_, common_, local_, result_;
	bool resultActive_ = false;   // true if a result window exists (or 1-way local IS the result)
	bool showingBase_ = false;    // 3-way + resultPanel: middle shows the common base?
	tArray<Row> rows_;            // diff rows between remote (A) and local (B)
	tArray<Row> rowsRC_;          // 3-way: diff rows between remote (A) and common (B)
	tArray<Row> rowsCL_;          // 3-way: diff rows between common (A) and local (B)
	bool scrolling_ = false;
};
