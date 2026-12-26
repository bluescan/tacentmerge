// Theme.cpp - dark theme (VS Code Dark+ like) and lexer selection
#include "Theme.h"
#include <cstring>
#include <cctype>

#include <Scintilla.h>
#include <ILexer.h>
#include <ScintillaMessages.h>
#include <Lexilla.h>

namespace tacentmerge
{

using M = Scintilla::Message;

namespace
{
sptr_t S(HWND h, unsigned msg, uptr_t w = 0, sptr_t l = 0)
{
	return static_cast<sptr_t>(::SendMessageW(h, msg, w, static_cast<LPARAM>(l)));
}
}

std::string LexerNameForPath(std::string const& path)
{
	std::string lower = path;
	for (char& c : lower)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	size_t dot = lower.find_last_of('.');
	if (dot == std::string::npos)
		return {};
	std::string ext = lower.substr(dot);
	if (ext == ".cpp" || ext == ".cc" || ext == ".cxx" || ext == ".c" ||
		ext == ".h" || ext == ".hpp" || ext == ".hh" || ext == ".hxx")
		return "cpp";
	if (ext == ".d")
		return "d";
	if (ext == ".py")
		return "python";
	if (ext == ".cs")
		return "csharp";
	if (ext == ".java")
		return "java";
	if (ext == ".js")
		return "js";
	if (ext == ".ts")
		return "ts";
	if (ext == ".sh" || ext == ".bash" || ext == ".ksh")
		return "bash";
	if (ext == ".cmake" || ext == ".cmake.in")
		return "cmake";
	if (ext == ".md")
		return "markdown";
	if (ext == ".txt" || ext == ".log")
		return "text";
	if (ext == ".json")
		return "json";
	if (ext == ".xml" || ext == ".html" || ext == ".xhtml")
		return "html";
	if (ext == ".yml" || ext == ".yaml")
		return "yaml";
	if (ext == ".props" || ext == ".cfg" || ext == ".config" || ext == ".ini" ||
		ext == ".makefile")
		return "props";
	if (ext == ".bat" || ext == ".cmd")
		return "batch";
	if (ext == ".lua")
		return "lua";
	if (ext == ".rs")
		return "rust";
	if (ext == ".go")
		return "go";
	if (ext == ".swift")
		return "swift";
	if (ext == ".php")
		return "php";
	if (ext == ".r")
		return "r";
	return {};
}

namespace
{

// Map a style name to a foreground color (VS Code Dark+ palette).
unsigned ForeForStyleName(const char* n)
{
	if (!n)
		return 0xD4D4D4;
	if (strstr(n, "Comment"))
		return 0x55996A;	// #6A9955
	if (strstr(n, "String") || strstr(n, "Verbatim") || strstr(n, "Regex") ||
		strstr(n, "Char") || strstr(n, "Literal"))
		return 0x7891CE;	// #CE9178
	if (strstr(n, "Number"))
		return 0xA8CEB5;	// #B5CEA8
	if (strstr(n, "Keyword") || !strcmp(n, "Word"))
		return 0xD69C56;	// #569CD6
	if (strstr(n, "Preprocessor") || strstr(n, "Directive"))
		return 0xC086C5;	// #C586C0
	if (!strcmp(n, "Identifier"))
		return 0xFECDC9;	// #9CDCFE
	if (strstr(n, "Error"))
		return 0x4747F4;	// #F44747
	return 0xD4D4D4;		// default text
}

} // namespace

void ApplyTheme(HWND h, std::string const& lexerName)
{
	// --- Lexer ---------------------------------------------------------------
	ILexer5* lexer = nullptr;
	if (!lexerName.empty())
		lexer = CreateLexer(lexerName.c_str());
	if (!lexer)
		lexer = CreateLexer("null");
	if (lexer)
	{
		// Apply per-style colors by name while the lexer object is still alive.
		// (This only *queries* the lexer; the colors are stored by Scintilla.)
		for (int s = 0; s < 300; s++)
		{
			const char* name = lexer->NameOfStyle(s);
			S(h, static_cast<unsigned>(M::StyleSetFore), s,
				static_cast<sptr_t>(ForeForStyleName(name)));
			S(h, static_cast<unsigned>(M::StyleSetBack), s, 0x1E1E1E);
		}

		// Transfer ownership of the lexer to Scintilla. Scintilla's SetILexer
		// stores it in a unique_ptr<ILexer5, LexerReleaser> which Release()s it
		// exactly once on destruction and never AddRef()s -- it takes ownership
		// of our single reference. We must therefore NOT Release() it here, or
		// we would drop Scintilla's only reference and leave it with a dangling
		// pointer (access violation on the first paint).
		// Note: SCI_SETILEXER always returns 0, so its return value is not a
		// success indicator -- the previous `!= 0` check was wrong and led to a
		// spurious lexer->Release().
		S(h, static_cast<unsigned>(M::SetILexer), 0,
			static_cast<sptr_t>(reinterpret_cast<uintptr_t>(static_cast<void*>(lexer))));
		lexer = nullptr;
	}

	// --- Base colors ---------------------------------------------------------
	S(h, static_cast<unsigned>(M::StyleClearAll));
	S(h, static_cast<unsigned>(M::StyleSetFont), 0,
		reinterpret_cast<sptr_t>(static_cast<const void*>("Consolas")));
	S(h, static_cast<unsigned>(M::StyleSetSize), 0, 15);
	S(h, static_cast<unsigned>(M::StyleSetFore), 0, 0xD4D4D4);
	S(h, static_cast<unsigned>(M::StyleSetBack), 0, 0x1E1E1E);

	// --- Special styles (diff highlight) --------------------------------------
	// 32 = side A changed
	S(h, static_cast<unsigned>(M::StyleSetFore), 32, 0xD4D4D4);
	S(h, static_cast<unsigned>(M::StyleSetBack), 32, 0x26394F);
	// 33 = side B changed
	S(h, static_cast<unsigned>(M::StyleSetFore), 33, 0xD4D4D4);
	S(h, static_cast<unsigned>(M::StyleSetBack), 33, 0x1F3B36);
	// 34 = placeholder (opposite side missing)
	S(h, static_cast<unsigned>(M::StyleSetFore), 34, 0x6A6A6A);
	S(h, static_cast<unsigned>(M::StyleSetBack), 34, 0x1E1E1E);
	S(h, static_cast<unsigned>(M::StyleSetItalic), 34, 1);
	// 35 = base line that differs
	S(h, static_cast<unsigned>(M::StyleSetFore), 35, 0x9A9A9A);
	S(h, static_cast<unsigned>(M::StyleSetBack), 35, 0x2A2A2A);

	// --- Editor chrome --------------------------------------------------------
	S(h, static_cast<unsigned>(M::SetCaretFore), 0xFFFFFF);
	S(h, static_cast<unsigned>(M::SetCaretLineVisible), 1);
	S(h, static_cast<unsigned>(M::SetCaretLineBack), 0x282828);
	S(h, static_cast<unsigned>(M::SetSelBack), 0x784F26);
	S(h, static_cast<unsigned>(M::SetMarginWidthN), 1, 48);
	S(h, static_cast<unsigned>(M::SetMarginBackN), 1, 0x1E1E1E);
	S(h, static_cast<unsigned>(M::SetMarginWidthN), 0, 0);
	S(h, static_cast<unsigned>(M::SetMarginWidthN), 2, 0);
	S(h, static_cast<unsigned>(M::SetMarginWidthN), 3, 0);
	S(h, static_cast<unsigned>(M::SetIndent), 0, 4);
	S(h, static_cast<unsigned>(M::SetTabWidth), 0, 4);
}

} // namespace tacentmerge
