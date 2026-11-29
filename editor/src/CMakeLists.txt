find_package(
    fmt
    CONFIG
    REQUIRED
)

set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders ON)
find_package(
    Qt6 REQUIRED
    COMPONENTS Widgets
               Svg
               SvgWidgets
)

if (WIN32)
    find_package(RE2 REQUIRED)
else ()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(
        RE2
        REQUIRED
        IMPORTED_TARGET
        re2
    )
    add_library(
        re2::re2
        ALIAS
        PkgConfig::RE2
    )
endif ()

include(strict-warnings)

add_library(fluir.libeditor)

set_target_properties(fluir.libeditor PROPERTIES AUTOMOC ON AUTOUIC ON)

target_include_directories(
    fluir.libeditor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../include"
)

set(FLUIR_EDITOR_CORE_SOURCES
    "core/choices.cpp"
    "core/collecting_sink.cpp"
    "core/identifier.cpp"
    "core/intelligence.cpp"
    "core/literal_text.cpp"
    "core/loader.cpp"
    "core/parse_tree_writer.cpp"
    "core/scope_path.cpp"
)

# Q_OBJECT headers are listed so AUTOMOC finds them outside src/.
set(FLUIR_EDITOR_DOCUMENT_SOURCES
    "document/ids.cpp"
    "document/module_document.cpp"
    "document/tree_path.cpp"
    "../include/editor/document/module_document.hpp"
)

set(FLUIR_EDITOR_APP_SOURCES
    "app/main_window.cpp"
    "app/main_window.ui"
    "app/module_page.cpp"
    "app/module_page.ui"
    "app/splash_widget.cpp"
    "app/style.cpp"
    "app/splash_widget.ui"
    "../include/editor/app/main_window.hpp"
    "../include/editor/app/module_page.hpp"
    "../include/editor/app/splash_widget.hpp"
)

set(FLUIR_EDITOR_COMMANDS_SOURCES
    "commands/add_element.cpp" "commands/add_parameter.cpp"
    "commands/add_port.cpp" "commands/add_return.cpp"
    "commands/delete_parameter.cpp" "commands/find_port.cpp"
    "commands/delete_port.cpp" "commands/delete_return.cpp"
    "commands/delete_element.cpp" "commands/removed_element.cpp"
    "commands/add_conduit.cpp" "commands/delete_conduit.cpp"
    "commands/cut_conduits.cpp" "commands/set_call_arg_name.cpp"
    "commands/set_call_target.cpp" "commands/set_comment_text.cpp"
    "commands/set_constant_value.cpp" "commands/set_location.cpp"
    "commands/set_operator.cpp" "commands/rename.cpp"
    "commands/set_param_name.cpp" "commands/set_param_type.cpp"
    "commands/set_return_type.cpp" "commands/move_port.cpp"
)

set(FLUIR_EDITOR_DIAGRAM_SOURCES
    "diagram/add.cpp"
    "diagram/binary.cpp"
    "diagram/branch_arrow.cpp"
    "diagram/build.cpp"
    "diagram/call.cpp"
    "diagram/edit_target.cpp"
    "diagram/edits.cpp"
    "diagram/endpoints.cpp"
    "diagram/field_view.cpp"
    "diagram/comment.cpp"
    "diagram/conditional.cpp"
    "diagram/conduit.cpp"
    "diagram/constant.cpp"
    "diagram/export.cpp"
    "diagram/field_text.cpp"
    "diagram/function.cpp"
    "diagram/ids.cpp"
    "diagram/grip.cpp"
    "diagram/move_grip.cpp"
    "diagram/node.cpp"
    "diagram/parameter.cpp"
    "diagram/port.cpp"
    "diagram/resize_grip.cpp"
    "diagram/return.cpp"
    "diagram/scope.cpp"
    "diagram/selection_outline.cpp"
    "diagram/shape/choice.cpp"
    "diagram/shape/line_edit.cpp"
    "diagram/shape/text_edit.cpp"
    "diagram/shape/text_field.cpp"
    "diagram/shape/toggle.cpp"
    "diagram/sync.cpp"
    "diagram/terminal.cpp"
    "diagram/unary.cpp"
)

set(FLUIR_EDITOR_SCENE_SOURCES
    "scene/completion_popup.cpp"
    "scene/completion_popup.ui"
    "scene/graph_view.cpp"
    "scene/item_style.cpp"
    "scene/module_scene.cpp"
    "../include/editor/scene/graph_view.hpp"
    "../include/editor/scene/module_scene.hpp"
)

set(FLUIR_EDITOR_VIEW_SOURCES
    "view/graph_geometry.cpp"
    "view/draw/binary.cpp"
    "view/draw/call.cpp"
    "view/draw/comment.cpp"
    "view/draw/conditional.cpp"
    "view/draw/constant.cpp"
    "view/draw/draw_utils.cpp"
    "view/draw/function.cpp"
    "view/draw/unary.cpp"
)

target_sources(
    fluir.libeditor
    PRIVATE ${FLUIR_EDITOR_COMMANDS_SOURCES}
            ${FLUIR_EDITOR_CORE_SOURCES}
            ${FLUIR_EDITOR_DIAGRAM_SOURCES}
            ${FLUIR_EDITOR_DOCUMENT_SOURCES}
            ${FLUIR_EDITOR_VIEW_SOURCES}
            ${FLUIR_EDITOR_APP_SOURCES}
            ${FLUIR_EDITOR_SCENE_SOURCES}
)

# Keeps these resources linked through the static library without
# Q_INIT_RESOURCE.
qt_add_resources(
    fluir.libeditor
    "editor_assets"
    PREFIX
    "/"
    BASE
    "assets"
    FILES
    "assets/fonts/DejaVuSansMono.ttf"
    "assets/images/branchArrow.svg"
    "assets/images/dragHandle.svg"
    "assets/images/fluir-logo.svg"
    "assets/images/false.svg"
    "assets/images/true.svg"
    "assets/images/XYResizeHandle.svg"
    "assets/style/editor.qss"
)

target_link_libraries(
    fluir.libeditor
    PUBLIC fmt::fmt
           Qt6::Widgets
           Qt6::Svg
           Qt6::SvgWidgets
           fluir::compiler
           fluir::utility
           re2::re2
)

add_executable(fluir.editor "main.cpp")

target_link_libraries(fluir.editor PUBLIC fluir.libeditor)

turn_up_warnings_on(fluir.editor)
