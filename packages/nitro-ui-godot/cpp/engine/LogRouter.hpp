//
// Parses Godot's log output into messages and errors.
//

#pragma once

#include <NitroUiGodot/GodotErrorEvent.hpp>
#include <NitroUiGodot/GodotLogLevel.hpp>
#include <NitroUiGodot/GodotLogMessage.hpp>
#include <optional>
#include <string_view>

namespace margelo::nitro::nitrouigodot {

struct LogEntry final {
  GodotLogMessage message;
  /** Set for errors that Godot reported with their origin. */
  std::optional<GodotErrorEvent> error;
};

/**
 * Parses one call of LibGodot's log callback.
 * @param isError Whether Godot printed it to stderr.
 */
LogEntry parseLog(std::string_view text, bool isError);

/** Whether a message is severe enough for the log level. */
bool isLogged(GodotLogSeverity severity, GodotLogLevel level);

} // namespace margelo::nitro::nitrouigodot
