#include "GodotVariant.hpp"
#include "gdextension/VariantTypes.hpp"
#include <NitroModules/JSIHelpers.hpp>
#include <NitroModules/PropNameIDCache.hpp>
#include <NitroUiGodot/HybridGodotObjectSpec.hpp>
#include <optional>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

using T = GodotVariantTypeName;

/** Deeper values are almost certainly cyclic, which neither side can convert. */
constexpr int kMaxDepth = 128;

void assertDepth(int depth) {
  if (depth > kMaxDepth) [[unlikely]] {
    throw std::invalid_argument("The Godot value is nested too deeply. Does it contain itself?");
  }
}

[[noreturn]] void throwInvalidField(T type, const char* field, const char* expected) {
  throw std::invalid_argument(std::string("Invalid Godot ") + variantTypeName(type) + ": `" + field + "` must be " + expected + ".");
}

jsi::Value getField(jsi::Runtime& runtime, const jsi::Object& object, const char* name) {
  return object.getProperty(runtime, PropNameIDCache::get(runtime, name));
}

void setField(jsi::Runtime& runtime, jsi::Object& object, const char* name, const jsi::Value& value) {
  object.setProperty(runtime, PropNameIDCache::get(runtime, name), value);
}

jsi::Object createTagged(jsi::Runtime& runtime, T type) {
  jsi::Object object(runtime);
  setField(runtime, object, "$type", jsi::String::createFromAscii(runtime, variantTypeName(type)));
  return object;
}

bool isStructuredTag(T type) {
  switch (type) {
    case T::STRINGNAME:
    case T::NODEPATH:
    case T::RID:
    case T::CALLABLE:
    case T::SIGNAL:
    case T::DICTIONARY:
    case T::PACKEDSTRINGARRAY:
      return true;
    default:
      return isPackedNumbers(type) || variantComponentCount(type) > 0;
  }
}

/** Reads a valid `$type`. Returns nothing if `tag` is anything else. */
std::optional<T> parseTag(jsi::Runtime& runtime, const jsi::Value& tag) {
  if (!JSIConverter<T>::canConvert(runtime, tag)) {
    return std::nullopt;
  }
  const T type = JSIConverter<T>::fromJSI(runtime, tag);
  return isStructuredTag(type) ? std::optional(type) : std::nullopt;
}

// JS -> C++

GodotVariant readVariant(jsi::Runtime& runtime, const jsi::Object& object, int depth);

GodotValue readValue(jsi::Runtime& runtime, const jsi::Value& value, int depth) {
  if (value.isUndefined()) [[unlikely]] {
    throw std::invalid_argument("`undefined` is not a Godot value. Use `null` instead.");
  }
  if (JSIConverter<GodotVariant>::canConvert(runtime, value)) {
    return readVariant(runtime, value.getObject(runtime), depth);
  }
  return JSIConverter<GodotValue>::fromJSI(runtime, value);
}

double* readComponents(jsi::Runtime& runtime, const jsi::Object& object, T type, double* output) {
  for (const VariantField& field : variantFields(type)) {
    const jsi::Value value = getField(runtime, object, field.name);
    if (field.type == T::FLOAT) {
      if (!value.isNumber()) [[unlikely]] {
        throwInvalidField(type, field.name, "a number");
      }
      *output++ = value.getNumber();
      continue;
    }
    if (!value.isObject()) [[unlikely]] {
      throwInvalidField(type, field.name, variantTypeName(field.type));
    }
    const jsi::Object nested = value.getObject(runtime);
    const std::optional<T> tag = parseTag(runtime, getField(runtime, nested, "$type"));
    // `Vector2` and `Vector2i` are interchangeable here, a `Vector3` is not.
    if (!tag.has_value() || variantFields(*tag).data() != variantFields(field.type).data()) [[unlikely]] {
      throwInvalidField(type, field.name, variantTypeName(field.type));
    }
    output = readComponents(runtime, nested, field.type, output);
  }
  return output;
}

