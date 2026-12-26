// App.cpp - top level window, menu, message loop
#include <windows.h>
#include <commdlg.h>
#include <dwmapi.h>
#include "App.h"
#include <Foundation/tString.h>
#include <System/tFile.h>

namespace tacentmerge
{

namespace
{
wchar_t const* const cClassName = L"TacentMergeWnd";
UINT const cIdSave = 1001;
UINT const cIdExit = 1002;
UINT const cIdL1 = 1101;
UINT const cIdL2 = 1102;
UINT const cIdL3 = 1103;
UINT const cIdL4 = 1104;
UINT const cIdExpA = 1201;
UINT const cIdExpB = 1202;
UINT const cIdColAB = 1203;
UINT const cIdAbout = 1301;
}

bool App::LoadFileText(std::wstring const& path, std::string& out, std::wstring& err)
{
	tString tpath;
	tpath.SetUTF16(reinterpret_cast<const char16_t*>(path.c_str()));
	tString dst;
	if (!tSystem::tLoadFile(tpath, dst))
	{
		err = L"Could not load file.";
		return false;
	}
	out = dst.Chr();
	return true;
}

bool App::Launch(AppConfig const& cfg, HINSTANCE hInst, int nShowCmd)
{
	hInst_ = hInst;
	cfg_ = cfg;

	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = &App::WndProc;
	wc.hInstance = hInst;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
	wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
	wc.lpszClassName = cClassName;
	if (!RegisterClassExW(&wc))
		return false;

	HWND h = CreateWindowExW(0, cClassName, L"TacentMerge",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 800,
		nullptr, nullptr, hInst, static_cast<LPVOID>(this));
	if (!h)
		return false;
	hwnd_ = h;

	int mode = (cfg_.mode >= 1) ? cfg_.mode : 1;
	if (mode > 3)
		mode = 3;
	bool const three = (mode == 3);
	int const defaultLayout = (mode == 1) ? 1 : (mode == 2) ? 2 : 3;
	int const layout = (cfg_.layout >= 1) ? cfg_.layout : defaultLayout;

	std::string textA, textBase, textB;
	std::wstring err;
	if (mode >= 1 && !cfg_.fileA.empty())
	{
		if (!LoadFileText(cfg_.fileA, textA, err))
		{
			MessageBoxW(nullptr, err.c_str(), L"TacentMerge", MB_OK | MB_ICONERROR);
			return false;
		}
	}
	if (three && !cfg_.fileBase.empty())
	{
		if (!LoadFileText(cfg_.fileBase, textBase, err))
		{
			MessageBoxW(nullptr, err.c_str(), L"TacentMerge", MB_OK | MB_ICONERROR);
			return false;
		}
	}
	if (!cfg_.fileB.empty())
	{
		if (!LoadFileText(cfg_.fileB, textB, err))
		{
			MessageBoxW(nullptr, err.c_str(), L"TacentMerge", MB_OK | MB_ICONERROR);
			return false;
		}
	}

	view_ = new MergeView(h, cfg_.fileA, textA, cfg_.fileBase, textBase,
		cfg_.fileB, textB, three);
	view_->SetLayout(layout);
	resultInitial_ = view_->ResultText();

	BuildMenu();
	SetMenu(h, menu_);
	RefreshUi();
	ShowWindow(h, (nShowCmd == 0) ? SW_SHOW : nShowCmd);
	UpdateWindow(h);
	return true;
}

int App::RunMessageLoop()
{
	MSG msg{};
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return static_cast<int>(msg.wParam);
}

void App::Shutdown()
{
	if (view_)
	{
		delete view_;
		view_ = nullptr;
	}
	if (menu_)
	{
		DestroyMenu(menu_);
		menu_ = nullptr;
	}
	PostQuitMessage(0);
}

void App::BuildMenu()
{
	HMENU file = CreatePopupMenu();
	AppendMenuW(file, MF_STRING, cIdSave, L"&Save Result As...");
	AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(file, MF_STRING, cIdExit, L"E&xit");

	HMENU view = CreatePopupMenu();
	AppendMenuW(view, MF_STRING, cIdL1, L"1 Panel (A)");
	AppendMenuW(view, MF_STRING, cIdL2, L"2 Panels (A | B)");
	AppendMenuW(view, MF_STRING, cIdL3, L"3 Panels (A | Result | B)");
	AppendMenuW(view, MF_STRING, cIdL4, L"4 Panels (A | Base | B | Result)");
	AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(view, MF_STRING, cIdExpA, L"Expand A");
	AppendMenuW(view, MF_STRING, cIdExpB, L"Expand B");
	AppendMenuW(view, MF_STRING, cIdColAB, L"Collapse A and B");

	HMENU help = CreatePopupMenu();
	AppendMenuW(help, MF_STRING, cIdAbout, L"&About TacentMerge");

	menu_ = CreateMenu();
	AppendMenuW(menu_, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"&File");
	AppendMenuW(menu_, MF_POPUP, reinterpret_cast<UINT_PTR>(view), L"&View");
	AppendMenuW(menu_, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"&Help");
}

void App::RefreshUi()
{
	if (!menu_ || !view_)
		return;
	int const layout = view_->Layout();
	for (int i = 1; i <= 4; i++)
		CheckMenuItem(menu_, cIdL1 + (i - 1), MF_UNCHECKED);
	CheckMenuItem(menu_, cIdL1 + (layout - 1), MF_CHECKED);

	bool const one = (cfg_.mode == 1);
	bool const three = view_->ThreeWay();
	EnableMenuItem(menu_, cIdL2, one ? MF_GRAYED : MF_ENABLED);
	EnableMenuItem(menu_, cIdL3, one ? MF_GRAYED : MF_ENABLED);
	EnableMenuItem(menu_, cIdL4, three ? MF_ENABLED : MF_GRAYED);
	EnableMenuItem(menu_, cIdExpA, view_->AnyCollapsed() ? MF_ENABLED : MF_GRAYED);
	EnableMenuItem(menu_, cIdExpB, view_->AnyCollapsed() ? MF_ENABLED : MF_GRAYED);
	EnableMenuItem(menu_, cIdColAB, view_->AnyCollapsed() ? MF_GRAYED : MF_ENABLED);

	DiffStats const st = view_->Stats();
	wchar_t title[1024];
	wsprintfW(title, L"TacentMerge - %d lines | + %d  - %d | %s | %s",
		st.common + st.added + st.removed, st.added, st.removed,
		view_->PathA().empty() ? L"A" : view_->PathA().c_str(),
		view_->PathB().empty() ? L"B" : view_->PathB().c_str());
	SetWindowTextW(hwnd_, title);
}

void App::SaveResultAs()
{
	wchar_t file[1024] = {};
	OPENFILENAMEW ofn{};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hwnd_;
	ofn.lpstrFilter = L"Text files (*.txt)\0*.txt\0All files\0*.*\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = ARRAYSIZE(file);
	ofn.Flags = OFN_OVERWRITEPROMPT;
	if (!GetSaveFileNameW(&ofn))
		return;

	tString tpath;
	tpath.SetUTF16(reinterpret_cast<const char16_t*>(ofn.lpstrFile));
	std::string const data = view_->ResultText();
	bool const ok = tSystem::tSaveFile(tpath,
		reinterpret_cast<const uint8*>(data.data()), static_cast<int>(data.size()));
	if (ok)
	{
		view_->SetResultPath(std::wstring(ofn.lpstrFile));
		RefreshUi();
	}
	else
	{
		MessageBoxW(hwnd_, L"Save failed.", L"TacentMerge", MB_OK | MB_ICONERROR);
	}
}

bool App::ConfirmExit()
{
	if (view_ && view_->ResultText() != resultInitial_)
	{
		int const r = MessageBoxW(hwnd_,
			L"The result panel has unsaved changes.\nExit anyway?",
			L"TacentMerge", MB_YESNO | MB_ICONQUESTION);
		if (r != IDYES)
			return false;
	}
	return true;
}

LRESULT CALLBACK App::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	App* self = nullptr;
	if (msg == WM_NCCREATE)
	{
		CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
		self = static_cast<App*>(cs->lpCreateParams);
		SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
	}
	else
	{
		self = reinterpret_cast<App*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
	}
	if (!self)
		return DefWindowProcW(hWnd, msg, wParam, lParam);

