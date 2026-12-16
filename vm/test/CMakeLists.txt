find_package(GTest REQUIRED)

add_executable(fluir.vm.test)

target_sources(
    fluir.vm.test
    PRIVATE call.test.cpp
            casting.test.cpp
            decoder/decode.test.cpp
            decoder/inspect.test.cpp
            primitive_ops.test.cpp
            vm.test.cpp
            code/builtin.test.cpp
            code/value.test.cpp
            utility/dynamic_loader.test.cpp
)

target_include_directories(fluir.vm.test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(
    fluir.vm.test
    PRIVATE fluir::vm
            GTest::gtest
            GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(fluir.vm.test)