std::string readString(jsi::Runtime& runtime, const jsi::Object& object, T type, const char* name) {
  const jsi::Value value = getField(runtime, object, name);
  if (!value.isString()) [[unlikely]] {
    throwInvalidField(type, name, "a string");
  }
  return value.getString(runtime).utf8(runtime);
}

GodotVariant readMember(jsi::Runtime& runtime, const jsi::Object& object, T type) {
  using ObjectConverter = JSIConverter<std::shared_ptr<HybridGodotObjectSpec>>;
  const jsi::Value target = getField(runtime, object, "object");
  if (!ObjectConverter::canConvert(runtime, target)) [[unlikely]] {
    throwInvalidField(type, "object", "a GodotObject");
  }
  std::string name = readString(runtime, object, type, type == T::CALLABLE ? "method" : "signal");
  return GodotVariant(GodotVariant::Member{type, ObjectConverter::fromJSI(runtime, target), std::move(name)});
}

GodotVariant readEntries(jsi::Runtime& runtime, const jsi::Object& object, int depth) {
  const jsi::Value value = getField(runtime, object, "entries");
  if (!value.isObject() || !value.getObject(runtime).isArray(runtime)) [[unlikely]] {
    throwInvalidField(T::DICTIONARY, "entries", "an array");
  }
  const jsi::Array array = value.getObject(runtime).getArray(runtime);
  const size_t length = array.size(runtime);
  auto dictionary = std::make_shared<GodotDictionary>();
  dictionary->entries.reserve(length);
  for (size_t i = 0; i < length; i++) {
    const jsi::Value entry = array.getValueAtIndex(runtime, i);
    if (!entry.isObject()) [[unlikely]] {
      throwInvalidField(T::DICTIONARY, "entries", "an array of { key, value }");
    }
    const jsi::Object entryObject = entry.getObject(runtime);
    dictionary->entries.push_back({readValue(runtime, getField(runtime, entryObject, "key"), depth + 1),
                                   readValue(runtime, getField(runtime, entryObject, "value"), depth + 1)});
  }
  return GodotVariant(std::shared_ptr<const GodotDictionary>(std::move(dictionary)));
}

GodotVariant readTagged(jsi::Runtime& runtime, const jsi::Object& object, T type, int depth) {
  switch (type) {
    case T::STRINGNAME:
    case T::NODEPATH:
      return GodotVariant(GodotVariant::Name{type, readString(runtime, object, type, "value")});
    case T::RID: {
      const jsi::Value id = getField(runtime, object, "id");
      if (!JSIConverter<uint64_t>::canConvert(runtime, id)) [[unlikely]] {
        throwInvalidField(type, "id", "an unsigned 64-bit bigint");
      }
      return GodotVariant(GodotVariant::ResourceId{JSIConverter<uint64_t>::fromJSI(runtime, id)});
    }
    case T::CALLABLE:
    case T::SIGNAL:
      return readMember(runtime, object, type);
    case T::DICTIONARY:
      return readEntries(runtime, object, depth);
    case T::PACKEDSTRINGARRAY: {
      const jsi::Value values = getField(runtime, object, "values");
      if (!JSIConverter<std::vector<std::string>>::canConvert(runtime, values)) [[unlikely]] {
        throwInvalidField(type, "values", "an array of strings");
      }
      return GodotVariant(GodotVariant::PackedStrings{JSIConverter<std::vector<std::string>>::fromJSI(runtime, values)});
    }
    default:
      break;
  }
  if (isPackedNumbers(type)) {
    const jsi::Value buffer = getField(runtime, object, "buffer");
    if (!JSIConverter<ArrayBuffer>::canConvert(runtime, buffer)) [[unlikely]] {
      throwInvalidField(type, "buffer", "an ArrayBuffer. Pass the `buffer` of a typed array, not the typed array");
    }
    return GodotVariant(GodotVariant::PackedNumbers{type, JSIConverter<ArrayBuffer>::fromJSI(runtime, buffer)});
  }
  GodotVariant::Components components{type};
  readComponents(runtime, object, type, components.values.data());
  return GodotVariant(components);
}

