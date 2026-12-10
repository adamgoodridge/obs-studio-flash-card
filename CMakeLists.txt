cmake_minimum_required(VERSION 3.16)

project(obs-flash-card VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 QUIET COMPONENTS Core Widgets)
if(NOT Qt6_FOUND)
	find_package(Qt5 REQUIRED COMPONENTS Core Widgets)
	set(QT_VERSION 5)
else()
	set(QT_VERSION 6)
endif()

set(OBS_SOURCE_DIR "" CACHE PATH "OBS Studio source checkout")
set(OBS_APP_DIR "/Applications/OBS.app" CACHE PATH "OBS application bundle")
set(OBS_DEPS_DIR "" CACHE PATH "OBS prebuilt dependency directory")
set(OBS_GENERATED_INCLUDE_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${OBS_GENERATED_INCLUDE_DIR}")
file(WRITE "${OBS_GENERATED_INCLUDE_DIR}/obsconfig.h"
"#pragma once\n"
"#define OBS_DATA_PATH \"data\"\n"
"#define OBS_PLUGIN_PATH \"obs-plugins\"\n"
"#define OBS_PLUGIN_DESTINATION \"obs-plugins\"\n"
"#define OBS_RELEASE_CANDIDATE 0\n"
"#define OBS_BETA 0\n"
)

add_library(obs-flash-card MODULE
	src/app/plugin-main.cpp
	src/ui/flash-card-dock.cpp
	src/ui/flash-card-dock.hpp
	src/ui/flash-card-ui.cpp
	src/ui/flash-card-signals.cpp
	src/ui/flash-card-settings.cpp
	src/ui/flash-card-settings.hpp
	src/ui/flash-card-settings-controls.cpp
	src/ui/flash-card-settings-layout.cpp
	src/ui/flash-card-settings-json.cpp
	src/ui/flash-card-settings-json-validator.cpp
	src/ui/flash-card-settings-json-validator.hpp
	src/ui/push-button-builder.hpp
	src/ui/card-icon-window.cpp
	src/ui/card-icon-window.hpp
	src/ui/flash-card-content.cpp
	src/ui/flash-card-csv.cpp
	src/obs/card-source.cpp
	src/obs/card-source.hpp
	src/obs/card-image.cpp
	src/obs/card-image.hpp
	src/obs/card-text.cpp
	src/obs/card-text.hpp
	src/domain/csv-cards.cpp
	src/domain/csv-cards.hpp
	src/domain/collection-registry.cpp
	src/domain/collection-registry.hpp
	src/domain/preset-colours.cpp
	src/domain/preset-colours.hpp
	src/constants/app-constants.hpp
	src/constants/card-constants.hpp
	src/constants/timing-constants.hpp
	src/constants/app-name-constants.hpp
	src/constants/data-format-constants.hpp
	src/constants/colour-constants.hpp
	src/constants/button-text-constants.hpp
	src/platform/text-to-speech-posix.cpp
	src/platform/text-to-speech-windows.cpp
	src/platform/text-to-speech.hpp
)

target_include_directories(obs-flash-card PRIVATE
	src/app
	src/ui
	src/domain
	src/constants
	src/obs
	src/platform
)
target_include_directories(obs-flash-card PRIVATE "${OBS_GENERATED_INCLUDE_DIR}")
target_compile_definitions(obs-flash-card PRIVATE
	"$<$<AND:$<BOOL:${Qt6_FOUND}>,$<NOT:$<CONFIG:Release>>>:QT_DEBUG>"
)

if(OBS_SOURCE_DIR)
	target_include_directories(obs-flash-card PRIVATE
		"${OBS_SOURCE_DIR}/libobs"
		"${OBS_SOURCE_DIR}/frontend"
		"${OBS_SOURCE_DIR}/frontend/api"
	)
endif()
if(OBS_DEPS_DIR)
	target_include_directories(obs-flash-card PRIVATE
		"${OBS_DEPS_DIR}/include"
	)
endif()

if(APPLE)
	set(OBS_FRAMEWORK_DIR "${OBS_APP_DIR}/Contents/Frameworks")
	set(OBS_FRONTEND_LIBRARY "${OBS_FRAMEWORK_DIR}/obs-frontend-api.dylib")
	add_library(obs-libobs SHARED IMPORTED)
	set_target_properties(obs-libobs PROPERTIES
		IMPORTED_LOCATION "${OBS_FRAMEWORK_DIR}/libobs.framework/libobs"
	)
else()
	find_package(libobs REQUIRED)
	add_library(obs-libobs ALIAS libobs)
endif()

if(OBS_FRONTEND_LIBRARY AND EXISTS "${OBS_FRONTEND_LIBRARY}")
	add_library(obs-frontend-api SHARED IMPORTED)
	set_target_properties(obs-frontend-api PROPERTIES
		IMPORTED_LOCATION "${OBS_FRONTEND_LIBRARY}"
	)
	target_link_libraries(obs-flash-card PRIVATE obs-frontend-api)
endif()

if(QT_VERSION EQUAL 6)
	target_link_libraries(obs-flash-card PRIVATE obs-libobs Qt6::Core Qt6::Widgets)
else()
	target_link_libraries(obs-flash-card PRIVATE obs-libobs Qt5::Core Qt5::Widgets)
endif()

set_target_properties(obs-flash-card PROPERTIES
	OUTPUT_NAME "obs-flash-card"
	PREFIX ""
)

if(APPLE)
	set_target_properties(obs-flash-card PROPERTIES
		BUNDLE TRUE
		MACOSX_BUNDLE_BUNDLE_NAME "obs-flash-card"
		BUNDLE_EXTENSION "plugin"
	)
	add_custom_command(TARGET obs-flash-card POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory
			"$<TARGET_BUNDLE_CONTENT_DIR:obs-flash-card>/Resources/locale"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			"${CMAKE_CURRENT_SOURCE_DIR}/locale/en-US.ini"
			"$<TARGET_BUNDLE_CONTENT_DIR:obs-flash-card>/Resources/locale/en-US.ini"
	)
endif()
