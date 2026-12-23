//
// Keeps RefCounted objects alive for JavaScript.
//

#pragma once

#include "../gdextension/Variant.hpp"
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace margelo::nitro::nitrouigodot {

/**
 * Owns the references of every HybridGodotObject, so stopping the engine can release them while JavaScript still
 * holds the HybridObjects.
 */
class ReferencePool final {
public:
  /** Keeps a reference until it is released. Returns its token, which is never 0. Thread-safe. */
  uint64_t retain(Variant reference);
  /** Drops a reference, which may free the object. Does nothing for an unknown token. Main thread only. */
  void release(uint64_t token);
  /** Drops all references. Main thread only. */
  void clear();

private:
  std::mutex _mutex;
  std::unordered_map<uint64_t, Variant> _references;
  // Never reset, so a token of a stopped engine cannot release a reference of the next one.
  uint64_t _nextToken = 1;
};

} // namespace margelo::nitro::nitrouigodot