GodotVariant readArray(jsi::Runtime& runtime, const jsi::Array& array, int depth) {
  const size_t length = array.size(runtime);
  auto result = std::make_shared<GodotArray>();
  result->values.reserve(length);
  for (size_t i = 0; i < length; i++) {
    result->values.push_back(readValue(runtime, array.getValueAtIndex(runtime, i), depth + 1));
  }
  return GodotVariant(std::shared_ptr<const GodotArray>(std::move(result)));
}

GodotVariant readDictionary(jsi::Runtime& runtime, const jsi::Object& object, int depth) {
  // A typed array looks like a plain object with one property per element.
  const jsi::Value buffer = getField(runtime, object, "buffer");
  if (JSIConverter<ArrayBuffer>::canConvert(runtime, buffer) && getField(runtime, object, "byteOffset").isNumber()) [[unlikely]] {
    throw std::invalid_argument("A typed array is not a Godot value. Pass its `buffer` instead.");
  }

  const jsi::Array names = object.getPropertyNames(runtime);
  const size_t length = names.size(runtime);
  auto result = std::make_shared<GodotDictionary>();
  result->entries.reserve(length);
  for (size_t i = 0; i < length; i++) {
    const jsi::String name = names.getValueAtIndex(runtime, i).toString(runtime);
    const jsi::Value value = object.getProperty(runtime, name);
    if (value.isUndefined()) {
      continue;
    }
    result->entries.push_back({name.utf8(runtime), readValue(runtime, value, depth + 1)});
  }
  return GodotVariant(std::shared_ptr<const GodotDictionary>(std::move(result)));
}

GodotVariant readVariant(jsi::Runtime& runtime, const jsi::Object& object, int depth) {
  assertDepth(depth);
  if (object.isArray(runtime)) {
    return readArray(runtime, object.getArray(runtime), depth);
  }
  if (object.isFunction(runtime)) {
    using FunctionConverter = JSIConverter<decltype(GodotFunction::callback)>;
    return GodotVariant(
        std::make_shared<const GodotFunction>(GodotFunction{FunctionConverter::fromJSI(runtime, jsi::Value(runtime, object))}));
  }
  const jsi::Value tag = getField(runtime, object, "$type");
  if (tag.isUndefined()) {
    return readDictionary(runtime, object, depth);
  }
  const std::optional<T> type = parseTag(runtime, tag);
  if (!type.has_value()) [[unlikely]] {
    throw std::invalid_argument("`" + tag.toString(runtime).utf8(runtime) + "` is not the `$type` of a structured Godot value.");
  }
  return readTagged(runtime, object, *type, depth);
}

// C++ -> JS

jsi::Object writeComponents(jsi::Runtime& runtime, T type, const double*& input) {
  jsi::Object object = createTagged(runtime, type);
  for (const VariantField& field : variantFields(type)) {
    if (field.type == T::FLOAT) {
      setField(runtime, object, field.name, jsi::Value(*input++));
    } else {
      setField(runtime, object, field.name, writeComponents(runtime, field.type, input));
    }
  }
  return object;
}

/** Whether a plain object represents the dictionary without losing keys. */
bool hasPlainKeys(const GodotDictionary& dictionary) {
  for (const GodotDictionary::Entry& entry : dictionary.entries) {
    const auto* key = std::get_if<std::string>(&entry.key);
    // Assigning `__proto__` changes the prototype instead of adding a property.
    if (key == nullptr || *key == "$type" || *key == "__proto__") {
      return false;
    }
  }
  return true;
}

struct VariantWriter final {
  jsi::Runtime& runtime;

  jsi::Value operator()(const GodotVariant::Components& components) const {
    const double* input = components.values.data();
    return writeComponents(runtime, components.type, input);
  }

  jsi::Value operator()(const GodotVariant::Name& name) const {
    jsi::Object object = createTagged(runtime, name.type);
    setField(runtime, object, "value", jsi::String::createFromUtf8(runtime, name.value));
    return object;
  }

