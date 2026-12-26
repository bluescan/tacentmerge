# ==============================================================================
# Lexilla (static lexer library)
# ==============================================================================
cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Vendored tree: glob the sources so this stays in sync with the checkout.
file(GLOB TM_LEXILLA_SRC  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx")
file(GLOB TM_LEXLIB_SRC   "${CMAKE_CURRENT_SOURCE_DIR}/lexlib/*.cxx")
file(GLOB TM_LEXERS_SRC   "${CMAKE_CURRENT_SOURCE_DIR}/lexers/Lex*.cxx")
list(SORT TM_LEXILLA_SRC)
list(SORT TM_LEXLIB_SRC)
list(SORT TM_LEXERS_SRC)

add_library(Lexilla STATIC
	${TM_LEXILLA_SRC}
	${TM_LEXLIB_SRC}
	${TM_LEXERS_SRC}
)

target_include_directories(Lexilla PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/lexlib
	${CMAKE_CURRENT_SOURCE_DIR}/lexers
)

# Lexera use Scintilla's ILexer interface.
target_link_libraries(Lexilla PUBLIC Scintilla)

# Match the static runtime used by Tacent (MT_StaticRelease)
if(WIN32)
	set_target_properties(Lexilla PROPERTIES
		MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
	)
endif()

target_compile_options(Lexilla PRIVATE /W1)
