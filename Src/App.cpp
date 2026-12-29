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
`ttArray<char16_t> ToWide(tString const& s)
`t{
`t`tint n = s.GetUTF16(nullptr);
`t`ttArray<char16_t> buf;
`t`tbuf.ResizeTo(n);
`t`tif (n > 0) s.GetUTF16(buf.GetElements());
`t`treturn buf;
`t}

`tvoid WideText(WinHwnd h, tString const& s)
`t{
`t`ttArray<char16_t> w = ToWide(s);
`t`tSetWindowTextW(h, reinterpret_cast<LPCWSTR>(w.GetElements()));
`t}

`tint MsgBox(WinHwnd h, tString const& text, tString const& title, int flags)
`t{
`t`ttArray<char16_t> t = ToWide(text);
`t`ttArray<char16_t> tt = ToWide(title);
`t`treturn MessageBoxW(h,
`t`t`t`t`t`t`t`t`t`t`t reinterpret_cast<LPCWSTR>(t.GetElements()),
`t`t`t`t`t`t`t`t`t`t`t reinterpret_cast<LPCWSTR>(tt.GetElements()),
`t`t`t`t`t`t`t`t`t`t`t flags);
`t}

`t// Cached solid brushes used to paint the flat toolbar buttons. Created once
`t// per theme (and never destroyed) and returned from WM_CTLCOLORBTN, which
`t// lets a standard BS_PUSHBUTTON adopt a theme-matched face + label colour
`t// that the default light visual style would otherwise force.
`tHBRUSH ButtonBrush(bool dark)
`t{
`t`tstatic HBRUSH darkBrush  = CreateSolidBrush(RGB(30,  30,  30));
`t`tstatic HBRUSH lightBrush = CreateSolidBrush(RGB(240, 240, 240));
`t`treturn dark ? darkBrush : lightBrush;
`t}
}

App* App::sApp = nullptr;
WinHwnd App::sHwnd = nullptr;

App::App(WinHInstance hInstance) : hInst_(hInstance) {}

App::~App()
{
`t// delete nullptr is a guaranteed no-op, so no null check is needed.
`tdelete view_;
}

LRESULT CALLBACK App::WndProc(WinHwnd hwnd, UINT msg, WinWParam w, WinLParam l)
{
`tApp* app = sApp;

`tif (msg == WM_NCCREATE)
`t{
`t`tWinCreateStruct* cs = reinterpret_cast<WinCreateStruct*>(l);
`t`tSetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<WinLongPtr>(cs->lpCreateParams));
`t`treturn DefWindowProcW(hwnd, msg, w, l);
`t}

`tswitch (msg)
`t{
`t`tcase WM_GETMINMAXINFO:
`t`t{
`t`t`tMINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(l);
`t`t`tmmi->ptMinTrackSize.x = 640;
`t`t`tmmi->ptMinTrackSize.y = 360;
`t`t`treturn 0;
`t`t}
`t`tcase WM_SIZE:
`t`t`tif (app && app->view_) app->view_->OnSize();
`t`t`treturn 0;

`t`tcase WM_PAINT:
`t`t{
`t`t`t// The client area is fully covered by the editor panels, so the parent
`t`t`t// itself has nothing to paint (diff markers live on the scrollbars).
`t`t`tPAINTSTRUCT ps {};
`t`t`tBeginPaint(hwnd, &ps);
`t`t`tEndPaint(hwnd, &ps);
`t`t`treturn 0;
`t`t}

`t`tcase WM_NOTIFY:
`t`t{
`t`t`tif (app && app->view_)
`t`t`t{
`t`t`t`tNMHDR* nm = reinterpret_cast<NMHDR*>(l);
`t`t`t`tif (app->view_->OwnsWindow(nm->hwndFrom))
`t`t`t`t{
`t`t`t`t`tapp->view_->OnNotify(nm->hwndFrom, nm->code);
`t`t`t`t`treturn 0;
`t`t`t`t}
`t`t`t}
`t`t`tbreak;
`t`t}

`t`tcase WM_COMMAND:
`t`t{
`t`t`tif (!app) break;
`t`t`tint id = int(LOWORD(w));
`t`t`tint code = int(HIWORD(w));
`t`t`tif (code == BN_CLICKED)
`t`t`t{
`t`t`t`tif (id == App::IDB_AUTOMERGE) app->DoAutoMerge();
`t`t`t`telse if (id == App::IDB_FLIP) app->DoFlip();
`t`t`t`telse if (id == App::IDB_COMMIT) app->Commit();
`t`t`t`treturn 0;
`t`t`t}
`t`t`tswitch (id)
`t`t`t{
`t`t`t`tcase App::IDM_FILE_COMMIT: app->Commit(); return 0;
`t`t`t`tcase App::IDM_FILE_EXIT:   DestroyWindow(hwnd); return 0;
`t`t`t`tcase App::IDM_VIEW_COLLAPSE:
`t`t`t`t`tif (app->view_) app->view_->CollapseAll();
`t`t`t`t`treturn 0;
`t`t`t`tcase App::IDM_VIEW_EXPAND:
`t`t`t`t`tif (app->view_)
`t`t`t`t`t{
`t`t`t`t`t`tapp->view_->ExpandPanel(MvPanel::Remote);
`t`t`t`t`t`tapp->view_->ExpandPanel(MvPanel::Local);
`t`t`t`t`t}
`t`t`t`t`treturn 0;
`t`t`t`tcase App::IDM_VIEW_DARK:
`t`t`t`t`tapp->SetTheme(Theme::Dark); return 0;
`t`t`t`tcase App::IDM_VIEW_LIGHT:
`t`t`t`t`tapp->SetTheme(Theme::Light); return 0;
`t`t`t`tcase App::IDM_MERGE_AUTOMERGE: app->DoAutoMerge(); return 0;
`t`t`t`tcase App::IDM_MERGE_FLIP:      app->DoFlip(); return 0;
`t`t`t`tcase App::IDM_HELP_ABOUT:     app->ShowAbout(); return 0;
`t`t`t`tcase App::IDM_HELP_HELP:      app->ShowHelp(); return 0;
`t`t`t}
`t`t`treturn 0;
`t`t}

`t`tcase WM_CTLCOLORBTN:
`t`t{
`t`t`t// Sent by the parent (this window) before a push button is drawn.
`t`t`t// Returning a theme-matched brush + text colour recolors the button
`t`t`t// face and label so the toolbar buttons follow the current theme.
`t`t`tHDC hdc = reinterpret_cast<HDC>(w);
`t`t`tbool dark = (app && app->themeMode_ == Theme::Dark);
`t`t`tSetBkColor(hdc, dark ? RGB(30, 30, 30)  : RGB(240, 240, 240));
`t`t`tSetTextColor(hdc, dark ? RGB(220, 220, 220) : RGB(30, 30, 30));
`t`t`treturn (LRESULT)ButtonBrush(dark);
`t`t}

`t`tcase WM_CLOSE:
`t`t`tif (app && app->ConfirmUnsaved()) DestroyWindow(hwnd);
`t`t`treturn 0;

`t`tcase WM_DESTROY:
`t`t`tPostQuitMessage(0);
`t`t`treturn 0;
`t}

