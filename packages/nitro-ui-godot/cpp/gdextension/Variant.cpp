#include "Variant.hpp"
#include <cstring>
#include <stdexcept>

namespace margelo::nitro::nitrouigodot {

namespace {

std::string typeName(int32_t type) {
  return variantTypeName(static_cast<GodotVariantTypeName>(type));
}

std::string describeCallError(const GDExtensionCallError& error, std::span<const GDExtensionConstVariantPtr> arguments) {
  switch (error.error) {
    case GDEXTENSION_CALL_ERROR_INVALID_METHOD:
      return "there is no such method.";
    case GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT: {
      const auto index = static_cast<size_t>(error.argument);
      const std::string actual = index < arguments.size() ? typeName(godot().variantGetType(arguments[index])) : "another type";
      return "argument " + std::to_string(error.argument) + " must be " + typeName(error.expected) + ", but is " + actual + ".";
    }
    case GDEXTENSION_CALL_ERROR_TOO_MANY_ARGUMENTS:
      return "it takes at most " + std::to_string(error.expected) + " arguments, but got " + std::to_string(arguments.size()) + ".";
    case GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS:
      return "it takes at least " + std::to_string(error.expected) + " arguments, but got " + std::to_string(arguments.size()) + ".";
    case GDEXTENSION_CALL_ERROR_INSTANCE_IS_NULL:
      return "the object is null or was freed.";
    case GDEXTENSION_CALL_ERROR_METHOD_NOT_CONST:
      return "the method is not const.";
    default:
      return "unknown error.";
  }
}

std::vector<GDExtensionConstVariantPtr> toPointers(std::span<const Variant> arguments) {
  std::vector<GDExtensionConstVariantPtr> pointers;
  pointers.reserve(arguments.size());
  for (const Variant& argument : arguments) {
    pointers.push_back(argument.ptr());
  }
  return pointers;
}

} // namespace

// BuiltinValue

BuiltinValue::BuiltinValue(const Variant& variant) : _type(variant.type()) {
  const auto copy = godot().typeFromVariant[_type];
  if (copy == nullptr) [[unlikely]] {
    throw std::invalid_argument("Nil has no built-in value.");
  }
  // Godot declares the source as mutable, but only reads it.
  copy(_storage, const_cast<GDExtensionVariantPtr>(variant.ptr()));
}

BuiltinValue::BuiltinValue(BuiltinValue&& other) noexcept : _type(other._type) {
  std::memcpy(_storage, other._storage, sizeof(_storage));
  other._type = GDEXTENSION_VARIANT_TYPE_NIL;
}

BuiltinValue::~BuiltinValue() {
  if (const auto destroy = godot().destructor[_type]) {
    destroy(_storage);
  }
}

BuiltinValue BuiltinValue::string(std::string_view utf8) {
  BuiltinValue value(GDEXTENSION_VARIANT_TYPE_STRING);
  godot().stringNew(value._storage, utf8.data(), static_cast<GDExtensionInt>(utf8.size()));
  return value;
}

BuiltinValue BuiltinValue::stringName(std::string_view utf8) {
  BuiltinValue value(GDEXTENSION_VARIANT_TYPE_STRING_NAME);
  godot().stringNameNew(value._storage, utf8.data(), static_cast<GDExtensionInt>(utf8.size()));
  return value;
}

// Variant

Variant::Variant() {
  godot().variantNewNil(_storage);
}

Variant::Variant(bool value) {
  GDExtensionBool native = value ? 1 : 0;
  godot().variantFromType[GDEXTENSION_VARIANT_TYPE_BOOL](_storage, &native);
}

Variant::Variant(int64_t value) {
  godot().variantFromType[GDEXTENSION_VARIANT_TYPE_INT](_storage, &value);
}

Variant::Variant(double value) {
  godot().variantFromType[GDEXTENSION_VARIANT_TYPE_FLOAT](_storage, &value);
}

Variant::Variant(std::string_view value) {
  BuiltinValue string = BuiltinValue::string(value);
  godot().variantFromType[GDEXTENSION_VARIANT_TYPE_STRING](_storage, string.ptr());
}

Variant::Variant(const Variant& other) {
  godot().variantNewCopy(_storage, other._storage);
}

Variant::Variant(Variant&& other) noexcept {
  std::memcpy(_storage, other._storage, sizeof(_storage));
  godot().variantNewNil(other._storage);
}

Variant& Variant::operator=(const Variant& other) {
  if (this != &other) {
    *this = Variant(other);
  }
  return *this;
}

Variant& Variant::operator=(Variant&& other) noexcept {
  if (this != &other) {
    std::byte previous[sizeof(_storage)];
    std::memcpy(previous, _storage, sizeof(_storage));
    std::memcpy(_storage, other._storage, sizeof(_storage));
    std::memcpy(other._storage, previous, sizeof(_storage));
  }
  return *this;
}

Variant::~Variant() {
  godot().variantDestroy(_storage);
}

Variant Variant::copyOf(GDExtensionConstVariantPtr variant) {
  Variant copy;
  godot().variantNewCopy(copy._storage, variant);
  return copy;
}

Variant Variant::fromType(GDExtensionVariantType type, GDExtensionConstTypePtr value) {
  Variant variant;
  godot().variantFromType[type](variant._storage, const_cast<GDExtensionTypePtr>(value));
  return variant;
}

Variant Variant::fromObject(GDExtensionObjectPtr object) {
  return fromType(GDEXTENSION_VARIANT_TYPE_OBJECT, &object);
}

Variant Variant::construct(GDExtensionVariantType type, std::initializer_list<Variant> arguments) {
  const std::vector<GDExtensionConstVariantPtr> pointers = toPointers({arguments.begin(), arguments.size()});
  GDExtensionCallError error{};
  Variant variant;
  godot().variantConstruct(type, variant._storage, pointers.data(), static_cast<int32_t>(pointers.size()), &error);
  if (error.error != GDEXTENSION_CALL_OK) [[unlikely]] {
    throw std::invalid_argument("Cannot create a " + typeName(type) + ": " + describeCallError(error, pointers));
  }
  return variant;
}

Variant Variant::vector2(double x, double y) {
  return construct(GDEXTENSION_VARIANT_TYPE_VECTOR2, {x, y});
}

Variant Variant::vector2i(int32_t x, int32_t y) {
  const int32_t components[] = {x, y};
  return fromType(GDEXTENSION_VARIANT_TYPE_VECTOR2I, components);
}

Variant Variant::stringName(std::string_view value) {
  const BuiltinValue name = BuiltinValue::stringName(value);
  return fromType(GDEXTENSION_VARIANT_TYPE_STRING_NAME, name.ptr());
}

GDExtensionVariantType Variant::type() const {
  return godot().variantGetType(_storage);
}

GDExtensionTypePtr Variant::internalPointer() {
  return godot().internalPointer[type()](_storage);
}

bool Variant::toBool() const {
  if (type() != GDEXTENSION_VARIANT_TYPE_BOOL) {
    return toInt() != 0;
  }
  GDExtensionBool value = 0;
  godot().typeFromVariant[GDEXTENSION_VARIANT_TYPE_BOOL](&value, const_cast<std::byte*>(_storage));
  return value != 0;
}

int64_t Variant::toInt() const {
  if (type() == GDEXTENSION_VARIANT_TYPE_FLOAT) {
    return static_cast<int64_t>(toDouble());
  }
  int64_t value = 0;
  if (type() == GDEXTENSION_VARIANT_TYPE_INT) {
    godot().typeFromVariant[GDEXTENSION_VARIANT_TYPE_INT](&value, const_cast<std::byte*>(_storage));
  }
  return value;
}

double Variant::toDouble() const {
  if (type() != GDEXTENSION_VARIANT_TYPE_FLOAT) {
    return static_cast<double>(toInt());
  }
  double value = 0;
  godot().typeFromVariant[GDEXTENSION_VARIANT_TYPE_FLOAT](&value, const_cast<std::byte*>(_storage));
  return value;
}

std::string Variant::toString() const {
  BuiltinValue string = BuiltinValue::string("");
  godot().variantStringify(_storage, string.ptr());
  return toUtf8(string.ptr());
}

uint64_t Variant::objectId() const {
  if (type() != GDEXTENSION_VARIANT_TYPE_OBJECT) {
    return 0;
  }
  const uint64_t id = godot().variantGetObjectInstanceId(_storage);
  return id != 0 && godot().objectGetInstanceFromId(id) != nullptr ? id : 0;
}

GDExtensionObjectPtr Variant::object() const {
  const uint64_t id = objectId();
  return id == 0 ? nullptr : godot().objectGetInstanceFromId(id);
}

Variant Variant::call(std::string_view method, std::span<const Variant> arguments) const {
  const BuiltinValue name = BuiltinValue::stringName(method);
  const std::vector<GDExtensionConstVariantPtr> pointers = toPointers(arguments);
  GDExtensionCallError error{};
  Variant result;
  godot().variantCall(const_cast<std::byte*>(_storage), name.ptr(), pointers.data(), static_cast<GDExtensionInt>(pointers.size()),
                      result._storage, &error);
  if (error.error != GDEXTENSION_CALL_OK) [[unlikely]] {
    throw std::runtime_error("Cannot call `" + std::string(method) + "`: " + describeCallError(error, pointers));
  }
  return result;
}

Variant Variant::call(std::string_view method, std::initializer_list<Variant> arguments) const {
  return call(method, std::span<const Variant>(arguments.begin(), arguments.size()));
}

bool Variant::hasMethod(std::string_view method) const {
  const BuiltinValue name = BuiltinValue::stringName(method);
  return godot().variantHasMethod(_storage, name.ptr()) != 0;
}

Variant Variant::get(std::string_view property) const {
  const BuiltinValue name = BuiltinValue::stringName(property);
  GDExtensionBool valid = 0;
  Variant value;
  godot().variantGetNamed(_storage, name.ptr(), value._storage, &valid);
  if (valid == 0) [[unlikely]] {
    throw std::runtime_error("There is no property `" + std::string(property) + "`.");
  }
  return value;
}

void Variant::set(std::string_view property, const Variant& value) {
  const BuiltinValue name = BuiltinValue::stringName(property);
  GDExtensionBool valid = 0;
  godot().variantSetNamed(_storage, name.ptr(), value._storage, &valid);
  if (valid == 0) [[unlikely]] {
    throw std::runtime_error("Cannot set `" + std::string(property) + "` to a value of type " + typeName(value.type()) +
                             ". The property does not exist, is read-only or has another type.");
  }
}

Variant Variant::at(std::string_view key) const {
  GDExtensionBool valid = 0;
  Variant value;
  godot().variantGetKeyed(_storage, Variant(key)._storage, value._storage, &valid);
  return valid != 0 ? value : Variant();
}

std::vector<Variant> Variant::elements() const {
  if (type() != GDEXTENSION_VARIANT_TYPE_ARRAY) [[unlikely]] {
    throw std::invalid_argument("A " + typeName(type()) + " is not an Array.");
  }
  const BuiltinValue array(*this);
  const int64_t length = call("size").toInt();
  std::vector<Variant> elements;
  elements.reserve(static_cast<size_t>(length));
  for (int64_t i = 0; i < length; i++) {
    elements.push_back(copyOf(godot().arrayAtConst(array.ptr(), i)));
  }
  return elements;
}

void Variant::setKeyed(const Variant& key, const Variant& value) {
  GDExtensionBool valid = 0;
  godot().variantSetKeyed(_storage, key._storage, value._storage, &valid);
  if (valid == 0) [[unlikely]] {
    throw std::runtime_error("Cannot set the key `" + key.toString() + "` of a " + typeName(type()) + ".");
  }
}

// Helpers

std::string toUtf8(GDExtensionConstStringPtr string) {
  const GDExtensionInt length = godot().stringToUtf8(string, nullptr, 0);
  std::string text(static_cast<size_t>(length), '\0');
  godot().stringToUtf8(string, text.data(), length);
  return text;
}

Variant getSingleton(std::string_view name) {
  const BuiltinValue stringName = BuiltinValue::stringName(name);
  GDExtensionObjectPtr object = godot().globalGetSingleton(stringName.ptr());
  return object == nullptr ? Variant() : Variant::fromObject(object);
}

bool isInstanceOf(GDExtensionObjectPtr object, std::string_view className) {
  const BuiltinValue name = BuiltinValue::stringName(className);
  void* tag = godot().classdbGetClassTag(name.ptr());
  return object != nullptr && tag != nullptr && godot().objectCastTo(object, tag) != nullptr;
}

} // namespace margelo::nitro::nitrouigodot
