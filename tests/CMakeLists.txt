# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Test)

function(ojp_add_test name)
    add_executable(${name} ${name}.cpp TestUtils.h)
    target_link_libraries(${name} PRIVATE ojp_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen")
endfunction()

ojp_add_test(tst_model)
target_compile_definitions(tst_model PRIVATE OJP_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
ojp_add_test(tst_audio)
ojp_add_test(tst_player)

# Against virtual sound cards: skipped outside tools/testing/with-virtual-cards.sh.
add_executable(tst_devices tst_devices.cpp TestUtils.h VirtualCards.h)
target_link_libraries(tst_devices PRIVATE ojp_core Qt6::Test)
add_test(NAME tst_devices COMMAND tst_devices)

# What people do with the program, listened to on virtual sound cards (skipped like
# tst_devices).
add_executable(tst_scenarios tst_scenarios.cpp TestUtils.h VirtualCards.h)
target_link_libraries(tst_scenarios PRIVATE ojp_ui Qt6::Test)
add_test(NAME tst_scenarios COMMAND tst_scenarios)

# A virtual MIDI controller against the main window.
if(RTMIDI_FOUND AND TARGET ojp_ui)
    add_executable(tst_midi tst_midi.cpp TestUtils.h)
    target_link_libraries(tst_midi PRIVATE ojp_ui Qt6::Test)
    add_test(NAME tst_midi COMMAND tst_midi)
endif()

# The play / pause button against fake players, on a private bus.
find_program(DBUS_RUN_SESSION dbus-run-session)
if(UNIX AND NOT APPLE AND DBUS_RUN_SESSION)
    add_executable(tst_mediaplayer tst_mediaplayer.cpp)
    target_link_libraries(tst_mediaplayer PRIVATE ojp_core Qt6::Test)
    add_test(NAME tst_mediaplayer COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:tst_mediaplayer>)
    set_tests_properties(tst_mediaplayer PROPERTIES ENVIRONMENT "OJP_PRIVATE_BUS=1")
endif()

# The check run on every package before a release (see src/ui/SelfTest.h).
if(TARGET openjp)
    add_test(NAME self_test COMMAND openjp --self-test)
    set_tests_properties(self_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# The main window, driven like a person would, with its own data folders.
add_executable(tst_window tst_window.cpp TestUtils.h)
target_link_libraries(tst_window PRIVATE ojp_ui Qt6::Test)
add_test(NAME tst_window COMMAND tst_window)
set_tests_properties(tst_window PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen")

# Projects, driven through the Project tab of the main window.
add_executable(tst_project tst_project.cpp TestUtils.h)
target_link_libraries(tst_project PRIVATE ojp_ui Qt6::Test)
add_test(NAME tst_project COMMAND tst_project)
set_tests_properties(tst_project PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen")

# Widgets, driven by synthetic events on the offscreen platform.
add_executable(tst_ui tst_ui.cpp)
target_link_libraries(tst_ui PRIVATE ojp_ui Qt6::Test)
add_test(NAME tst_ui COMMAND tst_ui)
set_tests_properties(tst_ui PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen")

# Performance: latency of a press, cost of rendering and of the window's timer.
add_executable(tst_perf tst_perf.cpp TestUtils.h)
target_link_libraries(tst_perf PRIVATE ojp_ui Qt6::Test)
add_test(NAME tst_perf COMMAND tst_perf)
set_tests_properties(tst_perf PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen" LABELS perf)

# What the compiler does not check: versions, translations, documentation, website.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND AND UNIX)
    add_test(NAME release_checks COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/check_release.py)
endif()
