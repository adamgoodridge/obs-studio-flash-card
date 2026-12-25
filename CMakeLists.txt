cmake_minimum_required(VERSION 3.16)

project(obs-flash-card VERSION 1.0.0)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 QUIET COMPONENTS Core Network Widgets)
if(NOT Qt6_FOUND)
	find_package(Qt5 REQUIRED COMPONENTS Core Network Widgets)
	set(QT_VERSION 5)
else()
	set(QT_VERSION 6)
endif()

set(OBS_SOURCE_DIR "" CACHE PATH "OBS Studio source checkout")
set(OBS_APP_DIR "/Applications/OBS.app" CACHE PATH "OBS application bundle")
set(OBS_DEPS_DIR "" CACHE PATH "OBS prebuilt dependency directory")

set(OBS_HEADER_HINTS)
if(OBS_SOURCE_DIR)
	list(APPEND OBS_HEADER_HINTS
		"${OBS_SOURCE_DIR}/libobs"
		"${OBS_SOURCE_DIR}/frontend"
		"${OBS_SOURCE_DIR}/frontend/api"
	)
endif()
if(OBS_DEPS_DIR)
	list(APPEND OBS_HEADER_HINTS "${OBS_DEPS_DIR}/include")
endif()
find_path(OBS_MODULE_HEADER_DIR
	NAMES obs-module.h
	HINTS ${OBS_HEADER_HINTS}
	DOC "Directory containing obs-module.h"
)
find_path(OBS_FRONTEND_HEADER_DIR
	NAMES obs-frontend-api.h
	HINTS ${OBS_HEADER_HINTS}
	DOC "Directory containing obs-frontend-api.h"
)
find_path(SIMDE_INCLUDE_DIR
	NAMES simde/x86/sse2.h
	HINTS
		"${OBS_DEPS_DIR}/include"
		"$ENV{SIMDE_INCLUDE_DIR}"
		"/opt/homebrew/opt/simde/include"
		"/usr/local/opt/simde/include"
	DOC "Directory containing SIMDe headers"
)
if(NOT OBS_MODULE_HEADER_DIR OR NOT OBS_FRONTEND_HEADER_DIR)
	message(FATAL_ERROR
		"OBS Studio development headers were not found. Set OBS_SOURCE_DIR "
		"to an OBS source checkout or OBS_DEPS_DIR to a prebuilt OBS SDK "
		"containing obs-module.h and obs-frontend-api.h.")
endif()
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
	src/domain/controller-protocol.cpp
	src/domain/controller-protocol.hpp
	src/constants/app-constants.hpp
	src/constants/card-constants.hpp
	src/constants/timing-constants.hpp
	src/constants/app-name-constants.hpp
	src/constants/data-format-constants.hpp
	src/constants/colour-constants.hpp
	src/constants/button-text-constants.hpp
	src/constants/settings-constants.hpp
	src/platform/text-to-speech-posix.cpp
	src/platform/text-to-speech-windows.cpp
	src/platform/text-to-speech.hpp
	src/platform/stream-deck-server.cpp
	src/platform/stream-deck-server.hpp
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

target_include_directories(obs-flash-card PRIVATE
	"${OBS_MODULE_HEADER_DIR}"
	"${OBS_FRONTEND_HEADER_DIR}"
	"$<$<BOOL:${SIMDE_INCLUDE_DIR}>:${SIMDE_INCLUDE_DIR}>"
)

