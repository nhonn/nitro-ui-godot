#include "ReferencePool.hpp"

namespace margelo::nitro::nitrouigodot {

uint64_t ReferencePool::retain(Variant reference) {
  const std::lock_guard lock(_mutex);
  const uint64_t token = _nextToken++;
  _references.emplace(token, std::move(reference));
  return token;
}

void ReferencePool::release(uint64_t token) {
  // Destroyed after unlocking, because freeing an object can run scripts.
  std::unordered_map<uint64_t, Variant>::node_type reference;
  const std::lock_guard lock(_mutex);
  reference = _references.extract(token);
}

void ReferencePool::clear() {
  std::unordered_map<uint64_t, Variant> references;
  const std::lock_guard lock(_mutex);
  references.swap(_references);
}

} // namespace margelo::nitro::nitrouigodot
