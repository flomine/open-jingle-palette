# SPDX-License-Identifier: GPL-2.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Test)

function(ojp_add_test name)
    add_executable(${name} ${name}.cpp TestUtils.h)
    target_link_libraries(${name} PRIVATE ojp_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen")
endfunction()

ojp_add_test(tst_model)
ojp_add_test(tst_audio)
ojp_add_test(tst_player)

# The main window, driven like a person would, with its own data folders.
add_executable(tst_window tst_window.cpp TestUtils.h)
target_link_libraries(tst_window PRIVATE ojp_ui Qt6::Test)
add_test(NAME tst_window COMMAND tst_window)
set_tests_properties(tst_window PROPERTIES ENVIRONMENT "OJP_NULL_AUDIO=1;QT_QPA_PLATFORM=offscreen")
