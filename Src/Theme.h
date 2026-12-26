// Theme.h - dark theme and lexer selection
#ifndef TM_THEME_H
#define TM_THEME_H

#include <windows.h>
#include <string>

namespace tacentmerge
{

// Pick a Lexilla lexer name from a file path (ASCII/UTF-8); "" = none.
std::string LexerNameForPath(std::string const& path);

// Install a lexer and apply the dark theme to a Scintilla window.
void ApplyTheme(HWND h, std::string const& lexerName);

} // namespace tacentmerge

#endif // TM_THEME_H
