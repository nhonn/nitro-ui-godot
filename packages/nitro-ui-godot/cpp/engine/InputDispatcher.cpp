#include "InputDispatcher.hpp"
#include <cmath>
#include <string>

namespace margelo::nitro::nitrouigodot {

namespace {

// Godot's `MouseButton` values of the wheel.
constexpr int64_t kWheelUp = 4;
constexpr int64_t kWheelDown = 5;
constexpr int64_t kWheelLeft = 6;
constexpr int64_t kWheelRight = 7;

Variant createEvent(const char* className) {
  return getSingleton("ClassDB").call("instantiate", {className});
}

Variant createWindowEvent(const char* className, int64_t windowId) {
  Variant event = createEvent(className);
  event.set("window_id", windowId);
  return event;
}

void setModifiers(Variant& event, uint32_t modifiers) {
  event.set("shift_pressed", (modifiers & NITRO_GODOT_MODIFIER_SHIFT) != 0);
  event.set("ctrl_pressed", (modifiers & NITRO_GODOT_MODIFIER_CTRL) != 0);
  event.set("alt_pressed", (modifiers & NITRO_GODOT_MODIFIER_ALT) != 0);
  event.set("meta_pressed", (modifiers & NITRO_GODOT_MODIFIER_META) != 0);
}

void send(const Variant& event) {
  getSingleton("Input").call("parse_input_event", {event});
}

/** Calls `use` for every code point. Skips invalid bytes. */
template <typename Use>
void forEachCodePoint(std::string_view utf8, Use&& use) {
  size_t i = 0;
  while (i < utf8.size()) {
    const auto lead = static_cast<unsigned char>(utf8[i]);
    const size_t length = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2 : (lead >> 4) == 0xE ? 3 : (lead >> 3) == 0x1E ? 4 : 0;
    if (length == 0 || i + length > utf8.size()) {
      i++;
      continue;
    }
    uint32_t codePoint = length == 1 ? lead : lead & (0xFF >> (length + 1));
    bool isValid = true;
    for (size_t j = 1; j < length; j++) {
      const auto next = static_cast<unsigned char>(utf8[i + j]);
      isValid = isValid && (next & 0xC0) == 0x80;
      codePoint = (codePoint << 6) | (next & 0x3F);
    }
    if (isValid) {
      use(codePoint);
    }
    i += isValid ? length : 1;
  }
}

} // namespace

void InputDispatcher::touch(int64_t windowId, const TouchInput& input) {
  std::map<int64_t, Point>& touches = _windows[windowId].touches;
  const auto previous = touches.find(input.id);
  const bool isDown = previous != touches.end();

  if (input.phase == NITRO_GODOT_TOUCH_MOVED) {
    if (!isDown) {
      return;
    }
    Variant event = createWindowEvent("InputEventScreenDrag", windowId);
    const Variant relative = Variant::vector2(input.x - previous->second.x, input.y - previous->second.y);
    event.set("index", input.id);
    event.set("position", Variant::vector2(input.x, input.y));
    event.set("relative", relative);
    event.set("screen_relative", relative);
    event.set("pressure", input.pressure);
    previous->second = {input.x, input.y};
    send(event);
    return;
  }

  const bool isPressed = input.phase == NITRO_GODOT_TOUCH_BEGAN;
  if (!isPressed && !isDown) {
    // For example a touch that `releaseAll` already ended.
    return;
  }
  if (isPressed) {
    touches[input.id] = {input.x, input.y};
  } else {
    touches.erase(previous);
  }
  Variant event = createWindowEvent("InputEventScreenTouch", windowId);
  event.set("index", input.id);
  event.set("position", Variant::vector2(input.x, input.y));
  event.set("pressed", isPressed);
  event.set("canceled", input.phase == NITRO_GODOT_TOUCH_CANCELLED);
  event.set("double_tap", isPressed && input.isDoubleTap);
  send(event);
}

void InputDispatcher::key(int64_t windowId, const KeyInput& input) {
  std::set<std::pair<int64_t, int64_t>>& keys = _windows[windowId].keys;
  const std::pair key(input.keycode, input.physicalKeycode);
  if (input.isPressed) {
    keys.insert(key);
  } else {
    keys.erase(key);
  }
  Variant event = createWindowEvent("InputEventKey", windowId);
  event.set("keycode", input.keycode);
  event.set("key_label", input.keycode);
  event.set("physical_keycode", input.physicalKeycode);
  event.set("unicode", input.unicode);
  event.set("pressed", input.isPressed);
  event.set("echo", input.isEcho);
  setModifiers(event, input.modifiers);
  send(event);
}

void InputDispatcher::text(int64_t windowId, std::string_view utf8) {
  // Godot's text fields insert the `unicode` of pressed keys.
  forEachCodePoint(utf8, [&](uint32_t codePoint) {
    key(windowId, {.unicode = codePoint, .isPressed = true});
    key(windowId, {.unicode = codePoint, .isPressed = false});
  });
}

void InputDispatcher::mouseButton(int64_t windowId, int64_t button, bool isPressed, double x, double y, bool isDoubleClick,
                                  uint32_t modifiers) {
  WindowState& state = _windows[windowId];
  const int64_t mask = int64_t{1} << (button - 1);
  state.mouseButtons = isPressed ? state.mouseButtons | mask : state.mouseButtons & ~mask;
  state.mouse = {x, y};
  Variant event = createWindowEvent("InputEventMouseButton", windowId);
  event.set("button_index", button);
  event.set("button_mask", state.mouseButtons);
  event.set("pressed", isPressed);
  event.set("double_click", isPressed && isDoubleClick);
  event.set("position", Variant::vector2(x, y));
  setModifiers(event, modifiers);
  send(event);
}

void InputDispatcher::mouseMove(int64_t windowId, double x, double y, uint32_t modifiers) {
  WindowState& state = _windows[windowId];
  const Variant relative = Variant::vector2(x - state.mouse.x, y - state.mouse.y);
  state.mouse = {x, y};
  Variant event = createWindowEvent("InputEventMouseMotion", windowId);
  event.set("button_mask", state.mouseButtons);
  event.set("position", Variant::vector2(x, y));
  event.set("relative", relative);
  event.set("screen_relative", relative);
  setModifiers(event, modifiers);
  send(event);
}

void InputDispatcher::scroll(int64_t windowId, double x, double y, double deltaX, double deltaY, uint32_t modifiers) {
  const auto sendWheel = [&](int64_t button, double factor) {
    for (const bool isPressed : {true, false}) {
      Variant event = createWindowEvent("InputEventMouseButton", windowId);
      event.set("button_index", button);
      event.set("button_mask", _windows[windowId].mouseButtons);
      event.set("pressed", isPressed);
      event.set("factor", factor);
      event.set("position", Variant::vector2(x, y));
      setModifiers(event, modifiers);
      send(event);
    }
  };
  if (deltaY != 0) {
    sendWheel(deltaY < 0 ? kWheelUp : kWheelDown, std::abs(deltaY));
  }
  if (deltaX != 0) {
    sendWheel(deltaX < 0 ? kWheelLeft : kWheelRight, std::abs(deltaX));
  }
}

void InputDispatcher::action(std::string_view name, bool isPressed, double strength) {
  Variant event = createEvent("InputEventAction");
  event.set("action", Variant::stringName(name));
  event.set("pressed", isPressed);
  event.set("strength", isPressed ? strength : 0.0);
  send(event);
}

void InputDispatcher::joypadAxis(int64_t device, int64_t axis, double value) {
  Variant event = createEvent("InputEventJoypadMotion");
  event.set("device", device);
  event.set("axis", axis);
  event.set("axis_value", value);
  send(event);
}

void InputDispatcher::joypadButton(int64_t device, int64_t button, bool isPressed, double pressure) {
  Variant event = createEvent("InputEventJoypadButton");
  event.set("device", device);
  event.set("button_index", button);
  event.set("pressed", isPressed);
  event.set("pressure", pressure);
  send(event);
}

void InputDispatcher::releaseAll(int64_t windowId) {
  const auto entry = _windows.find(windowId);
  if (entry == _windows.end()) {
    return;
  }
  const WindowState state = entry->second;
  for (const auto& [id, position] : state.touches) {
    touch(windowId, {.id = id, .phase = NITRO_GODOT_TOUCH_CANCELLED, .x = position.x, .y = position.y});
  }
  for (const auto& [keycode, physicalKeycode] : state.keys) {
    key(windowId, {.keycode = keycode, .physicalKeycode = physicalKeycode});
  }
  for (int64_t button = 1; button <= NITRO_GODOT_MOUSE_FORWARD; button++) {
    if ((state.mouseButtons & (int64_t{1} << (button - 1))) != 0) {
      mouseButton(windowId, button, false, state.mouse.x, state.mouse.y, false, NITRO_GODOT_MODIFIER_NONE);
    }
  }
  _windows.erase(windowId);
}

void InputDispatcher::reset() {
  _windows.clear();
}

} // namespace margelo::nitro::nitrouigodot
