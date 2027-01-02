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
	// All positional file arguments are collected together (number 0 = "all") and
	// then assigned by count. By convention fileLocal is always the LAST argument:
	//   1 file : <fileLocal>
	//   2 files: <fileRemote> <fileLocal>
	//   3 files: <fileRemote> <fileCommon> <fileLocal>
	tParam files(0, "files",
							 "Input file(s); fileLocal is always last. 1: fileLocal. 2: fileRemote fileLocal. "
							 "3: fileRemote fileCommon fileLocal.");
	tOption resultPanel("Use a result panel (an editable middle).", 'r', "resultpanel", 0);
	tOption outputResult("Commit/resolve writes the result to this file instead of fileLocal.",
											 'o', "outputresult", 1);
	tOption font("Use an installed monospaced font NAME (default ProggyVector).", 'f', "font", 1);
	tOption theme("Colour theme: 'light' or 'dark' (default dark).", 't', "theme", 1);
	tOption help("Show help and exit.", 'h', "help", 0);
}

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

		void UsageConsole()
	{
		printf("TacentMerge %d.%d.%d\n", MergeVersion::Major, MergeVersion::Minor, MergeVersion::Revision);
		printf("An open-source 2- and 3-way merge utility.\n\n");
		printf("Usage:\n");
		printf("  tacentmerge <fileLocal>\n");
		printf("  tacentmerge <fileRemote> <fileLocal>\n");
		printf("  tacentmerge <fileRemote> <fileCommon> <fileLocal>\n\n");
		printf("Options:\n");
		printf("  -r, --resultpanel          2-way: show an editable middle result panel.\n");
		printf("                             3-way: the middle flips between the common base\n");
		printf("                             and the current (editable) merge result.\n");
		printf("  -o, --outputresult <file>  Write the result to <file> on commit instead of\n");
		printf("                             fileLocal (all inputs are left unmodified).\n");
		printf("  -f, --font <name>          Use an installed monospaced font (default ProggyVector).\n");
		printf("  -t, --theme <light|dark>   Colour theme (default dark).\n");
		printf("  -h, --help                 Show this help.\n");
	}


	void FailBox(tString const& msg)
	{
		tString m = msg;
		m.Append("\n\nType 'tacentmerge --help' for full usage.");
		tArray<char16_t> w = ToWide(m);
		MessageBoxW(nullptr, reinterpret_cast<LPCWSTR>(w.GetElements()), L"TacentMerge", MB_ICONERROR | MB_OK);
	}

void LoadBundledFont()
	{
		// The default font ships in Assets/ next to the executable; register it
		// for this process so Scintilla can use it by name even if it is not
		// installed system-wide.
		tString path = tGetProgramDir() + "Assets/ProggyVector.ttf";
		if (!tFileExists(path)) return;
		tArray<char16_t> w = ToWide(path);
		// 0x1 == FR_PRIVATE: register the bundled font for this process only (non-persistent).
		AddFontResourceExW(reinterpret_cast<LPCWSTR>(w.GetElements()), 0x00000001, nullptr);
	}
}

int wmain(int argc, wchar_t** argv)
{
	// wmain (see CMakeLists.txt "/ENTRY:wmainCRTStartup") is the entry point;
	// derive the module HINSTANCE the way the CRT would pass it to WinMain.
	HINSTANCE hInstance = (HINSTANCE)GetModuleHandleW(nullptr);
	SetProcessDPIAware();

	using namespace tCmdLine;
	tCmdLine::tParse(argc, argv);

	if (help)
	{
		AllocConsole();
		freopen("CONOUT$", "w", stdout);
		UsageConsole();
		FreeConsole();
		return 0;
	}

	// Collect the positional file arguments in command-line order, then assign
	// them by count. fileLocal is always the LAST argument:
	//   1 file : <fileLocal>
	//   2 files: <fileRemote> <fileLocal>
	//   3 files: <fileRemote> <fileCommon> <fileLocal>
	int numFiles = 0;
	tString first, second, third;
	for (tStringItem* it = files.Values.First(); it; it = it->Next())
	{
		if (numFiles == 0) first = *it;
		else if (numFiles == 1) second = *it;
		else if (numFiles == 2) third = *it;
		numFiles++;
	}

	if (numFiles == 0)
	{
		FailBox("No input files specified.");
		return 1;
	}
	if (numFiles > 3)
	{
		FailBox("Too many file arguments (expected 1, 2 or 3). fileLocal is always last: "
						"<fileLocal> | <fileRemote> <fileLocal> | <fileRemote> <fileCommon> <fileLocal>.");
		return 1;
	}

	AppConfig cfg;
	if (numFiles == 1)
	{
		cfg.mode = 1;
		cfg.fileLocal = first;
	}
	else if (numFiles == 2)
	{
		cfg.mode = 2;
		cfg.fileRemote = first;
		cfg.fileLocal = second;
	}
	else
	{
		cfg.mode = 3;
		cfg.fileRemote = first;
		cfg.fileCommon = second;
		cfg.fileLocal = third;
	}

	if (outputResult)
	{
		cfg.outputResult = outputResult.Arg1();
		if (cfg.outputResult.Length() == 0)
		{
			FailBox("--outputresult requires a file path argument.");
			return 1;
		}
	}
	if (font)
	{
		cfg.fontName = font.Arg1();
		if (cfg.fontName.Length() == 0)
		{
			FailBox("--font requires a font name argument.");
			return 1;
		}
	}
	if (theme)
	{
		int m = Theme::ParseMode(theme.Arg1());
		if (m < 0)
		{
			tString bad = "Unknown theme: '";
			bad.Append(theme.Arg1());
			bad.Append("'. Use 'light' or 'dark'.");
			FailBox(bad);
			return 1;
		}
		cfg.theme = (Theme::Mode)m;
	}
	cfg.resultPanel = bool(resultPanel);

	// Validate and load inputs.
	tString missing;
	if (!tFileExists(cfg.fileLocal)) missing = cfg.fileLocal;
	else if (cfg.mode >= 2 && !tFileExists(cfg.fileRemote)) missing = cfg.fileRemote;
	else if (cfg.mode == 3 && !tFileExists(cfg.fileCommon)) missing = cfg.fileCommon;
	if (!missing.IsEmpty())
	{
		tString m = "File not found:\n";
		m.Append(missing);
		FailBox(m);
		return 1;
	}

	if (!tLoadFile(cfg.fileLocal, cfg.textLocal))
	{
		tString m = "Could not read:\n";
		m.Append(cfg.fileLocal);
		FailBox(m);
		return 1;
	}
	if (cfg.mode >= 2 && !tLoadFile(cfg.fileRemote, cfg.textRemote))
	{
		tString m = "Could not read:\n";
		m.Append(cfg.fileRemote);
		FailBox(m);
		return 1;
	}
	if (cfg.mode == 3 && !tLoadFile(cfg.fileCommon, cfg.textCommon))
	{
		tString m = "Could not read:\n";
		m.Append(cfg.fileCommon);
		FailBox(m);
		return 1;
	}

	LoadBundledFont();
	Scintilla_RegisterClasses(hInstance);

	int result = 0;
	{
		App app(hInstance);
		if (!app.Launch(cfg))
		{
			FailBox("Could not create the main window.");
			result = 1;
		}
		else
		{
			app.Run();
		}
	}

	Scintilla_ReleaseResources();
	return result;
}
