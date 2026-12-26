# ==============================================================================
# TacentMerge - top level build
# ==============================================================================
cmake_minimum_required(VERSION 3.16)
cmake_policy(SET CMP0091 NEW)

# If CMAKE_BUILD_TYPE is not supplied, set the default to Release.
set(CMAKE_BUILD_TYPE_INIT Release)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	message("Build type not specified. Set it to Release to maximize performance.")
	set(BUILD_TYPE_LIST NONE DEBUG RELEASE RelWithDebInfo MinSizeRel)
	set(CMAKE_BUILD_TYPE ${CMAKE_BUILD_TYPE_INIT} CACHE STRING "Choose the type of build." FORCE)
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS ${BUILD_TYPE_LIST})
	message("Set build type to ${CMAKE_BUILD_TYPE} since none was specified.")
endif()

# If CMAKE_CONFIGURATION_TYPES is empty (single-configuration generators such as
# Ninja or Makefiles), the user has already chosen a build type.
if(CMAKE_CONFIGURATION_TYPES)
	# multi-config generators (Visual Studio) use the default
else()
	# single-config: make sure CMAKE_BUILD_TYPE is one of the standard ones
	if(NOT CMAKE_BUILD_TYPE)
		set(CMAKE_BUILD_TYPE ${CMAKE_BUILD_TYPE_INIT})
	endif()
endif()

# Set the configuration types for multi-config generators.
if(CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_CONFIGURATION_TYPES Debug Release RelWithDebInfo MinSizeRel)
endif()

# Set the install prefix when the default was used, so that install puts
# everything under the build directory rather than C:\Program Files.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
	set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}" CACHE PATH
		"Install path_PREFIX, used for CPack." FORCE)
endif()

project(tacentmerge VERSION 0.1.0 LANGUAGES CXX)

# ------------------------------------------------------------------------------
# Tacent (Foundation / Math / System) - built from the local checkout
# ------------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
	tacent
	GIT_REPOSITORY https://github.com/bluescan/tacent.git
	GIT_TAG v0.8.20
	FIND_PACKAGE_ARGS NAMES tacent
)

# Point FetchContent at the local source tree when available so no network
# access is required (and to use the exact revision under development).
if(NOT DEFINED ENV{TACENT_DIR})
	set(ENV{TACENT_DIR} "D:/GitHub/tacent")
endif()
if(EXISTS "$ENV{TACENT_DIR}/CMakeLists.txt")
	set(FETCHCONTENT_SOURCE_DIR_TACENT "$ENV{TACENT_DIR}")
endif()

FetchContent_MakeAvailable(tacent)

# ------------------------------------------------------------------------------
# Subdirectories
# ------------------------------------------------------------------------------
add_subdirectory(Contrib)
add_subdirectory(Src)
