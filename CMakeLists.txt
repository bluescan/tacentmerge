# Should really specify a range of tested versions.
cmake_minimum_required(VERSION 3.24)

cmake_policy(SET CMP0091 NEW)

# Set default build-type (AKA the configuration in other IDEs).
set(CMAKE_BUILD_TYPE_INIT Release)

# Setup Release and Debug build-types (only).
# No reason to set CMAKE_CONFIGURATION_TYPES if it's not a multiconfig generator
# Also no reason mess with CMAKE_BUILD_TYPE if it's a multiconfig generator.
get_property(isMultiConfig GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (isMultiConfig)
	set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
else()
	if (NOT DEFINED CMAKE_BUILD_TYPE)
		message(STATUS "Merge -- Default to Release build.")
		set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose Build Type" FORCE)
	endif()
	message(STATUS "Merge -- Build type set to: ${CMAKE_BUILD_TYPE}")
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY HELPSTRING "Choose Build Type")

	# Set the valid options for cmake-gui drop-down list. CMake tools for vscode does not (but should) respect this.
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release")
endif()

# This include specifies the project and version.
include("Src/Version.cmake.h")
project(tacentmerge VERSION "${MERGE_VERSION}" LANGUAGES C CXX)
message(STATUS "Merge -- Name ${PROJECT_NAME} Version ${PROJECT_VERSION}")
message(STATUS "Merge -- Major:${PROJECT_VERSION_MAJOR} Minor:${PROJECT_VERSION_MINOR} Revision:${PROJECT_VERSION_PATCH}")
message(STATUS "Merge -- CMAKE_SYSTEM_NAME: ${CMAKE_SYSTEM_NAME}")

# We want a better default for install prefix. It is bad form to be modifying
# system files from a cmake build of anything.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
	set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}" CACHE PATH "..." FORCE)
endif()
message(STATUS "Merge -- InstallPrefix ${CMAKE_INSTALL_PREFIX}")

include(FetchContent)

# See https://cmake.org/cmake/help/latest/guide/using-dependencies/index.html#fetchcontent-and-find-package-integration
# for how FIND_PACKAGE_ARGS allows FetchContent_MakeAvailable to try find_package() first.
FetchContent_Declare(
	tacent
	GIT_REPOSITORY https://github.com/bluescan/tacent.git
	GIT_TAG v0.8.20
	FIND_PACKAGE_ARGS NAMES tacent
)
FetchContent_MakeAvailable(tacent)

# Vendored Scintilla + Lexilla.
add_subdirectory(Contrib)

# Files needed to create executable.
add_executable(
	${PROJECT_NAME}
	Src/App.cpp
	Src/App.h
	Src/ChangeMapStrip.cpp
	Src/ChangeMapStrip.h
	Src/Diff.cpp
	Src/Diff.h
	Src/Editor.cpp
	Src/Editor.h
	Src/Merge.cpp
	Src/Merge.h
	Src/MergeView.cpp
	Src/MergeView.h
	Src/ScrollbarStrip.cpp
	Src/ScrollbarStrip.h
	Src/TacentMerge.cpp
	Src/Theme.cpp
	Src/Theme.h
	Src/Toolbar.cpp
	Src/Toolbar.h
	Src/Version.cmake.h
	Src/Version.cpp
	$<$<PLATFORM_ID:Windows>:${CMAKE_CURRENT_SOURCE_DIR}/Windows/TacentMerge.rc>
)

target_compile_definitions(
	${PROJECT_NAME}
	PRIVATE
		$<$<CONFIG:Debug>:CONFIG_DEBUG>
		$<$<CONFIG:Release>:CONFIG_RELEASE>
		$<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_DEPRECATE>

		$<$<PLATFORM_ID:Windows>:PLATFORM_WINDOWS>
		$<$<PLATFORM_ID:Linux>:PLATFORM_LINUX>

		# Enable the UTF-16 versions of the Windows APIs at OS boundaries.
		$<$<PLATFORM_ID:Windows>:UNICODE>
		$<$<PLATFORM_ID:Windows>:_UNICODE>
)

# Set compiler option flags based on specific compiler and configuration.
target_compile_options(
	${PROJECT_NAME}
	PRIVATE
		# MSVC compiler. Warning /utf-8 is needed for MSVC to support UTF-8 source files.
		$<$<CXX_COMPILER_ID:MSVC>:/utf-8 /W2 /GS /Gy /Zc:wchar_t /Gm- /Zc:inline /fp:precise /WX- /Zc:forScope /Gd /FC>

		# Clang compiler.
		$<$<CXX_COMPILER_ID:Clang>:-Wno-switch>
		$<$<CXX_COMPILER_ID:Clang>:-Wno-nontrivial-memcall>

		# GNU compiler.
		$<$<CXX_COMPILER_ID:GNU>:-Wno-unused-result>
		$<$<CXX_COMPILER_ID:GNU>:-Wno-multichar>

		# Clang and GNU.
		$<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Wno-format-security>

		$<$<AND:$<CONFIG:Debug>,$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>>:-O0>
		$<$<AND:$<CONFIG:Debug>,$<CXX_COMPILER_ID:MSVC>>:/Od>
		$<$<AND:$<CONFIG:Release>,$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>>:-O2>
		$<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:MSVC>>:/O2>
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)

if (MSVC)
	set_target_properties(
		${PROJECT_NAME}
		PROPERTIES
		# DEBUG_POSTFIX "d"									# Add a 'd' before the extension for debug builds.
		MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"	# Use multithreaded or multithreaded-debug runtime on windows.
		WIN32_EXECUTABLE TRUE
	)
	# Entry point is wmain (see TacentMerge.cpp); use the wmain CRT startup.
	target_link_options(
		${PROJECT_NAME}
		PRIVATE "/ENTRY:wmainCRTStartup"
	)
	# Debug links the debug CRT (/MTd -> LIBCMTD). Some dependencies drag in the
	# release static CRT (LIBCMT), which then fails to resolve the entry point;
	# suppress it so only the debug runtime is used. (Same as tacentview.)
	if (CMAKE_BUILD_TYPE MATCHES Debug)
		target_link_options(
			${PROJECT_NAME}
			PRIVATE "/NODEFAULTLIB:LIBCMT.lib"
		)
	endif()
endif()

# Dependencies.
target_link_libraries(
	${PROJECT_NAME}
	PRIVATE
		Foundation Math System Image
		Scintilla Lexilla

		$<$<PLATFORM_ID:Windows>:user32.lib>
		$<$<PLATFORM_ID:Windows>:gdi32.lib>
		$<$<PLATFORM_ID:Windows>:shell32.lib>
		$<$<PLATFORM_ID:Windows>:comdlg32.lib>
		$<$<PLATFORM_ID:Windows>:ole32.lib>
		$<$<PLATFORM_ID:Windows>:advapi32.lib>
		$<$<PLATFORM_ID:Windows>:dwmapi.lib>
)

# Install
set(MERGE_INSTALL_DIR "${CMAKE_BINARY_DIR}/MergeInstall")
message(STATUS "Merge -- ${PROJECT_NAME} will be installed to ${MERGE_INSTALL_DIR}")

install(
	TARGETS ${PROJECT_NAME}
	RUNTIME DESTINATION "${MERGE_INSTALL_DIR}"
)
install(DIRECTORY Assets/ DESTINATION "${MERGE_INSTALL_DIR}/Assets")

