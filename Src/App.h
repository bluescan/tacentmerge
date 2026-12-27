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
    IDM_FILE_COMMIT = 100,
    IDM_FILE_EXIT,
    IDM_VIEW_COLLAPSE,
    IDM_VIEW_EXPAND,
    IDM_VIEW_DARK,
    IDM_VIEW_LIGHT,
    IDM_MERGE_AUTOMERGE,
    IDM_MERGE_FLIP,
    IDM_HELP_ABOUT,
    IDM_HELP_HELP,

    IDB_AUTOMERGE = 500,
    IDB_FLIP,
    IDB_COMMIT,
  };

  explicit App(WinHInstance hInstance);
  ~App();

  bool Launch(AppConfig const& cfg);
  void Run();

  static App* sApp;
  static WinHwnd sHwnd;

private:
  static LRESULT CALLBACK WndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l);
  static LRESULT CALLBACK BtnProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l);

  void BuildMenu();
  void BuildButtons();
  void RefreshUi();
  void SetTheme(Theme::Mode mode);
  void Commit();
  bool ConfirmUnsaved();
  void DoAutoMerge();
  void DoFlip();
  void ShowAbout();
  void ShowHelp();

  WinHwnd hwnd_ = nullptr;
  WinHInstance hInst_ = nullptr;
  AppConfig cfg_;
  Theme::Mode themeMode_ = Theme::Dark;
  MergeView* view_ = nullptr;
  tString initialResult_;
  WinHwnd btnAutoMerge_ = nullptr;
  WinHwnd btnFlip_ = nullptr;
  WinHwnd btnCommit_ = nullptr;
};
