# YKit's tests (YKIT_BUILD_TESTS: on when YKit is built on its own).
#   cmake -S third_party/ykit -B build-ykit && cmake --build build-ykit && ctest --test-dir build-ykit
add_executable(ykit_test_i18n test_i18n.c i18n/test_tr_table.c i18n/test_pack.c)
if(YKIT_PSEUDO_LOCALES)
    target_compile_definitions(ykit_test_i18n PRIVATE KIT_TR_PSEUDO=1)   # (it checks YKit's own pseudo words then)
endif()
set_target_properties(ykit_test_i18n PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_include_directories(ykit_test_i18n PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ykit_test_i18n PRIVATE ykit)
add_test(NAME ykit_i18n COMMAND ykit_test_i18n)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME ykit_gen_i18n COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/test_gen_i18n.py)
endif()

# the gallery's pages pictured (tools/shot-diff.sh compares two runs)
add_executable(ykit_shots shots.c)
set_target_properties(ykit_shots PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_link_libraries(ykit_shots PRIVATE ykit_gallery_ui)
# (ctest pictures a few, the Language page's, as a smoke test: all of them under ASan take minutes; tools/shot-diff.sh
# takes them all, in Release, in about 15 s)
add_test(NAME ykit_shots COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shots)
add_test(NAME ykit_shots_run COMMAND ykit_shots ${CMAKE_CURRENT_BINARY_DIR}/shots language-)

# more than one cui_ctx: the icons' masks are each context's
add_executable(ykit_test_contexts test_contexts.c)
set_target_properties(ykit_test_contexts PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_link_libraries(ykit_test_contexts PRIVATE ykit)
add_test(NAME ykit_contexts COMMAND ykit_test_contexts)

# loops stand still while another window is in front (look.h, kit_anim_time)
add_executable(ykit_test_loops test_loops.c)
set_target_properties(ykit_test_loops PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_link_libraries(ykit_test_loops PRIVATE ykit)
add_test(NAME ykit_loops COMMAND ykit_test_loops)

# parts driven as a person does: the question before deleting (kit_confirm)
add_executable(ykit_test_controls test_controls.c)
set_target_properties(ykit_test_controls PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_link_libraries(ykit_test_controls PRIVATE ykit)
add_test(NAME ykit_controls COMMAND ykit_test_controls)
set_tests_properties(ykit_controls PROPERTIES FAIL_REGULAR_EXPRESSION "share id;Sanitizer;runtime error")

# the gallery's words: its catalog and its pack for YKit are what examples/locales and examples/kitpack make
if(Python3_FOUND)
    add_test(NAME ykit_gallery_words COMMAND sh ${PROJECT_SOURCE_DIR}/examples/gen.sh --check)
endif()

# random input over the gallery (tests/fuzz_gallery.c): a short run under ctest, ykit_fuzz 20000 by hand
add_executable(ykit_fuzz fuzz_gallery.c)
set_target_properties(ykit_fuzz PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_link_libraries(ykit_fuzz PRIVATE ykit_gallery_ui)
add_test(NAME ykit_fuzz COMMAND ykit_fuzz 2000 7)
# CUI only prints a duplicate interactive id (two parts sharing one in a frame): a failure here, as a sanitizer's report
set_tests_properties(ykit_fuzz ykit_shots_run PROPERTIES FAIL_REGULAR_EXPRESSION "share id;Sanitizer;runtime error")
