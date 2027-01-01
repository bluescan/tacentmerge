#include "App.h"
#include "Version.cmake.h"
#include <windows.h>
#include <Scintilla.h>
#include <Foundation/tStandard.h>
#include <System/tFile.h>

using namespace tStd;
using namespace tSystem;

namespace
{
	tArray<char16_t> ToWide(tString const& s)
	{
		int n = s.GetUTF16(nullptr);
		tArray<char16_t> buf;
		buf.ResizeTo(n);
		if (n > 0) s.GetUTF16(buf.GetElements());
		return buf;
	}

	void WideText(WinHwnd h, tString const& s)
	{
		tArray<char16_t> w = ToWide(s);
		SetWindowTextW(h, reinterpret_cast<LPCWSTR>(w.GetElements()));
	}

	int MsgBox(WinHwnd h, tString const& text, tString const& title, int flags)
	{
		tArray<char16_t> t = ToWide(text);
		tArray<char16_t> tt = ToWide(title);
		return MessageBoxW(h,
											 reinterpret_cast<LPCWSTR>(t.GetElements()),
											 reinterpret_cast<LPCWSTR>(tt.GetElements()),
											 flags);
	}

	// Cached solid brushes for panel title/status bars (returned from
	// WM_CTLCOLORSTATIC).  The toolbar buttons are BS_OWNERDRAW and paint
	// their own background, so they do not need a brush from the parent.
	HBRUSH SolidBrush(bool dark)
	{
		static HBRUSH darkBrush  = CreateSolidBrush(RGB(30,  30,  30));
		static HBRUSH lightBrush = CreateSolidBrush(RGB(240, 240, 240));
		return dark ? darkBrush : lightBrush;
	}
}

App* App::sApp = nullptr;
WinHwnd App::sHwnd = nullptr;

App::App(WinHInstance hInstance) : hInst_(hInstance) {}

App::~App()
{
	// delete nullptr is a guaranteed no-op, so no null check is needed.
	delete toolbar_;
	delete view_;
}

LRESULT CALLBACK App::WndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l)
{
	App* app = sApp;

	if (msg == WM_NCCREATE)
	{
		WinCreateStruct* cs = reinterpret_cast<WinCreateStruct*>(l);
		SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<WinLongPtr>(cs->lpCreateParams));
		return DefWindowProcW(hwnd, msg, w, l);
	}

	switch (msg)
	{
		case WM_GETMINMAXINFO:
		{
			MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(l);
			mmi->ptMinTrackSize.x = 640;
			mmi->ptMinTrackSize.y = 360;
			return 0;
		}
		case WM_SIZE:
			if (app && app->view_) app->view_->OnSize();
			return 0;

		case WM_PAINT:
		{
			PAINTSTRUCT ps {};
			HDC hdc = BeginPaint(hwnd, &ps);
			if (app && app->view_) app->view_->PaintBars(hdc);
			EndPaint(hwnd, &ps);
			return 0;
		}

		case WM_NOTIFY:
		{
			if (app && app->view_)
			{
				NMHDR* nm = reinterpret_cast<NMHDR*>(l);
				if (app->view_->OwnsWindow(nm->hwndFrom))
				{
					app->view_->OnNotify(nm->hwndFrom, nm->code);
					return 0;
				}
			}
			break;
		}

		case WM_COMMAND:
		{
			if (!app) break;
			int id = int(LOWORD(w));
			int code = int(HIWORD(w));
			if (code == BN_CLICKED)
			{
				if (id == App::IDB_AUTOMERGE)       app->DoAutoMerge();
				else if (id == App::IDB_FLIP)        app->DoFlip();
				else if (id == App::IDB_COMMIT)      app->Commit();
				else if (id == App::IDB_APPLYMERGE)  app->DoAutoMerge();
				else if (id == App::IDB_SETTINGS)    app->ShowSettings();
				else if (id == App::IDB_HELP)        app->ShowHelp();
				else if (id == App::IDB_INFO)        app->ShowAbout();
				// Navigation (NextDiff, PrevDiff, NextConflict, PrevConflict)
				// will be wired to MergeView scrolling in a future task.
				return 0;
			}
			switch (id)
			{
				case App::IDM_FILE_COMMIT: app->Commit(); return 0;
				case App::IDM_FILE_EXIT:   DestroyWindow(hwnd); return 0;
				case App::IDM_VIEW_COLLAPSE:
					if (app->view_) app->view_->CollapseAll();
					return 0;
				case App::IDM_VIEW_EXPAND:
					if (app->view_)
					{
						app->view_->ExpandPanel(MvPanel::Remote);
						app->view_->ExpandPanel(MvPanel::Local);
					}
					return 0;
				case App::IDM_VIEW_DARK:
					app->SetTheme(Theme::Dark); return 0;
				case App::IDM_VIEW_LIGHT:
					app->SetTheme(Theme::Light); return 0;
				case App::IDM_MERGE_AUTOMERGE: app->DoAutoMerge(); return 0;
				case App::IDM_MERGE_FLIP:      app->DoFlip(); return 0;
				case App::IDM_HELP_ABOUT:     app->ShowAbout(); return 0;
				case App::IDM_HELP_HELP:      app->ShowHelp(); return 0;
			}
			return 0;
		}

		case WM_DRAWITEM:
		{
			if (app && app->toolbar_)
			{
				LPDRAWITEMSTRUCT dis = reinterpret_cast<LPDRAWITEMSTRUCT>(l);
				if (app->toolbar_->OnDrawItem(dis))
					return 1;
			}
			break;
		}

		case WM_CTLCOLORSTATIC:
		{
			// Colour the per-panel title bars and status bars.
			HDC hdc = reinterpret_cast<HDC>(w);
			bool dark = (app && app->themeMode_ == Theme::Dark);
			SetBkColor(hdc, dark ? RGB(45, 45, 48) : RGB(240, 240, 240));
			SetTextColor(hdc, dark ? RGB(220, 220, 220) : RGB(30, 30, 30));
			return (LRESULT)SolidBrush(dark);
		}

		case WM_CLOSE:
			if (app && app->ConfirmUnsaved()) DestroyWindow(hwnd);
			return 0;

		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
	}

	if (app && app->view_ && app->view_->OwnsWindow(hwnd) && msg == WM_DESTROY)
		return 0;

	return DefWindowProcW(hwnd, msg, w, l);
}

