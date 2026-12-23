//
// Marks work in Instruments (Points of Interest) and Perfetto.
//

#pragma once

#if defined(__APPLE__)
#include <os/log.h>
#include <os/signpost.h>
#elif defined(__ANDROID__)
#include <android/trace.h>
#endif

namespace margelo::nitro::nitrouigodot {

#if defined(__APPLE__)

inline os_log_t traceLog() {
  static os_log_t const log = os_log_create("NitroUiGodot", OS_LOG_CATEGORY_POINTS_OF_INTEREST);
  return log;
}

#define NITRO_UI_GODOT_CONCAT_IMPL(a, b) a##b
#define NITRO_UI_GODOT_CONCAT(a, b) NITRO_UI_GODOT_CONCAT_IMPL(a, b)
/** Traces the lifetime of a scope. `NAME` must be a string literal, because signposts store its address. */
#define NITRO_UI_GODOT_TRACE_SCOPE(NAME)                                                                                                   \
  struct NITRO_UI_GODOT_CONCAT(TraceScope, __LINE__) final {                                                                               \
    os_signpost_id_t id = os_signpost_id_generate(traceLog());                                                                             \
    NITRO_UI_GODOT_CONCAT(TraceScope, __LINE__)() {                                                                                        \
      os_signpost_interval_begin(traceLog(), id, NAME);                                                                                    \
    }                                                                                                                                      \
    ~NITRO_UI_GODOT_CONCAT(TraceScope, __LINE__)() {                                                                                       \
      os_signpost_interval_end(traceLog(), id, NAME);                                                                                      \
    }                                                                                                                                      \
  } const NITRO_UI_GODOT_CONCAT(traceScope, __LINE__)

#elif defined(__ANDROID__)

class TraceSection final {
public:
  explicit TraceSection(const char* name) {
    ATrace_beginSection(name);
  }
  ~TraceSection() {
    ATrace_endSection();
  }
  TraceSection(const TraceSection&) = delete;
  TraceSection& operator=(const TraceSection&) = delete;
};

#define NITRO_UI_GODOT_CONCAT_IMPL(a, b) a##b
#define NITRO_UI_GODOT_CONCAT(a, b) NITRO_UI_GODOT_CONCAT_IMPL(a, b)
/** Traces the lifetime of a scope. `NAME` must be a string literal. */
#define NITRO_UI_GODOT_TRACE_SCOPE(NAME) const TraceSection NITRO_UI_GODOT_CONCAT(traceSection, __LINE__)("NitroUiGodot: " NAME)

#else

#define NITRO_UI_GODOT_TRACE_SCOPE(NAME) static_cast<void>(0)

#endif

} // namespace margelo::nitro::nitrouigodot
