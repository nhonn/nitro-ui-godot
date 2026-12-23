//
// Calls JavaScript from places that cannot handle its errors.
//

#pragma once

#include <NitroModules/GlobalErrorHandler.hpp>
#include <exception>
#include <string_view>
#include <utility>

namespace margelo::nitro::nitrouigodot {

/**
 * Runs `call`, which calls a JS callback, and reports its errors. No exception may unwind through Godot's frames.
 * Returns `false` if the callback's runtime was destroyed, so the callback can never succeed again.
 */
template <typename Call>
bool callJavaScript(Call&& call) noexcept {
  try {
    std::forward<Call>(call)();
  } catch (const std::exception& error) {
    // Nitro has no typed error for this. A mismatch only means that a dead callback is kept until the engine stops.
    if (std::string_view(error.what()).find("has already been destroyed!") != std::string_view::npos) {
      return false;
    }
    GlobalErrorHandler::reportError(ErrorSource::JSCallback, std::current_exception());
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::JSCallback, std::current_exception());
  }
  return true;
}

} // namespace margelo::nitro::nitrouigodot