bool App::Launch(AppConfig const& cfg)
{
	cfg_ = cfg;
	themeMode_ = cfg.theme;
	sApp = this;

	WNDCLASSW wc {};
	wc.lpfnWndProc = &App::WndProc;
	wc.hInstance = hInst_;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hbrBackground = (themeMode_ == Theme::Dark)
		? CreateSolidBrush(RGB(30, 30, 30))
		: reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
	wc.lpszClassName = reinterpret_cast<LPCWSTR>(L"TacMergeMain");
	RegisterClassW(&wc);

	int W = 1280, H = 800;
	WinRect work;
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
	int x = work.left + (work.right - work.left - W) / 2;
	int y = work.top + (work.bottom - work.top - H) / 2;

	hwnd_ = CreateWindowExW(
		0,
		reinterpret_cast<LPCWSTR>(L"TacMergeMain"),
		reinterpret_cast<LPCWSTR>(L"TacentMerge"),
		WS_OVERLAPPEDWINDOW,
		x, y, W, H,
		nullptr,
		nullptr,
		hInst_,
		nullptr);
	if (!hwnd_) return false;
	sHwnd = hwnd_;
	bool dark = (themeMode_ == Theme::Dark);
	Theme::ApplyTitleBar(hwnd_, dark);

	view_ = new MergeView(hwnd_, cfg_.fontName, themeMode_,
												cfg_.fileRemote, cfg_.textRemote,
												cfg_.fileCommon, cfg_.textCommon,
												cfg_.fileLocal, cfg_.textLocal,
												cfg_.mode, cfg_.resultPanel);

	BuildMenu();
	BuildButtons();
	// Now that the menu and panels exist, darken the menu bar and popup menus
	// to match the theme.
	Theme::ApplyWindowTheme(hwnd_, dark);
	initialResult_ = view_->HasResult() ? view_->ResultText() : tString();
	SetWindowTextW(hwnd_, L"TacentMerge");
	view_->SetTopMargin(44);
	view_->OnSize();
	if (view_) view_->RefreshStrips();
	if (view_) view_->RefreshChangeMaps();
	RefreshUi();

	ShowWindow(hwnd_, SW_SHOW);
	UpdateWindow(hwnd_);
	return true;
}

