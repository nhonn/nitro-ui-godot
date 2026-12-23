//
// Creates Godot's input events.
//

#pragma once

#include "../gdextension/Variant.hpp"
#include "NitroUiGodotCore.h"
#include <cstdint>
#include <map>
#include <set>
#include <string_view>
#include <utility>

namespace margelo::nitro::nitrouigodot {

struct KeyInput final {
  int64_t keycode = 0;
  int64_t physicalKeycode = 0;
  int64_t unicode = 0;
  bool isPressed = false;
  bool isEcho = false;
  /** A combination of `nitro_godot_modifiers`. */
  uint32_t modifiers = 0;
};

struct TouchInput final {
  int64_t id = 0;
  nitro_godot_touch_phase phase = NITRO_GODOT_TOUCH_BEGAN;
  double x = 0;
  double y = 0;
  double pressure = 1;
  bool isDoubleTap = false;
};

/** Sends input to Godot and tracks what is held down. Main thread only, inside an EngineScope. */
class InputDispatcher final {
public:
  void touch(int64_t windowId, const TouchInput& input);
  void key(int64_t windowId, const KeyInput& input);
  void text(int64_t windowId, std::string_view utf8);
  void mouseButton(int64_t windowId, int64_t button, bool isPressed, double x, double y, bool isDoubleClick, uint32_t modifiers);
  void mouseMove(int64_t windowId, double x, double y, uint32_t modifiers);
  void scroll(int64_t windowId, double x, double y, double deltaX, double deltaY, uint32_t modifiers);
  void action(std::string_view name, bool isPressed, double strength);
  void joypadAxis(int64_t device, int64_t axis, double value);
  void joypadButton(int64_t device, int64_t button, bool isPressed, double pressure);

  /** Releases everything that is held down in a window. */
  void releaseAll(int64_t windowId);
  /** Forgets everything without telling Godot. */
  void reset();

private:
  struct Point final {
    double x;
    double y;
  };
  struct WindowState final {
    std::map<int64_t, Point> touches;
    /** Keycodes by physical keycode. */
    std::set<std::pair<int64_t, int64_t>> keys;
    /** Godot's `MouseButtonMask`. */
    int64_t mouseButtons = 0;
    Point mouse{0, 0};
  };
  std::map<int64_t, WindowState> _windows;
};

} // namespace margelo::nitro::nitrouigodot