`tif (app && app->view_ && app->view_->OwnsWindow(hwnd) && msg == WM_DESTROY)
`t`treturn 0;

`treturn DefWindowProcW(hwnd, msg, w, l);
}

bool App::Launch(AppConfig const& cfg)
{
`tcfg_ = cfg;
`tthemeMode_ = cfg.theme;
`tsApp = this;

`tWNDCLASSW wc {};
`twc.lpfnWndProc = &App::WndProc;
`twc.hInstance = hInst_;
`twc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
`twc.hbrBackground = (themeMode_ == Theme::Dark)
`t`t? CreateSolidBrush(RGB(30, 30, 30))
`t`t: reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
`twc.lpszClassName = reinterpret_cast<LPCWSTR>(L"TacMergeMain");
`tRegisterClassW(&wc);

`tint W = 1280, H = 800;
`tWinRect work;
`tSystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
`tint x = work.left + (work.right - work.left - W) / 2;
`tint y = work.top + (work.bottom - work.top - H) / 2;

`thwnd_ = CreateWindowExW(
`t`t0,
`t`treinterpret_cast<LPCWSTR>(L"TacMergeMain"),
`t`treinterpret_cast<LPCWSTR>(L"TacentMerge"),
`t`tWS_OVERLAPPEDWINDOW,
`t`tx, y, W, H,
`t`tnullptr,
`t`tnullptr,
`t`thInst_,
`t`tnullptr);
`tif (!hwnd_) return false;
`tsHwnd = hwnd_;
`tbool dark = (themeMode_ == Theme::Dark);
`tTheme::ApplyTitleBar(hwnd_, dark);

`tview_ = new MergeView(hwnd_, cfg_.fontName, themeMode_,
`t`t`t`t`t`t`t`t`t`t`t`tcfg_.fileRemote, cfg_.textRemote,
`t`t`t`t`t`t`t`t`t`t`t`tcfg_.fileCommon, cfg_.textCommon,
`t`t`t`t`t`t`t`t`t`t`t`tcfg_.fileLocal, cfg_.textLocal,
`t`t`t`t`t`t`t`t`t`t`t`tcfg_.mode, cfg_.resultPanel);

`tBuildMenu();
`tBuildButtons();
`t// Now that the menu and panels exist, darken the menu bar and popup menus
`t// to match the theme.
`tTheme::ApplyWindowTheme(hwnd_, dark);
`tinitialResult_ = view_->HasResult() ? view_->ResultText() : tString();
`tWideText(hwnd_, view_->TitleText());
`tview_->OnSize();
`tif (view_) view_->RefreshStrips();
`tRefreshUi();

`tShowWindow(hwnd_, SW_SHOW);
`tUpdateWindow(hwnd_);
`treturn true;
}

