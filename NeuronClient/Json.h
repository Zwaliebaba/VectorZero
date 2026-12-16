#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace NeuronClient
{

// A small JSON reader of our own (R14, ADR-077), for the JSON chunk of a model's glTF file: portable, with no Windows in
// it, so that the Linux preview and the tests read the same. RFC 8259 text, UTF-8; a number is held as a double, with
// whether its text was an integer; an object keeps its members in the order written.

enum class JsonKind : std::uint8_t
{
  Null,
  Boolean,
  Number,
  String,
  Array,
  Object
};

/// One value. A public aggregate: an array's items are in items, an object's members in keys and items alike.
struct JsonValue
{
  JsonKind kind = JsonKind::Null;
  bool boolean = false;
  double number = 0.0;
  bool integer = false; // a number written with no fraction and no exponent
  std::string text;     // a string's characters, UTF-8
  std::vector<std::string> keys;
  std::vector<JsonValue> items;

  /// The member _key of an object, or nothing when this is not an object or has none.
  [[nodiscard]] const JsonValue* Find(std::string_view _key) const noexcept;
  /// The number as an index or a count: a non-negative integer, or nothing.
  [[nodiscard]] std::optional<std::size_t> Size() const noexcept;
};

/// Why a text was refused: the byte where, and what is wrong there.
struct JsonFault
{
  std::size_t offset = 0;
  std::string message;
};

/// The deepest nesting of arrays and objects read.
inline constexpr std::size_t JSON_DEPTH = 64;

/// Reads _text, one JSON value with blanks round it, into _outValue.
[[nodiscard]] std::optional<JsonFault> ParseJson(std::string_view _text, JsonValue& _outValue);

} // namespace NeuronClient