void App::BuildMenu()
{
	HMENU menu = CreateMenu();
	HMENU file = CreatePopupMenu();
	HMENU view = CreatePopupMenu();
	HMENU merge = CreatePopupMenu();
	HMENU help = CreatePopupMenu();

	AppendMenuW(file, MF_STRING, IDM_FILE_COMMIT, L"Commit/Resolve...");
	AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(file, MF_STRING, IDM_FILE_EXIT, L"Exit");

	AppendMenuW(view, MF_STRING, IDM_VIEW_COLLAPSE, L"Collapse panels");
	AppendMenuW(view, MF_STRING, IDM_VIEW_EXPAND, L"Expand panels");
	AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(view, MF_STRING, IDM_VIEW_DARK,  L"Dark theme");
	AppendMenuW(view, MF_STRING, IDM_VIEW_LIGHT, L"Light theme");
	CheckMenuItem(view, IDM_VIEW_DARK,  MF_BYCOMMAND | (themeMode_ == Theme::Dark  ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(view, IDM_VIEW_LIGHT, MF_BYCOMMAND | (themeMode_ == Theme::Light ? MF_CHECKED : MF_UNCHECKED));

	AppendMenuW(merge, MF_STRING, IDM_MERGE_AUTOMERGE, L"Auto-merge...");
	AppendMenuW(merge, MF_STRING, IDM_MERGE_FLIP, L"Flip middle (base/result)");

	AppendMenuW(help, MF_STRING, IDM_HELP_ABOUT, L"About...");
	AppendMenuW(help, MF_STRING, IDM_HELP_HELP, L"Help...");

	AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(file)), L"File");
	AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(view)), L"View");
	if (cfg_.mode == 3)
		AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(merge)), L"Merge");
	AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(help)), L"Help");

	SetMenu(hwnd_, menu);
}

void App::BuildButtons()
{
	// Icon-only toolbar (T20).
	toolbar_ = new Toolbar(hwnd_, hInst_, 16, 28);
	toolbar_->AddButton(IDB_NEXTDIFF,     "Next diff",     "NextDiff.svg");
	toolbar_->AddButton(IDB_PREVDIFF,     "Prev diff",     "PrevDiff.svg");
	toolbar_->AddButton(IDB_NEXTCONFLICT, "Next conflict", "NextConflict.svg");
	toolbar_->AddButton(IDB_PREVCONFLICT, "Prev conflict", "PrevConflict.svg");
	toolbar_->AddButton(IDB_APPLYMERGE,   "Apply merge",   "ApplyMerge.svg");
	toolbar_->AddButton(IDB_SETTINGS,     "Settings",      "Settings.svg");
	toolbar_->AddButton(IDB_HELP,         "Help",          "Help.svg");
	toolbar_->AddButton(IDB_INFO,         "Info",          "Info.svg");
	toolbar_->Build();

	// Theme-aware icon tint.
	tColour4b iconColor = (themeMode_ == Theme::Dark)
		? tColour4b(200, 200, 200, 255)
		: tColour4b(40,  40,  40,  255);
	toolbar_->SetIconColor(iconColor);

	// The flip button (3-way + result panel) stays as a push button for now.
	if (cfg_.mode == 3 && cfg_.resultPanel)
	{
		int x = 8, y = 40, w = 160, h = 28;
		tArray<char16_t> t = ToWide("Show result");
		btnFlip_ = CreateWindowExW(
			0,
			reinterpret_cast<LPCWSTR>(L"BUTTON"),
			reinterpret_cast<LPCWSTR>(t.GetElements()),
			WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
			x, y, w, h,
			hwnd_,
			reinterpret_cast<HMENU>(static_cast<WinIntPtr>(IDB_FLIP)),
			hInst_,
			nullptr);
	}

	RefreshUi();
}

void App::RefreshUi()
{
	if (btnFlip_) EnableWindow(btnFlip_, (cfg_.mode == 3) && cfg_.resultPanel && (view_ != nullptr));
	if (btnFlip_ && view_ && view_->CanFlip())
		WideText(btnFlip_, view_->ShowingBase() ? tString("Show result") : tString("Show base"));
}

void App::SetTheme(Theme::Mode mode)
{
	if (themeMode_ == mode) return;
	themeMode_ = mode;

	// Re-style every editor panel and repaint the diff strips.
	if (view_) view_->SetTheme(mode);

	// Update the toolbar icon tint colour.
	if (toolbar_)
	{
		tColour4b c = (mode == Theme::Dark)
			? tColour4b(200, 200, 200, 255)
			: tColour4b(40,  40,  40,  255);
		toolbar_->SetIconColor(c);
	}

	// Match the OS chrome (title bar, menu bar and panel scrollbars) to the theme.
	if (hwnd_)
	{
		Theme::ApplyWindowTheme(hwnd_, mode == Theme::Dark);
		// The window-class background brush is fixed at creation; refresh the
		// client area so it picks up the right colour.
		InvalidateRect(hwnd_, nullptr, TRUE);

		// Update the View menu checkmarks (File=0, View=1).
		HMENU menu = GetMenu(hwnd_);
		if (menu)
		{
			HMENU view = GetSubMenu(menu, 1);
			if (view)
			{
				CheckMenuItem(view, IDM_VIEW_DARK,  MF_BYCOMMAND | (mode == Theme::Dark  ? MF_CHECKED : MF_UNCHECKED));
				CheckMenuItem(view, IDM_VIEW_LIGHT, MF_BYCOMMAND | (mode == Theme::Light ? MF_CHECKED : MF_UNCHECKED));
			}
		}
	}
}