void App::BuildMenu()
{
`tHMENU menu = CreateMenu();
`tHMENU file = CreatePopupMenu();
`tHMENU view = CreatePopupMenu();
`tHMENU merge = CreatePopupMenu();
`tHMENU help = CreatePopupMenu();

`tAppendMenuW(file, MF_STRING, IDM_FILE_COMMIT, L"Commit/Resolve...");
`tAppendMenuW(file, MF_SEPARATOR, 0, nullptr);
`tAppendMenuW(file, MF_STRING, IDM_FILE_EXIT, L"Exit");

`tAppendMenuW(view, MF_STRING, IDM_VIEW_COLLAPSE, L"Collapse panels");
`tAppendMenuW(view, MF_STRING, IDM_VIEW_EXPAND, L"Expand panels");
`tAppendMenuW(view, MF_SEPARATOR, 0, nullptr);
`tAppendMenuW(view, MF_STRING, IDM_VIEW_DARK,  L"Dark theme");
`tAppendMenuW(view, MF_STRING, IDM_VIEW_LIGHT, L"Light theme");
`tCheckMenuItem(view, IDM_VIEW_DARK,  MF_BYCOMMAND | (themeMode_ == Theme::Dark  ? MF_CHECKED : MF_UNCHECKED));
`tCheckMenuItem(view, IDM_VIEW_LIGHT, MF_BYCOMMAND | (themeMode_ == Theme::Light ? MF_CHECKED : MF_UNCHECKED));

`tAppendMenuW(merge, MF_STRING, IDM_MERGE_AUTOMERGE, L"Auto-merge...");
`tAppendMenuW(merge, MF_STRING, IDM_MERGE_FLIP, L"Flip middle (base/result)");

`tAppendMenuW(help, MF_STRING, IDM_HELP_ABOUT, L"About...");
`tAppendMenuW(help, MF_STRING, IDM_HELP_HELP, L"Help...");

`tAppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(file)), L"File");
`tAppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(view)), L"View");
`tif (cfg_.mode == 3)
`t`tAppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(merge)), L"Merge");
`tAppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(reinterpret_cast<void*>(help)), L"Help");

`tSetMenu(hwnd_, menu);
}

