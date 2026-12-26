// App.h - top level window, menu, message loop
#ifndef TM_APP_H
#define TM_APP_H

#include <windows.h>
#include <string>
#include <vector>
#include "MergeView.h"

namespace tacentmerge
{

struct AppConfig
{
	std::wstring fileA;
	std::wstring fileBase;
	std::wstring fileB;
	int mode = 1;	// 1, 2 or 3
	int layout = 0;	// 0 = default
};

class App
{
public:
	bool Launch(AppConfig const& cfg, HINSTANCE hInst, int nShowCmd);
	int RunMessageLoop();
	void Shutdown();

private:
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
	void BuildMenu();
	void RefreshUi();
	void SaveResultAs();
	bool ConfirmExit();
	static bool LoadFileText(std::wstring const& path, std::string& out, std::wstring& err);

	HINSTANCE hInst_ = nullptr;
	AppConfig cfg_{};
	HWND hwnd_ = nullptr;
	HMENU menu_ = nullptr;
	MergeView* view_ = nullptr;
	std::string resultInitial_;
};

} // namespace tacentmerge

#endif // TM_APP_H
