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
`tWinHwnd hwnd = nullptr;
`tWinHwnd sb = nullptr;         // owner-drawn scrollbar strip (sibling of hwnd)
`ttString path;
`tbool collapsed = false;
`tbool readOnly = true;
`t// Map of source line -> display line while collapsed; -1 for placeholder rows.
`t// Identity while expanded (left empty).
`ttArray<int> srcToDisp;
`ttArray<int> dispToSrc;
`ttArray<int> hunkLine; // per source line: 1 if part of a differing hunk.
};

// The merge view: side panels (remote/local), an optional middle (common base,
// merge result or both with flip), and diff "strips" painted in the gaps.
class MergeView
{
public:
`tMergeView(WinHwnd parent, tString const& fontName, Theme::Mode theme,
`t`t`t`t`t`ttString const& remotePath, tString const& remoteText,
`t`t`t`t`t`ttString const& commonPath, tString const& commonText,
`t`t`t`t`t`ttString const& localPath, tString const& localText,
`t`t`t`t`t`tint mode, bool resultPanel);
`t~MergeView();

`tWinHwnd Parent() const { return parent_; }
`tvoid SetTheme(Theme::Mode theme);
`tTheme::Mode ThemeMode() const { return themeMode_; }
`tvoid OnSize();
`tvoid OnNotify(WinHwnd from, int code);
`tbool OwnsWindow(WinHwnd h) const;

`tint Mode() const { return mode_; }
`tbool HasResult() const;
`ttString ResultText() const;
`tvoid SetResultText(tString const& text);
`tbool ResultDirty(tString const& initial) const { return ResultText() != initial; }

`t// 3-way auto merge: combines remote and local over the common base.
`tbool CanAutoMerge() const { return mode_ == 3; }
`tint AutoMerge(int& numConflicts);

`t// 3-way + --resultpanel: the middle can show the base or the result.
`tbool CanFlip() const { return mode_ == 3 && resultPanel_; }
`tbool ShowingBase() const { return showingBase_; }
`tvoid Flip();

`tvoid ExpandPanel(MvPanel p);
`tvoid CollapsePanel(MvPanel p);
`tvoid CollapseAll();
`tbool AnyCollapsed() const;

`tDiffStats Stats() const;
`t// Recompute the per-panel diff markers and push them to the strips.
`tvoid RefreshStrips();
`t// Repaint every strip (e.g. after a panel scrolls, so thumbs stay in sync).
`tvoid InvalidateStrips();
`ttString TitleText() const;
`tMvPanelState const& Panel(MvPanel p) const;

private:
`tvoid BuildPanels();
`tvoid ApplyThemeTo(WinHwnd h, tString const& path);
`tvoid ApplyThemeToAll();
`tvoid RebuildDiff();
`tvoid ExpandPanelCore(MvPanel p);
`tint FirstVisibleSourceLine(MvPanelState const& p) const;
`tvoid SyncScrolls(MvPanel from);

`tWinHwnd parent_ = nullptr;
`ttString fontName_;
`tTheme::Mode themeMode_ = Theme::Dark;
`ttString textRemote_, textCommon_, textLocal_; // Original input texts.
`tint mode_ = 0;
`tbool resultPanel_ = false;

`tMvPanelState remote_, common_, local_, result_;
`tbool resultActive_ = false;   // true if a result window exists (or 1-way local IS the result)
`tbool showingBase_ = false;    // 3-way + resultPanel: middle shows the common base?
`ttArray<Row> rows_;            // diff rows between remote (A) and local (B)
`tbool scrolling_ = false;
};
