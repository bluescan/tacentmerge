// MergeView.h - the merge content: A / Base / B / Result panels + bifurcating strips
#ifndef TM_MERGEVIEW_H
#define TM_MERGEVIEW_H

#include <windows.h>
#include <string>
#include <vector>
#include "Diff.h"

namespace tacentmerge
{

enum class PanelKind { A, Base, B, Result };

// One model row's span in the strip (line coordinates of two editors).
struct MvBlock
{
	int l0 = 0, l1 = 0;		// span in the anchor editor (lines)
	int o0 = 0, o1 = 0;		// span in the other editor (valid if other is set)
	int side = 0;			// 0 common, 1 A, 2 B
};

// One bifurcating strip between two panels.
struct MvStrip
{
	HWND hwnd = nullptr;
	HWND anchor = nullptr;		// editor whose line coordinates the strip uses
	HWND other = nullptr;		// right-hand A/B editor, if any
	bool leftIsSide = false;	// left neighbour is an A/B panel
	bool rightIsSide = false;	// right neighbour is an A/B panel
	std::vector<MvBlock> blocks;
};

class MergeView
{
public:
	MergeView(HWND parent,
		std::wstring const& pathA, std::string const& textA,
		std::wstring const& pathBase, std::string const& textBase,
		std::wstring const& pathB, std::string const& textB,
		bool threeWay);
	~MergeView();

	void SetLayout(int panels);
	int Layout() const { return layout_; }
	void OnSize();
	void OnNotify(HWND from, int code);
	void ExpandPanel(PanelKind side);
	void CollapseAll();
	bool PanelCollapsed(PanelKind side) const;
	bool AnyCollapsed() const;
	bool OwnsWindow(HWND h) const;
	std::string ResultText() const;
	void SetResultPath(std::wstring p);
	std::wstring ResultPath() const { return result_.path; }
	std::wstring PathA() const { return a_.path; }
	std::wstring PathB() const { return b_.path; }
	std::wstring PathBase() const { return base_.path; }
	DiffStats Stats() const { return stats_; }
	bool ThreeWay() const { return threeWay_; }

private:
	struct PanelData
	{
		HWND hwnd = nullptr;
		std::wstring path;
		std::string text;
		bool fileReadOnly = false;
		bool collapsed = false;
		std::vector<int> dispToSrc;
	};

	void BuildLayout();
	void RecomputeStrip(MvStrip& st);
	void ComputeModel();
	void RebuildSide(PanelKind side);
	void SyncScrolls(HWND source = nullptr);
	void InvalidateStrips();
	PanelData& PanelRef(PanelKind k);
	Side SideOf(PanelKind k) const;

	HWND parent_ = nullptr;
	bool threeWay_ = false;
	int layout_ = 2;
	std::vector<int> slots_;		// -1 = strip, else panel index 0=A 1=Base 2=B 3=Result
	PanelData a_, base_, b_, result_;
	std::vector<Row> rows_;
	DiffStats stats_{};
	std::vector<std::string> aLines_, bLines_;
	std::vector<MvStrip> strips_;
	bool rebuilding_ = false;
	bool syncingScroll_ = false;    // re-entry guard: we are setting a panel scroll
};

} // namespace tacentmerge

#endif // TM_MERGEVIEW_H