	switch (msg)
	{
	case WM_SIZE:
		if (self->view_)
			self->view_->OnSize();
		return 0;
	case WM_NOTIFY:
	{
		NMHDR* nm = reinterpret_cast<NMHDR*>(lParam);
		if (self->view_ && self->view_->OwnsWindow(nm->hwndFrom))
			self->view_->OnNotify(nm->hwndFrom, static_cast<int>(nm->code));
		return 0;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case cIdSave:
			self->SaveResultAs();
			return 0;
		case cIdExit:
			PostMessageW(hWnd, WM_CLOSE, 0, 0);
			return 0;
		case cIdL1:
		case cIdL2:
		case cIdL3:
		case cIdL4:
			if (self->view_)
			{
				self->view_->SetLayout(static_cast<int>(LOWORD(wParam) - cIdL1 + 1));
				self->RefreshUi();
			}
			return 0;
		case cIdExpA:
			if (self->view_)
			{
				self->view_->ExpandPanel(PanelKind::A);
				self->RefreshUi();
			}
			return 0;
		case cIdExpB:
			if (self->view_)
			{
				self->view_->ExpandPanel(PanelKind::B);
				self->RefreshUi();
			}
			return 0;
		case cIdColAB:
			if (self->view_)
			{
				self->view_->CollapseAll();
				self->RefreshUi();
			}
			return 0;
		case cIdAbout:
			MessageBoxW(hWnd,
				L"TacentMerge 0.1\n\n"
				L"A 1/2/3-way source merge viewer.\n"
				L"Powered by Scintilla, Lexilla and Tacent.",
				L"About TacentMerge", MB_OK | MB_ICONINFORMATION);
			return 0;
		}
		break;
	case WM_CLOSE:
		if (!self->ConfirmExit())
			return 0;
		DestroyWindow(hWnd);
		return 0;
	case WM_DESTROY:
		self->Shutdown();
		return 0;
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}


} // namespace tacentmerge