void App::BuildButtons()
{
`tint x = 8, y = 8, w = 160, h = 28;

`tauto MkBtn = [this, &x, &y, &w, &h](int id, tString const& label) -> WinHwnd
`t{
`t`ttArray<char16_t> t = ToWide(label);
`t`tWinHwnd b = CreateWindowExW(
`t`t`t0,
`t`t`treinterpret_cast<LPCWSTR>(L"BUTTON"),
`t`t`treinterpret_cast<LPCWSTR>(t.GetElements()),
`t`t`tWS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
`t`t`tx, y, w, h,
`t`t`thwnd_,
`t`t`treinterpret_cast<HMENU>(static_cast<WinIntPtr>(id)),
`t`t`thInst_,
`t`t`tnullptr);
`t`tx += w + 8;
`t`treturn b;
`t};

`tif (cfg_.mode == 3)
`t{
`t`tbtnAutoMerge_ = MkBtn(IDB_AUTOMERGE, "Auto-merge (3-way)");
`t`tif (cfg_.resultPanel)
`t`t`tbtnFlip_ = MkBtn(IDB_FLIP, "Show result");
`t}
`tif (view_ && view_->HasResult())
`t`tbtnCommit_ = MkBtn(IDB_COMMIT, "Commit/Resolve...");

`tRefreshUi();
}

void App::RefreshUi()
{
`tif (btnAutoMerge_) EnableWindow(btnAutoMerge_, (cfg_.mode == 3) && (view_ != nullptr));
`tif (btnFlip_) EnableWindow(btnFlip_, (cfg_.mode == 3) && cfg_.resultPanel && (view_ != nullptr));
`tif (btnCommit_) EnableWindow(btnCommit_, (view_ != nullptr) && view_->HasResult());
`tif (btnFlip_ && view_ && view_->CanFlip())
`t`tWideText(btnFlip_, view_->ShowingBase() ? tString("Show result") : tString("Show base"));
}

void App::SetTheme(Theme::Mode mode)
{
`tif (themeMode_ == mode) return;
`tthemeMode_ = mode;

`t// Re-style every editor panel and repaint the diff strips.
`tif (view_) view_->SetTheme(mode);

`t// Match the OS chrome (title bar, menu bar and panel scrollbars) to the theme.
`tif (hwnd_)
`t{
`t`tTheme::ApplyWindowTheme(hwnd_, mode == Theme::Dark);
`t`t// The window-class background brush is fixed at creation; refresh the
`t`t// client area so it picks up the right colour.
`t`tInvalidateRect(hwnd_, nullptr, TRUE);

`t`t// Update the View menu checkmarks (File=0, View=1).
`t`tHMENU menu = GetMenu(hwnd_);
`t`tif (menu)
`t`t{
`t`t`tHMENU view = GetSubMenu(menu, 1);
`t`t`tif (view)
`t`t`t{
`t`t`t`tCheckMenuItem(view, IDM_VIEW_DARK,  MF_BYCOMMAND | (mode == Theme::Dark  ? MF_CHECKED : MF_UNCHECKED));
`t`t`t`tCheckMenuItem(view, IDM_VIEW_LIGHT, MF_BYCOMMAND | (mode == Theme::Light ? MF_CHECKED : MF_UNCHECKED));
`t`t`t}
`t`t}
`t}
}

tString AppTempPathFor(tString const& target)
{
`twchar_t buf[WinMaxPath];
`tbuf[0] = 0;
`tGetTempPathW(WinMaxPath, buf);
`ttString dir(reinterpret_cast<const char16_t*>(buf));
`tdir.Append(tGetFileBaseName(target));
`tdir.Append(".tacentmerge.tmp");
`treturn dir;
}


void App::Commit()
{
`tif (!view_ || !view_->HasResult()) return;

`ttString text = view_->ResultText();
`ttString target = (cfg_.outputResult.Length() > 0) ? cfg_.outputResult : cfg_.fileLocal;

`t// The merge result lives in a temp file; committing places it at the target.
`ttString tmp = AppTempPathFor(target);
`tif (!tSaveFile(tmp, text))
`t{
`t`ttString m = "Could not write the temporary result file:\n";
`t`tm.Append(tmp);
`t`tMsgBox(hwnd_, m, "TacentMerge", MB_ICONERROR);
`t`treturn;
`t}