if(APPLE)
	set(OBS_FRAMEWORK_DIR "${OBS_APP_DIR}/Contents/Frameworks")
	set(OBS_FRONTEND_LIBRARY "${OBS_FRAMEWORK_DIR}/obs-frontend-api.dylib")
	set(OBS_LIBOBS_LIBRARY "${OBS_FRAMEWORK_DIR}/libobs.framework/libobs")
	set(OBS_QT_CORE_LIBRARY
		"${OBS_FRAMEWORK_DIR}/QtCore.framework/Versions/A/QtCore")
	if(NOT EXISTS "${OBS_LIBOBS_LIBRARY}" OR
	   NOT EXISTS "${OBS_FRONTEND_LIBRARY}")
		message(FATAL_ERROR
			"OBS Studio libraries were not found below OBS_APP_DIR="
			"${OBS_APP_DIR}. Set OBS_APP_DIR to a complete OBS.app bundle.")
	endif()
	add_library(obs-libobs SHARED IMPORTED)
	set_target_properties(obs-libobs PROPERTIES
		IMPORTED_LOCATION "${OBS_LIBOBS_LIBRARY}"
	)
	if(QT_VERSION EQUAL 6)
		execute_process(
			COMMAND otool -L "${OBS_QT_CORE_LIBRARY}"
			RESULT_VARIABLE OBS_QT_OTOOL_RESULT
			OUTPUT_VARIABLE OBS_QT_LINKAGE
			ERROR_QUIET
		)
		string(REGEX MATCH
			"current version ([0-9]+\\.[0-9]+\\.[0-9]+)"
			OBS_QT_VERSION_MATCH "${OBS_QT_LINKAGE}")
		set(OBS_QT_VERSION "${CMAKE_MATCH_1}")
		if(OBS_QT_OTOOL_RESULT EQUAL 0 AND OBS_QT_VERSION AND
		   NOT OBS_QT_VERSION VERSION_EQUAL Qt6Core_VERSION)
			message(FATAL_ERROR
				"Qt ${Qt6Core_VERSION} does not match OBS runtime "
				"Qt ${OBS_QT_VERSION}. Set CMAKE_PREFIX_PATH to the "
				"matching OBS Qt SDK, not a system Homebrew Qt.")
		endif()
	endif()
	foreach(QT_FRAMEWORK Core Gui Network Widgets)
		set(QT_FRAMEWORK_LIBRARY
			"${OBS_FRAMEWORK_DIR}/Qt${QT_FRAMEWORK}.framework/Versions/A/Qt${QT_FRAMEWORK}")
		if(NOT EXISTS "${QT_FRAMEWORK_LIBRARY}")
			message(FATAL_ERROR
				"OBS Qt${QT_FRAMEWORK} framework was not found below "
				"OBS_APP_DIR=${OBS_APP_DIR}.")
		endif()
		add_library("obs-qt-${QT_FRAMEWORK}" SHARED IMPORTED)
		set_target_properties("obs-qt-${QT_FRAMEWORK}" PROPERTIES
			IMPORTED_LOCATION "${QT_FRAMEWORK_LIBRARY}"
		)
	endforeach()
else()
	find_package(libobs REQUIRED)
	add_library(obs-libobs ALIAS libobs)
endif()

if(OBS_FRONTEND_LIBRARY)
	add_library(obs-frontend-api SHARED IMPORTED)
	set_target_properties(obs-frontend-api PROPERTIES
		IMPORTED_LOCATION "${OBS_FRONTEND_LIBRARY}"
	)
	target_link_libraries(obs-flash-card PRIVATE obs-frontend-api)
endif()

if(APPLE)
	if(QT_VERSION EQUAL 6)
		target_include_directories(obs-flash-card PRIVATE
			$<TARGET_PROPERTY:Qt6::Core,INTERFACE_INCLUDE_DIRECTORIES>
			$<TARGET_PROPERTY:Qt6::Network,INTERFACE_INCLUDE_DIRECTORIES>
			$<TARGET_PROPERTY:Qt6::Widgets,INTERFACE_INCLUDE_DIRECTORIES>
		)
	else()
		target_include_directories(obs-flash-card PRIVATE
			$<TARGET_PROPERTY:Qt5::Core,INTERFACE_INCLUDE_DIRECTORIES>
			$<TARGET_PROPERTY:Qt5::Network,INTERFACE_INCLUDE_DIRECTORIES>
			$<TARGET_PROPERTY:Qt5::Widgets,INTERFACE_INCLUDE_DIRECTORIES>
		)
	endif()
	target_link_libraries(obs-flash-card PRIVATE
		obs-libobs obs-qt-Core obs-qt-Gui obs-qt-Network obs-qt-Widgets)
elseif(QT_VERSION EQUAL 6)
	target_link_libraries(obs-flash-card PRIVATE
		obs-libobs Qt6::Core Qt6::Network Qt6::Widgets)
else()
	target_link_libraries(obs-flash-card PRIVATE
		obs-libobs Qt5::Core Qt5::Network Qt5::Widgets)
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
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			"${CMAKE_CURRENT_SOURCE_DIR}/locale/en-GB.ini"
			"$<TARGET_BUNDLE_CONTENT_DIR:obs-flash-card>/Resources/locale/en-GB.ini"
	)
endif()

if(BUILD_TESTING)
	add_executable(obs-flash-card-domain-tests
		tests/csv-cards-tests.cpp
		src/domain/collection-registry.cpp
		src/domain/controller-protocol.cpp
		src/domain/csv-cards.cpp
		src/platform/stream-deck-server.cpp
		src/ui/flash-card-settings-json-validator.cpp
	)
	target_include_directories(obs-flash-card-domain-tests PRIVATE
		src/domain
		src/platform
		src/ui
		src/constants
	)
	if(QT_VERSION EQUAL 6)
		target_link_libraries(obs-flash-card-domain-tests PRIVATE
			Qt6::Core Qt6::Network)
	else()
		target_link_libraries(obs-flash-card-domain-tests PRIVATE
			Qt5::Core Qt5::Network)
	endif()
	add_test(NAME obs-flash-card-domain-tests
		COMMAND obs-flash-card-domain-tests)
endif()
