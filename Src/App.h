#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>
#include "MergeView.h"
#include "Theme.h"
#include "Toolbar.h"

// All operational data is UTF-8 (tString). Wide chars appear only at Win32 boundaries.
struct AppConfig
{
	int mode = 0;               // 1, 2 or 3 input files.
	bool resultPanel = false;   // --resultpanel
	tString fileRemote;
	tString fileCommon;
	tString fileLocal;
	tString textRemote, textCommon, textLocal;
	tString outputResult;       // --outputresult; empty means write fileLocal.
	tString fontName = "ProggyVector";
	Theme::Mode theme = Theme::Dark; // --theme (dark is the default)
};

class App
{
public:
	enum
	{
		IDB_FLIP = 500,

		// Toolbar icon buttons (T20).
		IDB_NEXTDIFF = 600,
		IDB_PREVDIFF,
		IDB_NEXTCONFLICT,
		IDB_PREVCONFLICT,
		IDB_APPLYMERGE,
		IDB_SETTINGS,
		IDB_HELP,
		IDB_INFO,
	};

	explicit App(WinHInstance hInstance);
	~App();

	bool Launch(AppConfig const& cfg);
	void Run();

	static App* sApp;
	static WinHwnd sHwnd;

private:
	static LRESULT CALLBACK WndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l);

	void BuildButtons();
	void RefreshUi();
	void SetTheme(Theme::Mode mode);
	void Commit();
	bool ConfirmUnsaved();
	void DoAutoMerge();
	void DoFlip();
	void ShowAbout();
	void ShowHelp();
	void ShowSettings();

	WinHwnd hwnd_ = nullptr;
	WinHInstance hInst_ = nullptr;
	AppConfig cfg_;
	Theme::Mode themeMode_ = Theme::Dark;
	MergeView* view_ = nullptr;
	tString initialResult_;
	Toolbar* toolbar_ = nullptr;
	WinHwnd btnFlip_ = nullptr;
};