`tif (!tSaveFile(target, text))
`t{
`t`ttString m = "Could not write the result to:\n";
`t`tm.Append(target);
`t`tMsgBox(hwnd_, m, "TacentMerge", MB_ICONERROR);
`t`treturn;
`t}

`ttArray<char16_t> tw = ToWide(tmp);
`tDeleteFileW(reinterpret_cast<LPCWSTR>(tw.GetElements()));

`tinitialResult_ = text;
`ttString m = "Committed the result to:\n";
`tm.Append(target);
`tMsgBox(hwnd_, m, "TacentMerge", MB_ICONINFORMATION);
}

bool App::ConfirmUnsaved()
{
`tif (view_ && view_->HasResult() && view_->ResultDirty(initialResult_))
`t{
`t`tint r = MsgBox(hwnd_,
`t`t`t`t`t`t`t`t`t "You have unsaved changes. Save them before closing?",
`t`t`t`t`t`t`t`t`t "TacentMerge", MB_YESNOCANCEL | MB_ICONQUESTION);
`t`tif (r == IDCANCEL) return false;
`t`tif (r == IDYES)
`t`t{
`t`t`tCommit();
`t`t`treturn !(view_->HasResult() && view_->ResultDirty(initialResult_));
`t`t}
`t`treturn true; // Discard.
`t}
`treturn true;
}

void App::DoAutoMerge()
{
`tif (!view_ || !view_->CanAutoMerge()) return;
`tint conflicts = 0;
`tview_->AutoMerge(conflicts);
`tif (conflicts <= 0)
`t{
`t`tMsgBox(hwnd_, "Auto-merge complete. No conflicts.", "Auto-merge", MB_ICONINFORMATION);
`t}
`telse
`t{
`t`tchar num[24];
`t`tsprintf_s(num, sizeof(num), "%d", conflicts);
`t`ttString m = "Auto-merge complete with ";
`t`tm.Append(num);
`t`tm.Append(" conflict hunk(s). Resolve them in the middle panel, then commit.");
`t`tMsgBox(hwnd_, m, "Auto-merge", MB_ICONINFORMATION);
`t}
`tRefreshUi();
}

void App::DoFlip()
{
`tif (!view_ || !view_->CanFlip()) return;
`tview_->Flip();
`tRefreshUi();
}

void App::ShowAbout()
{
`tchar buf[32];
`ttString t = "TacentMerge ";
`tsprintf_s(buf, sizeof(buf), "%d.%d.%d", MergeVersion::Major, MergeVersion::Minor, MergeVersion::Revision);
`tt.Append(buf);
`tt.Append("\n\nAn open-source 2- and 3-way merge utility.\nBuilt with Tacent, Scintilla and Lexilla.");
`tMsgBox(hwnd_, t, "About TacentMerge", MB_ICONINFORMATION);
}

void App::ShowHelp()
{
`ttString t = "Usage:\n"
`t`t"  tacentmerge <fileLocal>\n"
`t`t"  tacentmerge <fileRemote> <fileLocal>\n"
`t`t"  tacentmerge <fileRemote> <fileCommon> <fileLocal>\n"
`t`t"\n"
`t`t"Options:\n"
`t`t"  -r, --resultpanel          2-way: show an editable middle result panel.\n"
`t`t"                             3-way: the middle flips between the common base\n"
`t`t"                             and the current (editable) merge result.\n"
`t`t"  -o, --outputresult <file>  Write the result to <file> on commit instead of\n"
`t`t"                             fileLocal (all inputs are left unmodified).\n"
`t`t"  -f, --font <name>          Use an installed monospaced font (default ProggyVector).\n"
`t`t"  -t, --theme <light|dark>   Colour theme (default dark).\n"
`t`t"  -h, --help                 Show this help.\n"
`t`t"\n"
`t`t"Committing/Resolving writes the merge result to fileLocal (or the\n"
`t`t"--outputresult file). The original inputs are never modified unless\n"
`t`t"they are the fileLocal target.";
`tMsgBox(hwnd_, t, "TacentMerge Help", MB_ICONINFORMATION);
}

void App::Run()
{
`tWinMessage msg;
`twhile (GetMessageW(&msg, nullptr, 0, 0) > 0)
`t{
`t`tTranslateMessage(&msg);
`t`tDispatchMessageW(&msg);
`t}
}