  jsi::Value operator()(const GodotVariant::ResourceId& resource) const {
    jsi::Object object = createTagged(runtime, T::RID);
    setField(runtime, object, "id", jsi::BigInt::fromUint64(runtime, resource.id));
    return object;
  }

  jsi::Value operator()(const GodotVariant::Member& member) const {
    jsi::Object object = createTagged(runtime, member.type);
    setField(runtime, object, "object", JSIConverter<std::shared_ptr<HybridGodotObjectSpec>>::toJSI(runtime, member.object));
    setField(runtime, object, member.type == T::CALLABLE ? "method" : "signal", jsi::String::createFromUtf8(runtime, member.name));
    return object;
  }

  jsi::Value operator()(const GodotVariant::PackedNumbers& packed) const {
    jsi::Object object = createTagged(runtime, packed.type);
    setField(runtime, object, "buffer", JSIConverter<ArrayBuffer>::toJSI(runtime, packed.buffer));
    return object;
  }

  jsi::Value operator()(const GodotVariant::PackedStrings& packed) const {
    jsi::Object object = createTagged(runtime, T::PACKEDSTRINGARRAY);
    setField(runtime, object, "values", JSIConverter<std::vector<std::string>>::toJSI(runtime, packed.values));
    return object;
  }

  jsi::Value operator()(const std::shared_ptr<const GodotArray>& array) const {
    return JSIConverter<std::vector<GodotValue>>::toJSI(runtime, array->values);
  }

  jsi::Value operator()(const std::shared_ptr<const GodotDictionary>& dictionary) const {
    if (hasPlainKeys(*dictionary)) {
      jsi::Object object(runtime);
      for (const GodotDictionary::Entry& entry : dictionary->entries) {
        // Not cached by PropNameIDCache, which never evicts and would grow with every key a game uses.
        const jsi::PropNameID key = jsi::PropNameID::forUtf8(runtime, std::get<std::string>(entry.key));
        object.setProperty(runtime, key, JSIConverter<GodotValue>::toJSI(runtime, entry.value));
      }
      return object;
    }
    jsi::Array entries(runtime, dictionary->entries.size());
    for (size_t i = 0; i < dictionary->entries.size(); i++) {
      jsi::Object entry(runtime);
      setField(runtime, entry, "key", JSIConverter<GodotValue>::toJSI(runtime, dictionary->entries[i].key));
      setField(runtime, entry, "value", JSIConverter<GodotValue>::toJSI(runtime, dictionary->entries[i].value));
      entries.setValueAtIndex(runtime, i, entry);
    }
    jsi::Object object = createTagged(runtime, T::DICTIONARY);
    object.setProperty(runtime, PropNameIDCache::get(runtime, "entries"), entries);
    return object;
  }

  jsi::Value operator()(const std::shared_ptr<const GodotFunction>& function) const {
    return JSIConverter<decltype(GodotFunction::callback)>::toJSI(runtime, function->callback);
  }
};

} // namespace

} // namespace margelo::nitro::nitrouigodot

namespace margelo::nitro {

using namespace margelo::nitro::nitrouigodot;

GodotVariant JSIConverter<GodotVariant>::fromJSI(jsi::Runtime& runtime, const jsi::Value& arg) {
  return readVariant(runtime, arg.asObject(runtime), 0);
}

jsi::Value JSIConverter<GodotVariant>::toJSI(jsi::Runtime& runtime, const GodotVariant& arg) {
  return std::visit(VariantWriter{runtime}, arg.storage());
}

bool JSIConverter<GodotVariant>::canConvert(jsi::Runtime& runtime, const jsi::Value& value) {
  if (!value.isObject()) {
    return false;
  }
  const jsi::Object object = value.getObject(runtime);
  if (object.isArray(runtime) || object.isFunction(runtime)) {
    return true;
  }
  if (!isPlainObject(runtime, object)) {
    // An ArrayBuffer or a HybridObject, which are separate members of GodotValue.
    return false;
  }
  const jsi::Value tag = getField(runtime, object, "$type");
  return tag.isUndefined() || parseTag(runtime, tag).has_value();
}

} // namespace margelo::nitro
