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
