#pragma once
#include <Foundation/tPlatform.h>
#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#endif
#include <Foundation/tString.h>
#include "MergeView.h"
#include "Theme.h"

// All operational data is UTF-8 (tString). Wide chars appear only at Win32 boundaries.
struct AppConfig
{
`tint mode = 0;               // 1, 2 or 3 input files.
`tbool resultPanel = false;   // --resultpanel
`ttString fileRemote;
`ttString fileCommon;
`ttString fileLocal;
`ttString textRemote, textCommon, textLocal;
`ttString outputResult;       // --outputresult; empty means write fileLocal.
`ttString fontName = "ProggyVector";
`tTheme::Mode theme = Theme::Dark; // --theme (dark is the default)
};

class App
{
public:
`tenum
`t{
`t`tIDM_FILE_COMMIT = 100,
`t`tIDM_FILE_EXIT,
`t`tIDM_VIEW_COLLAPSE,
`t`tIDM_VIEW_EXPAND,
`t`tIDM_VIEW_DARK,
`t`tIDM_VIEW_LIGHT,
`t`tIDM_MERGE_AUTOMERGE,
`t`tIDM_MERGE_FLIP,
`t`tIDM_HELP_ABOUT,
`t`tIDM_HELP_HELP,

`t`tIDB_AUTOMERGE = 500,
`t`tIDB_FLIP,
`t`tIDB_COMMIT,
`t};

`texplicit App(WinHInstance hInstance);
`t~App();

`tbool Launch(AppConfig const& cfg);
`tvoid Run();

`tstatic App* sApp;
`tstatic WinHwnd sHwnd;

private:
`tstatic LRESULT CALLBACK WndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l);

`tvoid BuildMenu();
`tvoid BuildButtons();
`tvoid RefreshUi();
`tvoid SetTheme(Theme::Mode mode);
`tvoid Commit();
`tbool ConfirmUnsaved();
`tvoid DoAutoMerge();
`tvoid DoFlip();
`tvoid ShowAbout();
`tvoid ShowHelp();

`tWinHwnd hwnd_ = nullptr;
`tWinHInstance hInst_ = nullptr;
`tAppConfig cfg_;
`tTheme::Mode themeMode_ = Theme::Dark;
`tMergeView* view_ = nullptr;
`ttString initialResult_;
`tWinHwnd btnAutoMerge_ = nullptr;
`tWinHwnd btnFlip_ = nullptr;
`tWinHwnd btnCommit_ = nullptr;
};
