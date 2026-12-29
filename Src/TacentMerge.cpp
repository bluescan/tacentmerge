// =============================================================================
// TacentMerge.cpp -- application entry point and command-line parsing.
//
//   tacentmerge <fileLocal>
//   tacentmerge <fileRemote> <fileLocal>
//   tacentmerge <fileRemote> <fileCommon> <fileLocal>
//
// Options:
//   -r, --resultpanel          2-way: editable middle result panel.
//                              3-way: middle flips between base and result.
//   -o, --outputresult <file>  Commit writes to <file> instead of fileLocal.
//   -f, --font <name>          Use an installed monospaced font.
//   -h, --help                 Show help.
// =============================================================================

#include <windows.h>
#include <Foundation/tStandard.h>
#include <System/tCmdLine.h>
#include <System/tFile.h>
#include <Scintilla.h>
#include "App.h"
#include "Version.cmake.h"

using namespace tStd;
using namespace tSystem;

// Registered command-line parameters and options.
namespace tCmdLine
{
`t// All positional file arguments are collected together (number 0 = "all") and
`t// then assigned by count. By convention fileLocal is always the LAST argument:
`t//   1 file : <fileLocal>
`t//   2 files: <fileRemote> <fileLocal>
`t//   3 files: <fileRemote> <fileCommon> <fileLocal>
`ttParam files(0, "files",
`t`t`t`t`t`t`t "Input file(s); fileLocal is always last. 1: fileLocal. 2: fileRemote fileLocal. "
`t`t`t`t`t`t`t "3: fileRemote fileCommon fileLocal.");
`ttOption resultPanel("Use a result panel (an editable middle).", 'r', "resultpanel", 0);
`ttOption outputResult("Commit/resolve writes the result to this file instead of fileLocal.",
`t`t`t`t`t`t`t`t`t`t`t 'o', "outputresult", 1);
`ttOption font("Use an installed monospaced font NAME (default ProggyVector).", 'f', "font", 1);
`ttOption theme("Colour theme: 'light' or 'dark' (default dark).", 't', "theme", 1);
`ttOption help("Show help and exit.", 'h', "help", 0);
}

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

`tvoid UsageBox()
`t{
`t`ttString usage;
`t`tusing namespace tCmdLine;
`t`ttStringUsage(usage,
`t`t`t`t`t`t`t`t reinterpret_cast<const char8_t*>("Tristan Grimmer"),
`t`t`t`t`t`t`t`t reinterpret_cast<const char8_t*>("An open-source 2- and 3-way merge utility."),
`t`t`t`t`t`t`t`t MergeVersion::Major, MergeVersion::Minor, MergeVersion::Revision);
`t`ttArray<char16_t> w = ToWide(usage);
`t`tMessageBoxW(nullptr, reinterpret_cast<LPCWSTR>(w.GetElements()), L"TacentMerge", MB_ICONINFORMATION);
`t}

`tvoid FailBox(tString const& msg)
`t{
`t`ttArray<char16_t> w = ToWide(msg);
`t`tMessageBoxW(nullptr, reinterpret_cast<LPCWSTR>(w.GetElements()), L"TacentMerge", MB_ICONERROR);
`t}

`tvoid LoadBundledFont()
`t{
`t`t// The default font ships in Assets/ next to the executable; register it
`t`t// for this process so Scintilla can use it by name even if it is not
`t`t// installed system-wide.
`t`ttString path = tGetProgramDir() + "Assets/ProggyVector.ttf";
`t`tif (!tFileExists(path)) return;
`t`ttArray<char16_t> w = ToWide(path);
`t`t// 0x1 == FR_PRIVATE: register the bundled font for this process only (non-persistent).
`t`tAddFontResourceExW(reinterpret_cast<LPCWSTR>(w.GetElements()), 0x00000001, nullptr);
`t}
}

int wmain(int argc, wchar_t** argv)
{
`t// wmain (see CMakeLists.txt "/ENTRY:wmainCRTStartup") is the entry point;
`t// derive the module HINSTANCE the way the CRT would pass it to WinMain.
`tHINSTANCE hInstance = (HINSTANCE)GetModuleHandleW(nullptr);
`tSetProcessDPIAware();

`tusing namespace tCmdLine;
`ttCmdLine::tParse(argc, argv);

`tif (help)
`t{
`t`tUsageBox();
`t`treturn 0;
`t}

`t// Collect the positional file arguments in command-line order, then assign
`t// them by count. fileLocal is always the LAST argument:
`t//   1 file : <fileLocal>
`t//   2 files: <fileRemote> <fileLocal>
`t//   3 files: <fileRemote> <fileCommon> <fileLocal>
`tint numFiles = 0;
`ttString first, second, third;
`tfor (tStringItem* it = files.Values.First(); it; it = it->Next())
`t{
`t`tif (numFiles == 0) first = *it;
`t`telse if (numFiles == 1) second = *it;
`t`telse if (numFiles == 2) third = *it;
`t`tnumFiles++;
`t}

