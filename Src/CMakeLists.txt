# ==============================================================================
# TacentMerge application
# ==============================================================================
cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(TACENTMERGE_SOURCES
	App.cpp
	App.h
	Diff.cpp
	Diff.h
	Editor.cpp
	Editor.h
	MergeView.cpp
	MergeView.h
	Theme.cpp
	Theme.h
	TacentMerge.cpp
)

add_executable(tacentmerge WIN32 ${TACENTMERGE_SOURCES})

target_link_libraries(tacentmerge PRIVATE
	Scintilla
	Lexilla
	# Tacent modules (pulled in via FetchContent at the top level)
	Foundation
	Math
	System
	# Win32
	user32
	gdi32
	comdlg32
	dwmapi
)

if(WIN32)
	target_compile_definitions(tacentmerge PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

target_compile_options(tacentmerge PRIVATE /W2)

set_target_properties(tacentmerge PROPERTIES
	OUTPUT_NAME "tacentmerge"
	MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)
