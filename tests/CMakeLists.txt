# arithmetic: the tables, the speed bar.  controls, keys, sounds, season, championship: the rules.  screens, preview, races:
# draw pictures and compare the values of whole races with the original; compare.py then compares the pictures.
# pace: how long the races last.  clock: the same races with any number of pictures per second.
# See ../docs/PORT.md

set(DATA ${PROJECT_SOURCE_DIR}/data)
set(DRAWN ${CMAKE_CURRENT_BINARY_DIR}/drawn)
file(MAKE_DIRECTORY ${DRAWN})

foreach(program arithmetic controls keys sounds season championship screens preview races pace clock)
	add_executable(test_${program} ${program}.cpp)
	target_link_libraries(test_${program} PRIVATE game)
	target_compile_definitions(test_${program} PRIVATE SDL_MAIN_HANDLED)
	if(WIN32)
		add_custom_command(TARGET test_${program} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:test_${program}>)
	endif()
endforeach()

add_test(NAME arithmetic COMMAND test_arithmetic)
add_test(NAME controls COMMAND test_controls)
add_test(NAME keys COMMAND test_keys ${DATA} ${DRAWN})
add_test(NAME sounds COMMAND test_sounds ${DATA})
add_test(NAME seasons COMMAND test_season ${DATA} ${DRAWN}/saves ${CMAKE_CURRENT_SOURCE_DIR}/reference/seasons.txt)
add_test(NAME championships COMMAND test_championship ${DATA} ${DRAWN}/championship
	${CMAKE_CURRENT_SOURCE_DIR}/reference/championships.txt ${DRAWN})
# they begin without any saved game
add_test(NAME no_saves COMMAND ${CMAKE_COMMAND} -E rm -rf ${DRAWN}/saves ${DRAWN}/winner ${DRAWN}/loser ${DRAWN}/practice ${DRAWN}/replay ${DRAWN}/hall
	${DRAWN}/keys ${DRAWN}/championship)
set_tests_properties(no_saves PROPERTIES FIXTURES_SETUP no_saves)
set_tests_properties(keys seasons championships PROPERTIES FIXTURES_REQUIRED no_saves)
add_test(NAME draw_screens COMMAND test_screens ${DATA} ${DRAWN})
add_test(NAME draw_previews COMMAND test_preview ${DATA} ${DRAWN})
set(drawing draw_screens draw_previews championships)
foreach(road RANGE 7)
	add_test(NAME race_road${road} COMMAND test_races ${CMAKE_CURRENT_SOURCE_DIR}/reference/races/road${road}.txt ${DATA} ${DRAWN})
	list(APPEND drawing race_road${road})
	add_test(NAME pace_road${road} COMMAND test_pace ${CMAKE_CURRENT_SOURCE_DIR}/reference/races/road${road}.txt
		${CMAKE_CURRENT_SOURCE_DIR}/reference/pace/road${road}.txt ${DATA})
	add_test(NAME clock_road${road} COMMAND test_clock ${CMAKE_CURRENT_SOURCE_DIR}/reference/races/road${road}.txt ${DATA})
endforeach()
set_tests_properties(${drawing} PROPERTIES FIXTURES_SETUP drawn)

# the python3 of the terminal, which has Pillow, and not another one of the same computer
set(Python3_FIND_UNVERSIONED_NAMES FIRST)
set(Python3_FIND_FRAMEWORK LAST)
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
	add_test(NAME pictures COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/compare.py ${DRAWN})
	set_tests_properties(pictures PROPERTIES FIXTURES_REQUIRED drawn)
endif()
