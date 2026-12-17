find_package(Python3 COMPONENTS Interpreter REQUIRED)

add_executable(toy_unit_tests
    unit/canvas_test.cpp
)
target_link_libraries(toy_unit_tests
    PRIVATE
        toy_compile_options
        toy_paint
        doctest::doctest
)

add_test(NAME unit_tests COMMAND toy_unit_tests)

add_test(
    NAME snapshot_runner_self_test
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/snapshots/run_snapshots.py --self-test
)

add_test(
    NAME snapshots
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/snapshots/run_snapshots.py
        --binary $<TARGET_FILE:toybrowser>
        --dir ${CMAKE_CURRENT_SOURCE_DIR}/snapshots
)