`tif (numFiles == 0)
`t{
`t`tUsageBox();
`t`treturn 1;
`t}
`tif (numFiles > 3)
`t{
`t`tFailBox("Too many file arguments (expected 1, 2 or 3). fileLocal is always last: "
`t`t`t`t`t`t"<fileLocal> | <fileRemote> <fileLocal> | <fileRemote> <fileCommon> <fileLocal>.");
`t`treturn 1;
`t}

`tAppConfig cfg;
`tif (numFiles == 1)
`t{
`t`tcfg.mode = 1;
`t`tcfg.fileLocal = first;
`t}
`telse if (numFiles == 2)
`t{
`t`tcfg.mode = 2;
`t`tcfg.fileRemote = first;
`t`tcfg.fileLocal = second;
`t}
`telse
`t{
`t`tcfg.mode = 3;
`t`tcfg.fileRemote = first;
`t`tcfg.fileCommon = second;
`t`tcfg.fileLocal = third;
`t}

`tif (outputResult)
`t{
`t`tcfg.outputResult = outputResult.Arg1();
`t`tif (cfg.outputResult.Length() == 0)
`t`t{
`t`t`tFailBox("--outputresult requires a file path argument.");
`t`t`treturn 1;
`t`t}
`t}
`tif (font)
`t{
`t`tcfg.fontName = font.Arg1();
`t`tif (cfg.fontName.Length() == 0)
`t`t{
`t`t`tFailBox("--font requires a font name argument.");
`t`t`treturn 1;
`t`t}
`t}
`tif (theme)
`t{
`t`tint m = Theme::ParseMode(theme.Arg1());
`t`tif (m < 0)
`t`t{
`t`t`ttString bad = "Unknown theme: '";
`t`t`tbad.Append(theme.Arg1());
`t`t`tbad.Append("'. Use 'light' or 'dark'.");
`t`t`tFailBox(bad);
`t`t`treturn 1;
`t`t}
`t`tcfg.theme = (Theme::Mode)m;
`t}
`tcfg.resultPanel = bool(resultPanel);

`t// Validate and load inputs.
`ttString missing;
`tif (!tFileExists(cfg.fileLocal)) missing = cfg.fileLocal;
`telse if (cfg.mode >= 2 && !tFileExists(cfg.fileRemote)) missing = cfg.fileRemote;
`telse if (cfg.mode == 3 && !tFileExists(cfg.fileCommon)) missing = cfg.fileCommon;
`tif (!missing.IsEmpty())
`t{
`t`ttString m = "File not found:\n";
`t`tm.Append(missing);
`t`tFailBox(m);
`t`treturn 1;
`t}

`tif (!tLoadFile(cfg.fileLocal, cfg.textLocal))
`t{
`t`ttString m = "Could not read:\n";
`t`tm.Append(cfg.fileLocal);
`t`tFailBox(m);
`t`treturn 1;
`t}
`tif (cfg.mode >= 2 && !tLoadFile(cfg.fileRemote, cfg.textRemote))
`t{
`t`ttString m = "Could not read:\n";
`t`tm.Append(cfg.fileRemote);
`t`tFailBox(m);
`t`treturn 1;
`t}
`tif (cfg.mode == 3 && !tLoadFile(cfg.fileCommon, cfg.textCommon))
`t{
`t`ttString m = "Could not read:\n";
`t`tm.Append(cfg.fileCommon);
`t`tFailBox(m);
`t`treturn 1;
`t}

`tLoadBundledFont();
`tScintilla_RegisterClasses(hInstance);

`tint result = 0;
`t{
`t`tApp app(hInstance);
`t`tif (!app.Launch(cfg))
`t`t{
`t`t`tFailBox("Could not create the main window.");
`t`t`tresult = 1;
`t`t}
`t`telse
`t`t{
`t`t`tapp.Run();
`t`t}
`t}

`tScintilla_ReleaseResources();
`treturn result;
}
