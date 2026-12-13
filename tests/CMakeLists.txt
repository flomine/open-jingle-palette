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
