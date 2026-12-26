# ==============================================================================
# Scintilla (static, Win32, Direct2D rendering surface)
# ==============================================================================
cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Vendored tree: glob the sources so this stays in sync with the checkout.
file(GLOB TM_SCINTILLA_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx")
list(SORT TM_SCINTILLA_SRC)

add_library(Scintilla STATIC
	${TM_SCINTILLA_SRC}
	win32/ListBox.cxx
	win32/PlatWin.cxx
	win32/ScintillaWin.cxx
	win32/SurfaceD2D.cxx
	win32/SurfaceGDI.cxx
	win32/HanjaDic.cxx
)

# Excluded on purpose:
#   win32/ScintillaDLL.cxx - DLL-only exports, not wanted in a static build

target_include_directories(Scintilla PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/win32
)

target_compile_definitions(Scintilla PUBLIC
	UNICODE
	_UNICODE
)

if(WIN32)
	target_compile_definitions(Scintilla PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
	# Match the static runtime used by Tacent (MT_StaticRelease)
	set_target_properties(Scintilla PROPERTIES
		MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
	)
	target_link_libraries(Scintilla PRIVATE
		gdi32
		user32
		imm32
		ole32
		uuid
		oleaut32
		advapi32
		comctl32
		d2d1
		dwrite
	)
endif()

# Keep the warning level modest: the vendored code is not warning-clean.
target_compile_options(Scintilla PRIVATE /W1)
