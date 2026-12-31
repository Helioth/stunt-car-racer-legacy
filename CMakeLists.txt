# Stunt Car Racer Legacy.  Needs a C++ compiler, SDL 2 and OpenGL

cmake_minimum_required(VERSION 3.22)
project(StuntCarRacerLegacy VERSION 1.0.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(BUILD_TESTING "Build the tests" ON)

if(MSVC)
	add_compile_options(/W4 /utf-8 /wd4100 /wd4244 /wd4267 /wd4456 /wd4457 /wd4458 /wd4459 /wd4996)
	add_compile_definitions(_USE_MATH_DEFINES NOMINMAX)
	# the redistributable of Visual C++ is not needed to play
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
	add_compile_options(-Wall -Wextra)
endif()

# Windows has no SDL of its own: the official package is fetched, always the same one
if(WIN32 AND NOT SDL2_DIR)
	include(FetchContent)
	FetchContent_Declare(SDL2_package
		URL https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-VC.zip
		URL_HASH SHA256=af347939395a58b365846aaea27391e69f9ec9d4dd650d6ac40802159b418a6e)
	FetchContent_MakeAvailable(SDL2_package)
	set(SDL2_DIR "${sdl2_package_SOURCE_DIR}/cmake")
endif()
find_package(SDL2 REQUIRED CONFIG)
# libGL.so.1 is on every desktop, the libraries which it was later divided into are not
set(OpenGL_GL_PREFERENCE LEGACY)
find_package(OpenGL REQUIRED)

# Everything but the program itself, so that the tests can use it.  The files in PORTABLE need
# nothing but the C++ library, and what Controls.h and Display.h ask for
set(PORTABLE AmigaMath AmigaScreen Bands Championship ChampionshipScreens Cockpit Damage Driving FrontEnd Game Inflate
	Keys Multiplayer Opponent Pace Perspective PixelView Race RaceClock RaceDisplay RaceView Road RoadView Screens Season
	TrackPreview TrackView Voices)
set(SYSTEM Controls Display Sound)
list(TRANSFORM PORTABLE PREPEND src/)
list(TRANSFORM PORTABLE APPEND .cpp)
list(TRANSFORM SYSTEM PREPEND src/)
list(TRANSFORM SYSTEM APPEND .cpp)
add_library(game STATIC ${PORTABLE} ${SYSTEM})
target_link_libraries(game PUBLIC SDL2::SDL2 OpenGL::GL)

add_executable(stuntcarracer WIN32 src/Main.cpp)
if(TARGET SDL2::SDL2main)
	target_link_libraries(stuntcarracer PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(stuntcarracer PRIVATE game)
target_compile_definitions(stuntcarracer PRIVATE VERSION="${PROJECT_VERSION}")
if(WIN32)
	target_sources(stuntcarracer PRIVATE packaging/stuntcarracer.rc)
endif()

# The program looks for its data beside itself
add_custom_target(data ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/data $<TARGET_FILE_DIR:stuntcarracer>/data)
if(WIN32)
	add_custom_command(TARGET stuntcarracer POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:stuntcarracer>)
endif()

if(WIN32)
	install(TARGETS stuntcarracer RUNTIME DESTINATION .)
	install(FILES $<TARGET_FILE:SDL2::SDL2> DESTINATION .)
	install(DIRECTORY data docs DESTINATION . PATTERN "releases" EXCLUDE)
	install(FILES README.md CHANGELOG.md LICENSE DESTINATION .)
else()
	install(TARGETS stuntcarracer RUNTIME DESTINATION lib/stuntcarracer)
	install(DIRECTORY data DESTINATION lib/stuntcarracer)
	install(CODE "file(MAKE_DIRECTORY \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin\")
		file(CREATE_LINK ../lib/stuntcarracer/stuntcarracer \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin/stuntcarracer\" SYMBOLIC)")
	install(FILES stuntcarracer.desktop DESTINATION share/applications)
	install(FILES data/stuntcarracer.svg DESTINATION share/icons/hicolor/scalable/apps)
	install(FILES README.md LICENSE DESTINATION share/doc/stuntcarracer)
endif()

if(BUILD_TESTING)
	enable_testing()
	add_subdirectory(tests)
endif()
