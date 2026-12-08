include(strict-warnings)

add_library(fluir.libvm)
add_library(
    fluir::vm
    ALIAS
    fluir.libvm
)

target_sources(
    fluir.libvm
    PRIVATE decode.cpp
            decoder/inspect.cpp
            machine/vm.cpp
            debug.cpp
            code/string.cpp
            code/builtin.cpp
            utility/dynamic_loader.cpp
)

turn_up_warnings_on(fluir.libvm)

target_include_directories(
    fluir.libvm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(fluir.libvm PUBLIC fluir::code fluir::utility)

add_executable(fluir.vm main.cpp)

turn_up_warnings_on(fluir.vm)

target_link_libraries(fluir.vm PRIVATE fluir::vm)
