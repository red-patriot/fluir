find_package(GTest REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(fluir.editor.test)

set(FLUIR_EDITOR_APP_TEST_SOURCES
    app/main_window.test.cpp
    app/main_window_module.test.cpp
    app/module_page.test.cpp
    app/splash_widget.test.cpp
    app/style.test.cpp
)

set(FLUIR_EDITOR_COMMANDS_TEST_SOURCES
    commands/add_node.test.cpp commands/delete_commands.test.cpp
    commands/port_commands.test.cpp commands/signature_commands.test.cpp
    commands/removed_element.test.cpp commands/scalar_commands.test.cpp
    commands/set_location.test.cpp commands/element_commands.test.cpp
    commands/conduit_commands.test.cpp
)

set(FLUIR_EDITOR_DIAGRAM_TEST_SOURCES
    diagram/binary.test.cpp
    diagram/branch_arrow.test.cpp
    diagram/build.test.cpp
    diagram/call.test.cpp
    diagram/comment.test.cpp
    diagram/constant.test.cpp
    diagram/field_view.test.cpp
    diagram/completion.test.cpp
    diagram/conduit_drag.test.cpp
    diagram/context_menu.test.cpp
    diagram/delete.test.cpp
    diagram/edits.test.cpp
    diagram/export.test.cpp
    diagram/field_text.test.cpp
    diagram/fields.test.cpp
    diagram/ids.test.cpp
    diagram/move_grip.test.cpp
    diagram/port_drag.test.cpp
    diagram/resize_grip.test.cpp
    diagram/scope.test.cpp
    diagram/selection.test.cpp
    diagram/selection_outline.test.cpp
    diagram/shape/choice.test.cpp
    diagram/shape/line_edit.test.cpp
    diagram/shape/text_edit.test.cpp
    diagram/shape/toggle.test.cpp
    diagram/show.test.cpp
    diagram/sync.test.cpp
    diagram/unary.test.cpp
)

set(FLUIR_EDITOR_DOCUMENT_TEST_SOURCES
    document/ids.test.cpp
    document/module_document.test.cpp
    document/tree_path.test.cpp
)

set(FLUIR_EDITOR_SCENE_TEST_SOURCES scene/completion_popup.test.cpp
                                    scene/graph_view.test.cpp
)

set(FLUIR_EDITOR_CORE_TEST_SOURCES
    core/choices.test.cpp
    core/geometry.test.cpp
    core/identifier.test.cpp
    core/intelligence.test.cpp
    core/literal_text.test.cpp
    core/loader.test.cpp
    core/parse_tree_writer.test.cpp
    core/scope_path.test.cpp
)

set(FLUIR_EDITOR_VIEW_TEST_SOURCES
    view/draw/conditional.test.cpp
    view/draw/draw_utils.test.cpp
    view/draw/labels.test.cpp
    view/draw/size.test.cpp
    view/graph_geometry.test.cpp
)

target_sources(
    fluir.editor.test
    PRIVATE ${FLUIR_EDITOR_APP_TEST_SOURCES}
            ${FLUIR_EDITOR_COMMANDS_TEST_SOURCES}
            ${FLUIR_EDITOR_CORE_TEST_SOURCES}
            ${FLUIR_EDITOR_DIAGRAM_TEST_SOURCES}
            ${FLUIR_EDITOR_DOCUMENT_TEST_SOURCES}
            ${FLUIR_EDITOR_SCENE_TEST_SOURCES}
            ${FLUIR_EDITOR_VIEW_TEST_SOURCES}
            main.cpp
            qt_platform.test.cpp
)

target_include_directories(
    fluir.editor.test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(
    fluir.editor.test
    PRIVATE TEST_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/programs"
)

target_link_libraries(
    fluir.editor.test
    PRIVATE fluir.libeditor
            Qt6::Test
            GTest::gtest
)

include(GoogleTest)
gtest_discover_tests(fluir.editor.test)