tString AppTempPathFor(tString const& target)
{
	wchar_t buf[WinMaxPath];
	buf[0] = 0;
	GetTempPathW(WinMaxPath, buf);
	tString dir(reinterpret_cast<const char16_t*>(buf));
	dir.Append(tGetFileBaseName(target));
	dir.Append(".tacentmerge.tmp");
	return dir;
}


void App::Commit()
{
	if (!view_ || !view_->HasResult()) return;

	tString text = view_->ResultText();
	tString target = (cfg_.outputResult.Length() > 0) ? cfg_.outputResult : cfg_.fileLocal;

	// The merge result lives in a temp file; committing places it at the target.
	tString tmp = AppTempPathFor(target);
	if (!tSaveFile(tmp, text))
	{
		tString m = "Could not write the temporary result file:\n";
		m.Append(tmp);
		MsgBox(hwnd_, m, "TacentMerge", MB_ICONERROR);
		return;
	}

	if (!tSaveFile(target, text))
	{
		tString m = "Could not write the result to:\n";
		m.Append(target);
		MsgBox(hwnd_, m, "TacentMerge", MB_ICONERROR);
		return;
	}

	tArray<char16_t> tw = ToWide(tmp);
	DeleteFileW(reinterpret_cast<LPCWSTR>(tw.GetElements()));

	initialResult_ = text;
	tString m = "Committed the result to:\n";
	m.Append(target);
	MsgBox(hwnd_, m, "TacentMerge", MB_ICONINFORMATION);
}

bool App::ConfirmUnsaved()
{
	if (view_ && view_->HasResult() && view_->ResultDirty(initialResult_))
	{
		int r = MsgBox(hwnd_,
									 "You have unsaved changes. Save them before closing?",
									 "TacentMerge", MB_YESNOCANCEL | MB_ICONQUESTION);
		if (r == IDCANCEL) return false;
		if (r == IDYES)
		{
			Commit();
			return !(view_->HasResult() && view_->ResultDirty(initialResult_));
		}
		return true; // Discard.
	}
	return true;
}

void App::DoAutoMerge()
{
	if (!view_ || !view_->CanAutoMerge()) return;
	int conflicts = 0;
	view_->AutoMerge(conflicts);
	if (conflicts <= 0)
	{
		MsgBox(hwnd_, "Auto-merge complete. No conflicts.", "Auto-merge", MB_ICONINFORMATION);
	}
	else
	{
		char num[24];
		sprintf_s(num, sizeof(num), "%d", conflicts);
		tString m = "Auto-merge complete with ";
		m.Append(num);
		m.Append(" conflict hunk(s). Resolve them in the middle panel, then commit.");
		MsgBox(hwnd_, m, "Auto-merge", MB_ICONINFORMATION);
	}
	RefreshUi();
}

void App::DoFlip()
{
	if (!view_ || !view_->CanFlip()) return;
	view_->Flip();
	RefreshUi();
}

void App::ShowAbout()
{
	char buf[32];
	tString t = "TacentMerge ";
	sprintf_s(buf, sizeof(buf), "%d.%d.%d", MergeVersion::Major, MergeVersion::Minor, MergeVersion::Revision);
	t.Append(buf);
	t.Append("\n\nAn open-source 2- and 3-way merge utility.\nBuilt with Tacent, Scintilla and Lexilla.");
	MsgBox(hwnd_, t, "About TacentMerge", MB_ICONINFORMATION);
}

void App::ShowHelp()
{
	tString t = "Usage:\n"
		"  tacentmerge <fileLocal>\n"
		"  tacentmerge <fileRemote> <fileLocal>\n"
		"  tacentmerge <fileRemote> <fileCommon> <fileLocal>\n"
		"\n"
		"Options:\n"
		"  -r, --resultpanel          2-way: show an editable middle result panel.\n"
		"                             3-way: the middle flips between the common base\n"
		"                             and the current (editable) merge result.\n"
		"  -o, --outputresult <file>  Write the result to <file> on commit instead of\n"
		"                             fileLocal (all inputs are left unmodified).\n"
		"  -f, --font <name>          Use an installed monospaced font (default ProggyVector).\n"
		"  -t, --theme <light|dark>   Colour theme (default dark).\n"
		"  -h, --help                 Show this help.\n"
		"\n"
		"Committing/Resolving writes the merge result to fileLocal (or the\n"
		"--outputresult file). The original inputs are never modified unless\n"
		"they are the fileLocal target.";
	MsgBox(hwnd_, t, "TacentMerge Help", MB_ICONINFORMATION);
}

void App::ShowSettings()
{
	// Stub: settings dialog not yet implemented.
	MsgBox(hwnd_, "Settings dialog not yet implemented.", "Settings", MB_ICONINFORMATION);
}

void App::Run()
{
	WinMessage msg;
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
}
