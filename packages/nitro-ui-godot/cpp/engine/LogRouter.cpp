#include "LogRouter.hpp"
#include <array>
#include <charconv>
#include <string>

namespace margelo::nitro::nitrouigodot {

namespace {

struct Prefix final {
  std::string_view text;
  GodotLogSeverity severity;
  GodotErrorKind kind;
};

// LibGodot logs errors as "<type>: <message>\n   at: <function> (<file>:<line>)\n".
constexpr std::array kPrefixes = {
    Prefix{"SCRIPT ERROR: ", GodotLogSeverity::ERROR, GodotErrorKind::SCRIPT},
    Prefix{"SHADER ERROR: ", GodotLogSeverity::ERROR, GodotErrorKind::SHADER},
    Prefix{"ERROR: ", GodotLogSeverity::ERROR, GodotErrorKind::ENGINE},
    Prefix{"WARNING: ", GodotLogSeverity::WARNING, GodotErrorKind::ENGINE},
};

std::string_view trimNewlines(std::string_view text) {
  while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
    text.remove_suffix(1);
  }
  return text;
}

GodotErrorEvent parseError(std::string_view text, GodotErrorKind kind) {
  GodotErrorEvent error(kind, std::string(text), "", 0, "");
  constexpr std::string_view kOrigin = "\n   at: ";
  const size_t origin = text.rfind(kOrigin);
  if (origin == std::string_view::npos) {
    return error;
  }
  const std::string_view location = text.substr(origin + kOrigin.size());
  // A function name contains no space, but a file name can.
  const size_t open = location.find(" (");
  const size_t colon = location.rfind(':');
  if (open == std::string_view::npos || colon == std::string_view::npos || colon < open) {
    return error;
  }
  int line = 0;
  std::from_chars(location.data() + colon + 1, location.data() + location.size(), line);
  error.message = text.substr(0, origin);
  error.functionName = location.substr(0, open);
  error.file = location.substr(open + 2, colon - open - 2);
  error.line = line;
  return error;
}

} // namespace

LogEntry parseLog(std::string_view text, bool isError) {
  text = trimNewlines(text);
  for (const Prefix& prefix : kPrefixes) {
    if (!text.starts_with(prefix.text)) {
      continue;
    }
    LogEntry entry{GodotLogMessage(prefix.severity, std::string(text)), std::nullopt};
    if (prefix.severity == GodotLogSeverity::ERROR) {
      entry.error = parseError(text.substr(prefix.text.size()), prefix.kind);
    }
    return entry;
  }
  return {GodotLogMessage(isError ? GodotLogSeverity::ERROR : GodotLogSeverity::INFO, std::string(text)), std::nullopt};
}

bool isLogged(GodotLogSeverity severity, GodotLogLevel level) {
  switch (level) {
    case GodotLogLevel::SILENT:
      return false;
    case GodotLogLevel::ERROR:
      return severity == GodotLogSeverity::ERROR;
    case GodotLogLevel::WARNING:
      return severity != GodotLogSeverity::INFO;
    case GodotLogLevel::INFO:
    case GodotLogLevel::VERBOSE:
      return true;
  }
}

} // namespace margelo::nitro::nitrouigodot
