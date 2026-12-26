// MergeView.cpp - A / Base / B / Result panels and the bifurcating strips
#include <windows.h>
#include <string>
#include <vector>
#include "MergeView.h"
#include "Editor.h"
#include "Theme.h"
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <ScintillaStructures.h>

namespace tacentmerge
{

namespace
{

int const kStripWidth = 24;
COLORREF const kStripBg = RGB(0x25, 0x25, 0x26);
COLORREF const kSpine = RGB(0x4A, 0x4A, 0x4A);
COLORREF const kColorA = RGB(0x4F, 0x8C, 0xCB);
COLORREF const kColorB = RGB(0x4D, 0xB6, 0xAC);
COLORREF const kColorAFaint = RGB(0x2A, 0x46, 0x66);
COLORREF const kColorBFaint = RGB(0x28, 0x5A, 0x55);

using M = Scintilla::Message;

void DrawLine(HDC hdc, int x0, int y0, int x1, int y1, COLORREF color)
{
	HPEN pen = CreatePen(PS_SOLID, 1, color);
	HPEN old = static_cast<HPEN>(SelectObject(hdc, pen));
	MoveToEx(hdc, x0, y0, nullptr);
	LineTo(hdc, x1, y1);
	SelectObject(hdc, old);
	DeleteObject(pen);
}

LRESULT CALLBACK StripProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	MvStrip* st = reinterpret_cast<MvStrip*>(GetWindowLongPtrW(hWnd, 0));
	switch (msg)
	{
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rc{};
		GetClientRect(hWnd, &rc);
		HDC mem = CreateCompatibleDC(hdc);
		int const w = rc.right > 0 ? rc.right : 1;
		int const hgt = rc.bottom > 0 ? rc.bottom : 1;
		HBITMAP bmp = CreateCompatibleBitmap(hdc, w, hgt);
		HBITMAP old = static_cast<HBITMAP>(SelectObject(mem, bmp));
		HBRUSH bg = CreateSolidBrush(kStripBg);
		FillRect(mem, &rc, bg);
		DeleteObject(bg);
		int const cx = w / 2;
		if (st && st->anchor)
		{
			int fv = static_cast<int>(Editor::Send(st->anchor,
				static_cast<unsigned>(M::GetFirstVisibleLine)));
			sptr_t const basePos = Editor::Send(st->anchor,
				static_cast<unsigned>(M::PositionFromLine), static_cast<sptr_t>(fv));
			int fvo = 0, baseO = 0;
			if (st->other)
			{
				fvo = static_cast<int>(Editor::Send(st->other,
					static_cast<unsigned>(M::GetFirstVisibleLine)));
				baseO = Editor::Send(st->other,
					static_cast<unsigned>(M::PositionFromLine), static_cast<sptr_t>(fvo));
			}
			for (MvBlock const& b : st->blocks)
			{
				int const y0 = static_cast<int>(Editor::Send(st->anchor,
					static_cast<unsigned>(M::PositionFromLine), static_cast<sptr_t>(b.l0)) - basePos);
				int const y1 = static_cast<int>(Editor::Send(st->anchor,
					static_cast<unsigned>(M::PositionFromLine), static_cast<sptr_t>(b.l1)) - basePos);
				if (y1 <= 0 || y0 >= hgt)
					continue;
				DrawLine(mem, cx, y0, cx, y1, kSpine);
				int const ym = (y0 + y1) / 2;
				if (st->leftIsSide)
				{
					COLORREF c = (b.side == 1) ? kColorA : (b.side == 2) ? kColorB : kSpine;
					DrawLine(mem, 1, ym, cx, ym, c);
				}
				else if (b.side == 1)
					DrawLine(mem, 1, ym, cx - 4, ym, kColorAFaint);
				if (st->rightIsSide && st->other)
				{
					int const oy0 = static_cast<int>(Editor::Send(st->other,
						static_cast<unsigned>(M::PositionFromLine), static_cast<sptr_t>(b.o0)) - baseO);
					int const oy1 = static_cast<int>(Editor::Send(st->other,
						static_cast<unsigned>(M::PositionFromLine), static_cast<sptr_t>(b.o1)) - baseO);
					int const om = (oy0 + oy1) / 2;
					COLORREF c = (b.side == 1) ? kColorA : (b.side == 2) ? kColorB : kSpine;
					DrawLine(mem, cx, om, w - 1, om, c);
				}
				else if (b.side == 2)
					DrawLine(mem, cx + 4, ym, w - 1, ym, kColorBFaint);
			}
		}
		BitBlt(hdc, 0, 0, w, hgt, mem, 0, 0, SRCCOPY);
		DeleteObject(bmp);
		SelectObject(mem, old);
		DeleteDC(mem);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	default:
		return DefWindowProcW(hWnd, msg, wParam, lParam);
	}
}

HWND MakePanel(HWND parent, std::string const& text, std::string const& lexer, bool readOnly)
{
	HWND h = CreateWindowExW(0, L"Scintilla", L"Scintilla",
		WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP,
		0, 0, 10, 10, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (h)
	{
		Editor::SetText(h, text);
		ApplyTheme(h, lexer);
		Editor::SetReadOnly(h, readOnly);
	}
	return h;
}

std::string FileBaseName(std::wstring const& path)
{
	size_t p = path.find_last_of(L"\\/");
	std::wstring name = (p == std::wstring::npos) ? path : path.substr(p + 1);
	if (name.empty())
		name = L"other";
	std::string out;
	for (wchar_t wc : name)
		out += (wc < 128) ? static_cast<char>(wc) : '?';
	return out;
}

std::string Placeholder(std::string const& otherName, int count)
{
	if (count <= 1)
		return std::string("... ") + otherName + " ...";
	char buf[128];
	wsprintfA(buf, "... %s (%d lines) ...", otherName.c_str(), count);
	return buf;
}

} // namespace

MergeView::MergeView(HWND parent,
	std::wstring const& pathA, std::string const& textA,
	std::wstring const& pathBase, std::string const& textBase,
	std::wstring const& pathB, std::string const& textB, bool threeWay)
	: parent_(parent), threeWay_(threeWay)
{
	a_.path = pathA;
	a_.text = textA;
	a_.fileReadOnly = (GetFileAttributesW(pathA.c_str()) & FILE_ATTRIBUTE_READONLY) != 0;
	a_.collapsed = true;
	a_.hwnd = MakePanel(parent, textA, LexerNameForPath(FileBaseName(pathA)), true);

	b_.path = pathB;
	b_.text = textB;
	b_.fileReadOnly = (GetFileAttributesW(pathB.c_str()) & FILE_ATTRIBUTE_READONLY) != 0;
	b_.collapsed = true;
	b_.hwnd = MakePanel(parent, textB, LexerNameForPath(FileBaseName(pathB)), true);

	if (threeWay_)
	{
		base_.path = pathBase;
		base_.text = textBase;
		base_.hwnd = MakePanel(parent, textBase, LexerNameForPath(FileBaseName(pathBase)), true);
	}

	// The result panel starts as a copy of the base (3-way) or B (2-way) text.
	result_.text = threeWay_ ? textBase : textB;
	result_.hwnd = MakePanel(parent, result_.text, LexerNameForPath(FileBaseName(pathA)), false);

	ComputeModel();
	RebuildSide(PanelKind::A);
	RebuildSide(PanelKind::B);
	layout_ = (threeWay_) ? 3 : 2;
	BuildLayout();
	OnSize();
}

MergeView::~MergeView()
{
	for (auto& s : strips_)
		if (s.hwnd)
			DestroyWindow(s.hwnd);
}

MergeView::PanelData& MergeView::PanelRef(PanelKind k)
{
	switch (k)
	{
	case PanelKind::A: return a_;
	case PanelKind::Base: return base_;
	case PanelKind::B: return b_;
	default: return result_;
	}
}

Side MergeView::SideOf(PanelKind k) const
{
	return (k == PanelKind::A) ? Side::A : Side::B;
}

void MergeView::ComputeModel()
{
	aLines_ = SplitLines(a_.text);
	bLines_ = SplitLines(b_.text);
	rows_ = DiffLines(a_.text, b_.text);
	stats_ = StatsOf(rows_);
}

// Re-synthesize the collapsed side: its own lines plus one placeholder line
// for every run that only exists on the other side.
void MergeView::RebuildSide(PanelKind kind)
{
	PanelData& p = (kind == PanelKind::A) ? a_ : b_;
	if (!p.hwnd || !p.collapsed)
		return;
	std::vector<std::string> const& selfLines = (kind == PanelKind::A) ? aLines_ : bLines_;
	std::string const& otherName = FileBaseName((kind == PanelKind::A) ? b_.path : a_.path);
	std::string out;
	std::vector<int> map;
	for (Row const& r : rows_)
	{
		if (r.common)
		{
			size_t s = (kind == PanelKind::A)
				? static_cast<size_t>(r.aStart)
				: static_cast<size_t>(r.bStart);
			out += selfLines[s];
			out += '\n';
			map.push_back(static_cast<int>(s));
		}
		else if (r.side == SideOf(kind))
		{
			size_t s = (r.side == Side::A)
				? static_cast<size_t>(r.aStart)
				: static_cast<size_t>(r.bStart);
			int c = (r.side == Side::A) ? r.aCount : r.bCount;
			for (int i = 0; i < c; i++)
			{
				out += selfLines[s + static_cast<size_t>(i)];
				out += '\n';
				map.push_back(static_cast<int>(s + static_cast<size_t>(i)));
			}
		}
		else
		{
			int c = (r.side == Side::A) ? r.aCount : r.bCount;
			out += Placeholder(otherName, c);
			out += '\n';
			map.push_back(-1);
		}
	}
	rebuilding_ = true;
	Editor::SetText(p.hwnd, out);
	p.dispToSrc = std::move(map);
	Editor::SetReadOnly(p.hwnd, true);
	rebuilding_ = false;
	InvalidateStrips();
}

void MergeView::ExpandPanel(PanelKind kind)
{
	PanelData& p = (kind == PanelKind::A) ? a_ : b_;
	if (!p.collapsed || !p.hwnd)
		return;
	rebuilding_ = true;
	std::string full = p.text;
	if (!full.empty() && full.back() != '\n')
		full += '\n';
	Editor::SetText(p.hwnd, full);
	p.dispToSrc.clear();
	p.collapsed = false;
	Editor::SetReadOnly(p.hwnd, p.fileReadOnly);
	rebuilding_ = false;
	InvalidateStrips();
}

void MergeView::CollapseAll()
{
	if (!a_.collapsed)
	{
		a_.collapsed = true;
		RebuildSide(PanelKind::A);
	}
	if (!b_.collapsed)
	{
		b_.collapsed = true;
		RebuildSide(PanelKind::B);
	}
}

bool MergeView::PanelCollapsed(PanelKind side) const
{
	return (side == PanelKind::A) ? a_.collapsed : b_.collapsed;
}

bool MergeView::AnyCollapsed() const
{
	return a_.collapsed || b_.collapsed;
}

bool MergeView::OwnsWindow(HWND h) const
{
	return h == a_.hwnd || h == b_.hwnd || h == base_.hwnd || h == result_.hwnd;
}

std::string MergeView::ResultText() const
{
	return result_.text;
}

void MergeView::SetResultPath(std::wstring p)
{
	result_.path = std::move(p);
}

void MergeView::OnNotify(HWND from, int code)
{
	if (code == SCN_UPDATEUI)
	{
		// Auto-expand when the caret lands on a placeholder line.
		for (PanelKind kind : { PanelKind::A, PanelKind::B })
		{
			PanelData& p = PanelRef(kind);
			if (p.hwnd != from || !p.collapsed)
				continue;
			sptr_t pos = Editor::Send(p.hwnd, static_cast<unsigned>(M::GetCurrentPos));
			int line = static_cast<int>(Editor::Send(p.hwnd,
				static_cast<unsigned>(M::LineFromPosition), pos));
			if (line >= 0 && line < static_cast<int>(p.dispToSrc.size()) &&
				p.dispToSrc[line] < 0)
			{
				ExpandPanel(kind);
				return;
			}
		}
		SyncScrolls(from);
		InvalidateStrips();
		return;
	}
	if (code == SCN_MODIFIED && !rebuilding_)
	{
		// The expanded side changed; recompute the model and rebuild the
		// collapsed side.
		if (from == a_.hwnd && !a_.collapsed)
		{
			std::string t = Editor::GetText(a_.hwnd);
			if (t != a_.text)
			{
				a_.text = std::move(t);
				ComputeModel();
				RebuildSide(PanelKind::B);
				SyncScrolls(a_.hwnd);
			}
		}
		else if (from == b_.hwnd && !b_.collapsed)
		{
			std::string t = Editor::GetText(b_.hwnd);
			if (t != b_.text)
			{
				b_.text = std::move(t);
				ComputeModel();
				RebuildSide(PanelKind::A);
				SyncScrolls(b_.hwnd);
			}
		}
	}
}

void MergeView::SyncScrolls(HWND source)
{
	// Guard against re-entrancy: setting a panel's first visible line fires
	// that panel's SCN_UPDATEUI, which would call back into us again.
	if (syncingScroll_)
		return;
	// Lockstep scroll only while both sides use the same collapsed row model.
	// In that state both panels hold *identical* display text (each is
	// synthesized from the same rows_), so display line N in A is exactly
	// display line N in B -- the diff map is the identity and the two panels'
	// first-visible lines must be equal.
	if (!a_.hwnd || !b_.hwnd || !(a_.collapsed && b_.collapsed))
		return;
	int ca = static_cast<int>(Editor::Send(a_.hwnd, static_cast<unsigned>(M::GetLineCount)));
	int cb = static_cast<int>(Editor::Send(b_.hwnd, static_cast<unsigned>(M::GetLineCount)));
	if (ca != cb)
		return;

	// `source` is the panel that scrolled (the SCN_UPDATEUI sender). Lock it
	// and align the other panel to it. If we don't know the source, default to
	// A.
	HWND follow = (source == b_.hwnd) ? b_.hwnd : a_.hwnd;
	HWND other  = (follow == a_.hwnd) ? b_.hwnd : a_.hwnd;
	if (other == follow)
		return;
	int f = static_cast<int>(Editor::Send(follow, static_cast<unsigned>(M::GetFirstVisibleLine)));
	int o = static_cast<int>(Editor::Send(other, static_cast<unsigned>(M::GetFirstVisibleLine)));
	if (f == o)
		return;
	syncingScroll_ = true;
	Editor::Send(other, static_cast<unsigned>(M::SetFirstVisibleLine), 0,
		static_cast<sptr_t>(f));
	syncingScroll_ = false;
}

void MergeView::InvalidateStrips()
{
	for (auto& s : strips_)
		if (s.hwnd)
			InvalidateRect(s.hwnd, nullptr, FALSE);
}

void MergeView::SetLayout(int panels)
{
	int p = panels;
	if (p < 1)
		p = 1;
	if (p > 4)
		p = 4;
	if (!threeWay_ && p >= 4)
		p = 3;
	if (p == layout_)
		return;
	layout_ = p;
	BuildLayout();
	OnSize();
}

void MergeView::BuildLayout()
{
	// Tear down old strips.
	for (auto& s : strips_)
		if (s.hwnd)
			DestroyWindow(s.hwnd);
	strips_.clear();

	slots_.clear();
	if (layout_ == 1)
		slots_ = { 0 };
	else if (layout_ == 2)
		slots_ = { 0, -1, 2 };
	else if (layout_ == 3)
		slots_ = { 0, -1, 3, -1, 2 };
	else
		slots_ = { 0, -1, 1, -1, 2, -1, 3 };

	auto hwndOf = [&](int idx) -> HWND
	{
		switch (idx)
		{
		case 0: return a_.hwnd;
		case 1: return base_.hwnd;
		case 2: return b_.hwnd;
		default: return result_.hwnd;
		}
	};

	// Show/hide panels for this layout.
	ShowWindow(a_.hwnd, SW_SHOWNOACTIVATE);
	for (int idx : { 1, 2, 3 })
	{
		bool vis = false;
		for (int s : slots_)
			if (s == idx)
				vis = true;
		if (idx == 1 && !threeWay_)
			vis = false;
		ShowWindow(hwndOf(idx), vis ? SW_SHOWNOACTIVATE : SW_HIDE);
	}

	// Create strip windows.
	HINSTANCE hinst = GetModuleHandleW(nullptr);
	static ATOM stripClass = 0;
	if (!stripClass)
	{
		WNDCLASSEXW wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = StripProc;
		wc.hInstance = hinst;
		wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		wc.hbrBackground = CreateSolidBrush(kStripBg);
		wc.lpszClassName = L"TacentMergeStrip";
		stripClass = RegisterClassExW(&wc);
	}
	strips_.reserve(slots_.size());
	for (size_t i = 0; i < slots_.size(); i++)
	{
		if (slots_[i] != -1)
			continue;
		int const left = slots_[i - 1];
		int const right = slots_[i + 1];
		MvStrip st;
		st.leftIsSide = (left == 0 || left == 2);
		st.rightIsSide = (right == 0 || right == 2);
		st.anchor = st.leftIsSide ? hwndOf(left) : hwndOf(right);
		st.other = st.rightIsSide ? hwndOf(right) : nullptr;
		strips_.push_back(st);
		strips_.back().hwnd = CreateWindowExW(0, L"TacentMergeStrip", L"strip",
			WS_CHILD | WS_VISIBLE, 0, 0, kStripWidth, 10, parent_,
			nullptr, hinst, nullptr);
		SetWindowLongPtrW(strips_.back().hwnd, 0,
			reinterpret_cast<LONG_PTR>(&strips_.back()));
		RecomputeStrip(strips_.back());
	}
}

void MergeView::RecomputeStrip(MvStrip& st)
{
	st.blocks.clear();
	st.blocks.reserve(rows_.size());
	int anchorSide = (st.anchor == a_.hwnd) ? 1 : (st.anchor == b_.hwnd) ? 2 : 0;
	int otherSide = (st.rightIsSide) ? (3 - anchorSide) : 0;
	int al = 0, ao = 0;
	for (Row const& r : rows_)
	{
		MvBlock b;
		b.side = r.common ? 0 : (r.side == Side::A ? 1 : 2);
		int aspan = 1;
		int ospan = (otherSide != 0) ? 1 : 0;
		if (!r.common)
		{
			int rs = (r.side == Side::A) ? 1 : 2;
			int rc = (r.side == Side::A) ? r.aCount : r.bCount;
			if (rs == anchorSide)
				aspan = rc;
			if (otherSide != 0 && rs == otherSide)
				ospan = rc;
		}
		b.l0 = al;
		b.l1 = al + aspan;
		b.o0 = ao;
		b.o1 = ao + ospan;
		st.blocks.push_back(b);
		al += aspan;
		ao += ospan;
	}
}

void MergeView::OnSize()
{
	RECT rc{};
	GetClientRect(parent_, &rc);
	int const w = rc.right;
	int const h = rc.bottom;
	if (w < 100 || h < 100)
		return;
	int visible = layout_;
	if (visible < 1)
		visible = 1;
	int totalStrips = 0;
	for (size_t i = 0; i < slots_.size(); i++)
		if (slots_[i] == -1)
			totalStrips += kStripWidth;
	int panelW = (w - totalStrips) / visible;
	if (panelW < 60)
		panelW = 60;
	int x = 0;
	int si = 0;
	for (int s : slots_)
	{
		if (s == -1)
		{
			if (si < static_cast<int>(strips_.size()) && strips_[si].hwnd)
				MoveWindow(strips_[si].hwnd, x, 0, kStripWidth, h, TRUE);
			x += kStripWidth;
			si++;
		}
		else
		{
			HWND pw = (s == 0) ? a_.hwnd : (s == 1) ? base_.hwnd
				: (s == 2) ? b_.hwnd : result_.hwnd;
			MoveWindow(pw, x, 0, panelW, h, TRUE);
			x += panelW;
		}
	}
}




} // namespace tacentmerge
