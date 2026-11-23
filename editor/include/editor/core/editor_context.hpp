#ifndef FLUIR_EDITOR_CORE_EDITOR_CONTEXT_HPP
#define FLUIR_EDITOR_CORE_EDITOR_CONTEXT_HPP

#include <cstdint>

namespace fluir::editor {

  /** RGBA color. */
  struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
    friend constexpr bool operator==(const Color&, const Color&) = default;
  };

  /** Tunable knobs for the editor. */
  struct EditorContext {
    struct Layout {
      double unitPx = 5.0;
      double textPad = 4.0;
      double terminalDot = 6.0;
      double headerUnits = 5.0;
      double rowUnits = 5.0;
      double paramUnits = 15.0;
      double returnInsetUnits = 5.0;
      // Gap between a selected actor's rect and its outline, in world px.
      double selectionPad = 2.0;

      constexpr double headerH() const { return headerUnits * unitPx; }
      constexpr double rowH() const { return rowUnits * unitPx; }
      constexpr double paramW() const { return paramUnits * unitPx; }
    };

    struct Zoom {
      double min = 0.25;
      double max = 2.5;
      double wheelStep = 1.1;
    };

    struct Theme {
      Color background{24, 26, 31, 255};
      Color buttonEnabled{75, 107, 210, 255};
      Color buttonDisabled{95, 95, 95, 255};
      Color border{200, 200, 210, 255};
      Color conduit{150, 180, 220, 255};
      Color error{224, 68, 68, 255};
      Color text{225, 225, 235, 255};
      Color funcDeclHeader{0xD4, 0xAC, 0x0A, 255};
      Color conditionalNodeHeader{0x1A, 0xBC, 0x9C, 255};
      Color operatorNode{75, 107, 210, 255};
      Color uIntNode{0x29, 0x80, 0xB9, 255};
      Color sIntNode{0x1F, 0x61, 0x8D, 255};
      Color floatNode{0x6C, 0x34, 0x83, 255};
      Color boolNode{0x1A, 0xBC, 0x9C, 255};
      Color strNode{0x2E, 0xCC, 0x71};
      Color port{95, 95, 95, 255};
      Color callNode{0xD4, 0xAC, 0x0A, 255};
      Color headerBackground{44, 49, 60, 255};
      Color commentNode{0x62, 0x62, 0x62, 255};
      Color textOverlay{0, 0, 0, 128};
    };

    struct Window {
      int width = 1280;
      int height = 800;
    };

    Layout layout;
    Zoom zoom;
    Theme theme;
    Window window;
  };

}  // namespace fluir::editor

#endif
