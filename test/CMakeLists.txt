add_executable(pntr_peanutgb_test pntr_peanutgb_test.c)
target_link_libraries(pntr_peanutgb_test PUBLIC pntr pntr_peanutgb)
set_property(TARGET pntr_peanutgb_test PROPERTY C_STANDARD 11)

if (NOT MSVC)
    target_compile_options(pntr_peanutgb_test PRIVATE -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(pntr_peanutgb_test PRIVATE -fsanitize=address,undefined)
endif()

add_test(NAME pntr_peanutgb_test COMMAND pntr_peanutgb_test)
