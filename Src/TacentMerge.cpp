// TacentMerge.cpp - application entry point
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include "App.h"
#include <Scintilla.h>

namespace
{

void ShowUsage()
{
	MessageBoxW(nullptr,
		L"TacentMerge - 1/2/3-way source merge viewer\n\n"
		L"Usage:\n"
		L"  tacentmerge <file>\n"
		L"  tacentmerge <fileA> <fileB>\n"
		L"  tacentmerge <fileA> <fileBase> <fileB>\n"
		L"  tacentmerge --layout <1|2|3|4> <files...>\n",
		L"TacentMerge", MB_OK | MB_ICONINFORMATION);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrev, PWSTR pCmdLine, int nShowCmd)
{
	(void)hPrev;
	SetProcessDPIAware();

	std::vector<std::wstring> args;
	{
		int count = 0;
		LPWSTR* argv = CommandLineToArgvW(pCmdLine, &count);
		for (int i = 1; i < count && argv; i++)
			args.push_back(argv[i]);
		if (argv)
			LocalFree(argv);
	}

	bool wantHelp = false;
	int layout = 0;
	std::vector<std::wstring> files;
	for (size_t i = 0; i < args.size(); i++)
	{
		std::wstring const a = args[i];
		if (a == L"--help" || a == L"-h" || a == L"/?")
			wantHelp = true;
		else if (a == L"--layout")
		{
			if (i + 1 < args.size())
				layout = _wtol(args[++i].c_str());
		}
		else
			files.push_back(a);
	}

	if (wantHelp)
	{
		ShowUsage();
		return 0;
	}
	if (files.empty())
	{
		ShowUsage();
		return 2;
	}
	if (files.size() > 3)
	{
		MessageBoxW(nullptr, L"Too many files. Use at most three.",
			L"TacentMerge", MB_OK | MB_ICONERROR);
		return 2;
	}
	for (auto const& f : files)
		if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES)
		{
			MessageBoxW(nullptr, (L"File not found: " + f).c_str(),
				L"TacentMerge", MB_OK | MB_ICONERROR);
			return 2;
		}

	if (!Scintilla_RegisterClasses(hInstance))
	{
		MessageBoxW(nullptr, L"Failed to register Scintilla classes.",
			L"TacentMerge", MB_OK | MB_ICONERROR);
		return 1;
	}

	tacentmerge::AppConfig cfg;
	if (files.size() == 1)
	{
		cfg.mode = 1;
		cfg.fileA = files[0];
	}
	else if (files.size() == 2)
	{
		cfg.mode = 2;
		cfg.fileA = files[0];
		cfg.fileB = files[1];
	}
	else
	{
		cfg.mode = 3;
		cfg.fileA = files[0];
		cfg.fileBase = files[1];
		cfg.fileB = files[2];
	}
	cfg.layout = layout;

	tacentmerge::App app;
	if (!app.Launch(cfg, hInstance, nShowCmd))
	{
		Scintilla_ReleaseResources();
		return 1;
	}
	int const rc = app.RunMessageLoop();
	Scintilla_ReleaseResources();
	return rc;
}
