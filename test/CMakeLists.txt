add_executable(pntr_peanutgb_test pntr_peanutgb_test.c)
add_executable(pntr_peanutgb_sound_test pntr_peanutgb_test.c)
target_compile_definitions(pntr_peanutgb_sound_test PRIVATE PNTR_PEANUTGB_ENABLE_SOUND)

foreach(test pntr_peanutgb_test pntr_peanutgb_sound_test)
    target_link_libraries(${test} PUBLIC pntr pntr_peanutgb)
    set_property(TARGET ${test} PROPERTY C_STANDARD 11)

    if (NOT MSVC)
        target_compile_options(${test} PRIVATE -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${test} PRIVATE -fsanitize=address,undefined)
    endif()

    add_test(NAME ${test} COMMAND ${test})
endforeach()
