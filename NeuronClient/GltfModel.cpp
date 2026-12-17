#include "pch.h"

#include "GltfModel.h"

#include "Json.h"
#include "ParallelFor.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <format>
#include <fstream>
#include <map>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace NeuronClient
{

namespace
{

using Matrix = std::array<double, 16>; // column-major, as glTF writes it: row r, column c at 4c + r
using Point = std::array<float, 3>;
using Color = std::array<float, 3>;

/// Milliseconds from _started to now, for the cost of a load (GltfLoadCost).
[[nodiscard]] double MillisecondsSince(std::chrono::steady_clock::time_point _started) noexcept
{
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - _started).count();
}

/// A corner as it is deduplicated: its position, its normal and its material. std::tuple compares floats by ==, so 0 and -0
/// are one key, as they are in the Python mirror's dictionary; every value is finite, as the reader refuses any other.
using CornerKey = std::tuple<float, float, float, float, float, float, float, float, float, float, float, float, std::uint32_t>;

/// A float's bits for a hash, 0 and -0 alike, as == holds them equal.
[[nodiscard]] std::uint32_t HashBits(float _value) noexcept
{
  return _value == 0.0f ? 0u : std::bit_cast<std::uint32_t>(_value);
}
[[nodiscard]] std::uint32_t HashBits(std::uint32_t _value) noexcept
{
  return _value;
}

/// A corner's hash, for the part's corners seen so far (ADR-081): a lookup by hash, where an ordered map of thirteen values
/// a key was the load's dearest step in Debug. Which corners are one vertex, and the vertices' order, are as they were.
struct CornerKeyHash
{
  [[nodiscard]] std::size_t operator()(const CornerKey& _key) const noexcept
  {
    std::uint64_t hash = 0xCBF29CE484222325ULL;
    const auto mix = [&hash](std::uint32_t _bits) { hash = (hash ^ _bits) * 0x100000001B3ULL; };
    std::apply([&mix](const auto&... _values) { (mix(HashBits(_values)), ...); }, _key);
    return static_cast<std::size_t>(hash ^ (hash >> 32));
  }
};

using Uv = std::array<float, 2>;
using Tangent = std::array<float, 4>;

constexpr Matrix IDENTITY = {1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0};
constexpr std::uint32_t GLB_MAGIC = 0x46546C67;
constexpr std::uint32_t JSON_CHUNK = 0x4E4F534A;
constexpr std::uint32_t BIN_CHUNK = 0x004E4942;
constexpr std::size_t GLB_HEADER_BYTES = 12;
constexpr std::size_t CHUNK_HEADER_BYTES = 8;
constexpr double COMPONENT_FLOAT = 5126.0;
constexpr double COMPONENT_U8 = 5121.0;
constexpr double COMPONENT_U16 = 5123.0;
constexpr double COMPONENT_U32 = 5125.0;
constexpr double MODE_TRIANGLES = 4.0;

[[nodiscard]] GltfFault Fault(std::string _where, std::string _message)
{
  return GltfFault{std::move(_where), std::move(_message), std::nullopt};
}

[[nodiscard]] std::uint32_t U32At(std::span<const std::byte> _bytes, std::size_t _offset) noexcept
{
  std::uint32_t value = 0;
  std::memcpy(&value, _bytes.data() + _offset, sizeof(value));
  return value;
}

[[nodiscard]] bool IsNumber(const JsonValue* _value) noexcept
{
  return _value != nullptr && _value->kind == JsonKind::Number;
}

/// _value is an array of _count numbers.
[[nodiscard]] bool Numbers(const JsonValue* _value, std::size_t _count) noexcept
{
  return _value != nullptr && _value->kind == JsonKind::Array && _value->items.size() == _count &&
         std::ranges::all_of(_value->items, [](const JsonValue& _item) { return _item.kind == JsonKind::Number; });
}

[[nodiscard]] std::string Path(std::string_view _array, std::size_t _at)
{
  return std::format("{}[{}]", _array, _at);
}

[[nodiscard]] std::string Quoted(const JsonValue* _value)
{
  if (_value == nullptr)
  {
    return "nothing";
  }
  if (_value->kind == JsonKind::String)
  {
    return std::format("'{}'", _value->text);
  }
  if (_value->kind == JsonKind::Number)
  {
    return std::format("{}", _value->number);
  }
  return "a value";
}

/// _value as an index into a list of _count, or a fault at _where.
[[nodiscard]] std::optional<GltfFault> Index(const JsonValue* _value, std::size_t _count, const std::string& _where, std::size_t& _outAt)
{
  const std::optional<std::size_t> at = _value != nullptr ? _value->Size() : std::nullopt;
  if (!at.has_value() || *at >= _count)
  {
    return Fault(_where, std::format("{} names none of the {} there are", Quoted(_value), _count));
  }
  _outAt = *at;
  return std::nullopt;
}

[[nodiscard]] Matrix Multiply(const Matrix& _a, const Matrix& _b) noexcept
{
  Matrix product = {};
  for (std::size_t column = 0; column < 4; ++column)
  {
    for (std::size_t row = 0; row < 4; ++row)
    {
      double sum = 0.0;
      for (std::size_t k = 0; k < 4; ++k)
      {
        sum += _a[4 * k + row] * _b[4 * column + k];
      }
      product[4 * column + row] = sum;
    }
  }
  return product;
}

[[nodiscard]] std::optional<GltfFault> LocalMatrix(const JsonValue& _node, const std::string& _where, Matrix& _outMatrix)
{
  if (const JsonValue* matrix = _node.Find("matrix"))
  {
    if (!Numbers(matrix, 16))
    {
      return Fault(_where + ".matrix", "a matrix is sixteen numbers");
    }
    for (std::size_t at = 0; at < 16; ++at)
    {
      _outMatrix[at] = matrix->items[at].number;
    }
    return std::nullopt;
  }
  const JsonValue* translation = _node.Find("translation");
  const JsonValue* rotation = _node.Find("rotation");
  const JsonValue* scale = _node.Find("scale");
  if (translation == nullptr && rotation == nullptr && scale == nullptr)
  {
    _outMatrix = IDENTITY;
    return std::nullopt;
  }
  if ((translation != nullptr && !Numbers(translation, 3)) || (rotation != nullptr && !Numbers(rotation, 4)) ||
      (scale != nullptr && !Numbers(scale, 3)))
  {
    return Fault(_where, "translation, rotation and scale are three, four and three numbers");
  }
  const auto at = [](const JsonValue* _array, std::size_t _index, double _default)
  { return _array != nullptr ? _array->items[_index].number : _default; };
  const double x = at(rotation, 0, 0.0);
  const double y = at(rotation, 1, 0.0);
  const double z = at(rotation, 2, 0.0);
  const double w = at(rotation, 3, 1.0);
  const std::array<double, 9> turn = {1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y + z * w),       2.0 * (x * z - y * w),
                                      2.0 * (x * y - z * w),       1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z + x * w),
                                      2.0 * (x * z + y * w),       2.0 * (y * z - x * w),       1.0 - 2.0 * (x * x + y * y)};
  _outMatrix = {};
  for (std::size_t column = 0; column < 3; ++column)
  {
    for (std::size_t row = 0; row < 3; ++row)
    {
      _outMatrix[4 * column + row] = turn[3 * column + row] * at(scale, column, 1.0);
    }
  }
  _outMatrix[12] = at(translation, 0, 0.0);
  _outMatrix[13] = at(translation, 1, 0.0);
  _outMatrix[14] = at(translation, 2, 0.0);
  _outMatrix[15] = 1.0;
  return std::nullopt;
}

/// The upper 3x3's cofactors, row-major, and its determinant: the inverse transpose is the cofactors over it.
[[nodiscard]] double Cofactors(const Matrix& _m, std::array<std::array<double, 3>, 3>& _outCofactors) noexcept
{
  const auto a = [&](std::size_t _row, std::size_t _column) { return _m[4 * _column + _row]; };
  for (std::size_t row = 0; row < 3; ++row)
  {
    for (std::size_t column = 0; column < 3; ++column)
    {
      const std::size_t r1 = (row + 1) % 3;
      const std::size_t r2 = (row + 2) % 3;
      const std::size_t c1 = (column + 1) % 3;
      const std::size_t c2 = (column + 2) % 3;
      _outCofactors[row][column] = a(r1, c1) * a(r2, c2) - a(r1, c2) * a(r2, c1);
    }
  }
  return a(0, 0) * _outCofactors[0][0] + a(0, 1) * _outCofactors[0][1] + a(0, 2) * _outCofactors[0][2];
}

[[nodiscard]] double Length(double _x, double _y, double _z) noexcept
{
  return std::sqrt(_x * _x + _y * _y + _z * _z);
}

[[nodiscard]] bool Degenerate(const Point& _a, const Point& _b, const Point& _c) noexcept
{
  const double ux = static_cast<double>(_b[0]) - _a[0];
  const double uy = static_cast<double>(_b[1]) - _a[1];
  const double uz = static_cast<double>(_b[2]) - _a[2];
  const double vx = static_cast<double>(_c[0]) - _a[0];
  const double vy = static_cast<double>(_c[1]) - _a[1];
  const double vz = static_cast<double>(_c[2]) - _a[2];
  const double cx = uy * vz - uz * vy;
  const double cy = uz * vx - ux * vz;
  const double cz = ux * vy - uy * vx;
  return cx * cx + cy * cy + cz * cz <= MODEL_DEGENERATE_CROSS_SQUARED;
}

/// The triangle's Newell normal, made unit; nothing when it has none.
[[nodiscard]] std::optional<Point> FlatNormal(const std::array<Point, 3>& _points) noexcept
{
  double nx = 0.0;
  double ny = 0.0;
  double nz = 0.0;
  for (std::size_t at = 0; at < 3; ++at)
  {
    const Point& current = _points[at];
    const Point& next = _points[(at + 1) % 3];
    const double cx = current[0];
    const double cy = current[1];
    const double cz = current[2];
    const double qx = next[0];
    const double qy = next[1];
    const double qz = next[2];
    nx += (cy - qy) * (cz + qz);
    ny += (cz - qz) * (cx + qx);
    nz += (cx - qx) * (cy + qy);
  }
  const double length = Length(nx, ny, nz);
  if (length == 0.0 || !std::isfinite(length))
  {
    return std::nullopt;
  }
  return Point{static_cast<float>(nx / length), static_cast<float>(ny / length), static_cast<float>(nz / length)};
}

/// The parsed document and its BIN chunk, with the arrays a part is read from.
struct Document
{
  JsonValue json;
  std::span<const std::byte> binary;
  std::size_t bufferBytes = 0;
  const JsonValue* views = nullptr;
  const JsonValue* accessors = nullptr;
  const JsonValue* meshes = nullptr;
  const JsonValue* materials = nullptr;
  const JsonValue* nodes = nullptr;
  const JsonValue* scenes = nullptr;
  const JsonValue* textures = nullptr;
  const JsonValue* images = nullptr;
  const JsonValue* samplers = nullptr;
};

[[nodiscard]] std::size_t CountOf(const JsonValue* _array) noexcept
{
  return _array != nullptr ? _array->items.size() : 0;
}

[[nodiscard]] std::optional<GltfFault> ReadContainer(std::span<const std::byte> _bytes, Document& _document)
{
  if (_bytes.size() < GLB_HEADER_BYTES)
  {
    return Fault("the container", "shorter than a GLB header");
  }
  if (U32At(_bytes, 0) != GLB_MAGIC)
  {
    return Fault("the container", "not a GLB file: no \"glTF\" magic");
  }
  if (const std::uint32_t version = U32At(_bytes, 4); version != 2)
  {
    return Fault("the container", std::format("GLB version {}; only 2 is read", version));
  }
  if (const std::uint32_t length = U32At(_bytes, 8); length != _bytes.size())
  {
    return Fault("the container", std::format("the header says {} bytes and the file has {}", length, _bytes.size()));
  }
  std::size_t offset = GLB_HEADER_BYTES;
  bool haveJson = false;
  bool haveBinary = false;
  while (offset < _bytes.size())
  {
    if (offset + CHUNK_HEADER_BYTES > _bytes.size())
    {
      return Fault("the container", "a chunk header runs past the end");
    }
    const std::size_t size = U32At(_bytes, offset);
    const std::uint32_t kind = U32At(_bytes, offset + 4);
    const std::size_t start = offset + CHUNK_HEADER_BYTES;
    if (size > _bytes.size() - start)
    {
      return Fault("the container", "a chunk runs past the end");
    }
    if (!haveJson)
    {
      if (kind != JSON_CHUNK)
      {
        return Fault("the container", "the first chunk is not JSON");
      }
      const std::string_view text(reinterpret_cast<const char*>(_bytes.data() + start), size);
      if (std::optional<JsonFault> fault = ParseJson(text, _document.json))
      {
        return Fault("the JSON chunk", std::format("not JSON at byte {}: {}", fault->offset, fault->message));
      }
      haveJson = true;
    }
    else if (kind == BIN_CHUNK && !haveBinary)
    {
      _document.binary = _bytes.subspan(start, size);
      haveBinary = true;
    }
    offset = start + size;
  }
  if (!haveJson)
  {
    return Fault("the container", "no JSON chunk");
  }
  if (_document.json.kind != JsonKind::Object)
  {
    return Fault("the JSON chunk", "not an object");
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> ArrayOf(const JsonValue& _json, std::string_view _key, const JsonValue*& _outArray)
{
  _outArray = _json.Find(_key);
  if (_outArray == nullptr)
  {
    return std::nullopt;
  }
  const bool objects = _outArray->kind == JsonKind::Array &&
                       std::ranges::all_of(_outArray->items, [](const JsonValue& _item) { return _item.kind == JsonKind::Object; });
  if (!objects)
  {
    return Fault(std::string(_key), "not an array of objects");
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> ReadDocument(std::span<const std::byte> _bytes, Document& _document)
{
  if (auto fault = ReadContainer(_bytes, _document))
  {
    return fault;
  }
  const JsonValue& json = _document.json;
  if (const JsonValue* required = json.Find("extensionsRequired");
      required != nullptr && !(required->kind == JsonKind::Array && required->items.empty()) && required->kind != JsonKind::Null)
  {
    std::string names;
    for (const JsonValue& item : required->items)
    {
      names += names.empty() ? Quoted(&item) : ", " + Quoted(&item);
    }
    return Fault("extensionsRequired", std::format("[{}]: no extension is supported", names));
  }
  const JsonValue* buffers = nullptr;
  for (const auto& [key, target] : {std::pair<std::string_view, const JsonValue**>{"buffers", &buffers},
                                    {"bufferViews", &_document.views},
                                    {"accessors", &_document.accessors},
                                    {"meshes", &_document.meshes},
                                    {"materials", &_document.materials},
                                    {"nodes", &_document.nodes},
                                    {"scenes", &_document.scenes},
                                    {"textures", &_document.textures},
                                    {"images", &_document.images},
                                    {"samplers", &_document.samplers}})
  {
    if (auto fault = ArrayOf(json, key, *target))
    {
      return fault;
    }
  }
  for (std::size_t at = 0; at < CountOf(buffers); ++at)
  {
    const JsonValue& buffer = buffers->items[at];
    if (buffer.Find("uri") != nullptr)
    {
      return Fault(Path("buffers", at) + ".uri", "an external buffer: a part is one .glb, its data in its BIN chunk");
    }
    if (at > 0)
    {
      return Fault(Path("buffers", at), "a GLB has one BIN chunk, which is buffer 0");
    }
    const JsonValue* length = buffer.Find("byteLength");
    const std::optional<std::size_t> bytes = length != nullptr ? length->Size() : std::nullopt;
    if (_document.binary.empty() || !bytes.has_value() || *bytes > _document.binary.size())
    {
      return Fault(Path("buffers", at) + ".byteLength", "more than the BIN chunk holds");
    }
    _document.bufferBytes = *bytes;
  }
  return std::nullopt;
}

/// Where an accessor's elements lie in the BIN chunk.
struct Span
{
  std::size_t base = 0;
  std::size_t stride = 0;
  std::size_t count = 0;
};

/// The accessor _at, of the component type and element type given, each element _size bytes.
[[nodiscard]] std::optional<GltfFault> Locate(const Document& _document, std::size_t _at, std::span<const double> _componentTypes,
                                              std::string_view _type, std::size_t& _outSize, Span& _outSpan)
{
  const std::string where = Path("accessors", _at);
  const JsonValue& accessor = _document.accessors->items[_at];
  if (accessor.Find("sparse") != nullptr)
  {
    return Fault(where + ".sparse", "a sparse accessor");
  }
  const JsonValue* componentType = accessor.Find("componentType");
  const JsonValue* type = accessor.Find("type");
  const bool known = IsNumber(componentType) && std::ranges::find(_componentTypes, componentType->number) != _componentTypes.end() &&
                     type != nullptr && type->kind == JsonKind::String && type->text == _type;
  if (!known)
  {
    return Fault(where, std::format("componentType {} and type {} are not read here", Quoted(componentType), Quoted(type)));
  }
  const double component = componentType->number;
  const std::size_t components = _type == "VEC2" ? 2 : _type == "VEC3" ? 3 : _type == "VEC4" ? 4 : 1;
  _outSize = components * (component == COMPONENT_FLOAT || component == COMPONENT_U32 ? 4 : component == COMPONENT_U16 ? 2 : 1);
  const JsonValue* count = accessor.Find("count");
  const std::optional<std::size_t> elements = count != nullptr ? count->Size() : std::nullopt;
  if (!elements.has_value() || *elements < 1)
  {
    return Fault(where + ".count", "not a count");
  }
  const JsonValue* viewIndex = accessor.Find("bufferView");
  if (viewIndex == nullptr)
  {
    return Fault(where, "has no bufferView");
  }
  std::size_t viewAt = 0;
  if (auto fault = Index(viewIndex, CountOf(_document.views), where + ".bufferView", viewAt))
  {
    return fault;
  }
  const JsonValue& view = _document.views->items[viewAt];
  const std::string viewWhere = Path("bufferViews", viewAt);
  const JsonValue* buffer = view.Find("buffer");
  if ((buffer != nullptr && !(IsNumber(buffer) && buffer->number == 0.0)) || _document.binary.empty())
  {
    return Fault(viewWhere + ".buffer", "not buffer 0, the BIN chunk");
  }
  const auto sizeOf = [](const JsonValue& _object, std::string_view _key, std::size_t _default) -> std::optional<std::size_t>
  {
    const JsonValue* value = _object.Find(_key);
    return value != nullptr ? value->Size() : std::optional<std::size_t>{_default};
  };
  const std::optional<std::size_t> viewOffset = sizeOf(view, "byteOffset", 0);
  const std::optional<std::size_t> viewLength = sizeOf(view, "byteLength", 0);
  const std::optional<std::size_t> stride = sizeOf(view, "byteStride", _outSize);
  const std::optional<std::size_t> offset = sizeOf(accessor, "byteOffset", 0);
  if (!viewOffset.has_value() || !viewLength.has_value() || !stride.has_value() || !offset.has_value() || *stride < _outSize)
  {
    return Fault(viewWhere, "byteOffset, byteLength or byteStride is not a size");
  }
  // Each term is below 2^53, so the sums cannot wrap.
  if (*viewOffset + *viewLength > _document.bufferBytes || *offset + *stride * (*elements - 1) + _outSize > *viewLength)
  {
    return Fault(where, "runs past its bufferView or its buffer");
  }
  _outSpan = {*viewOffset + *offset, *stride, *elements};
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> ReadPoints(const Document& _document, std::size_t _at, std::vector<Point>& _outPoints)
{
  constexpr std::array<double, 1> FLOATS = {COMPONENT_FLOAT};
  std::size_t size = 0;
  Span span;
  if (auto fault = Locate(_document, _at, FLOATS, "VEC3", size, span))
  {
    return fault;
  }
  _outPoints.resize(span.count);
  for (std::size_t element = 0; element < span.count; ++element)
  {
    std::memcpy(_outPoints[element].data(), _document.binary.data() + span.base + span.stride * element, sizeof(Point));
  }
  return std::nullopt;
}

/// The accessor _at as float32 elements of N components: a texture's coordinates (VEC2) or a tangent (VEC4).
template <std::size_t N>
[[nodiscard]] std::optional<GltfFault> ReadFloats(const Document& _document, std::size_t _at, std::string_view _type,
                                                  std::vector<std::array<float, N>>& _outValues)
{
  constexpr std::array<double, 1> FLOATS = {COMPONENT_FLOAT};
  std::size_t size = 0;
  Span span;
  if (auto fault = Locate(_document, _at, FLOATS, _type, size, span))
  {
    return fault;
  }
  _outValues.resize(span.count);
  for (std::size_t element = 0; element < span.count; ++element)
  {
    std::memcpy(_outValues[element].data(), _document.binary.data() + span.base + span.stride * element, sizeof(std::array<float, N>));
    if (!std::ranges::all_of(_outValues[element], [](float _value) { return std::isfinite(_value); }))
    {
      return Fault(Path("accessors", _at), "a value that is not finite");
    }
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> ReadIndices(const Document& _document, std::size_t _at, std::vector<std::uint32_t>& _outIndices)
{
  constexpr std::array<double, 3> INTEGERS = {COMPONENT_U8, COMPONENT_U16, COMPONENT_U32};
  std::size_t size = 0;
  Span span;
  if (auto fault = Locate(_document, _at, INTEGERS, "SCALAR", size, span))
  {
    return fault;
  }
  _outIndices.resize(span.count);
  for (std::size_t element = 0; element < span.count; ++element)
  {
    const std::byte* at = _document.binary.data() + span.base + span.stride * element;
    std::uint32_t value = 0;
    if (size == 1)
    {
      value = std::to_integer<std::uint32_t>(*at);
    }
    else if (size == 2)
    {
      std::uint16_t narrow = 0;
      std::memcpy(&narrow, at, sizeof(narrow));
      value = narrow;
    }
    else
    {
      std::memcpy(&value, at, sizeof(value));
    }
    _outIndices[element] = value;
  }
  return std::nullopt;
}

/// The material _at: its number, and its colour, or nothing for the glow.
[[nodiscard]] std::optional<GltfFault> MaterialColor(const Document& _document, std::size_t _at, std::uint32_t& _outMaterial,
                                                     std::optional<Color>& _outColor)
{
  const std::string where = Path("materials", _at);
  const JsonValue& material = _document.materials->items[_at];
  const JsonValue* name = material.Find("name");
  const auto found =
    name != nullptr && name->kind == JsonKind::String ? std::ranges::find(MODEL_MATERIAL_NAMES, name->text) : MODEL_MATERIAL_NAMES.end();
  if (found == MODEL_MATERIAL_NAMES.end())
  {
    return Fault(where + ".name", std::format("{} is none of hull panel glass lamp truss accent glow", Quoted(name)));
  }
  _outMaterial = static_cast<std::uint32_t>(found - MODEL_MATERIAL_NAMES.begin());
  _outColor.reset();
  if (_outMaterial == MODEL_MATERIAL_GLOW)
  {
    return std::nullopt;
  }
  const JsonValue* pbr = material.Find("pbrMetallicRoughness");
  if (_outMaterial == MODEL_MATERIAL_LAMP)
  {
    const JsonValue* emissive = material.Find("emissiveFactor");
    if (emissive != nullptr && !Numbers(emissive, 3))
    {
      return Fault(where + ".emissiveFactor", "not three numbers");
    }
    const JsonValue* extensions = material.Find("extensions");
    const JsonValue* extension = extensions != nullptr ? extensions->Find("KHR_materials_emissive_strength") : nullptr;
    const JsonValue* strengthValue = extension != nullptr ? extension->Find("emissiveStrength") : nullptr;
    if (strengthValue != nullptr && !IsNumber(strengthValue))
    {
      return Fault(where + ".extensions.KHR_materials_emissive_strength", "emissiveStrength is not a number");
    }
    const float strength = strengthValue != nullptr ? static_cast<float>(strengthValue->number) : 1.0f;
    Color glow = {};
    for (std::size_t channel = 0; channel < 3; ++channel)
    {
      const float factor = emissive != nullptr ? static_cast<float>(emissive->items[channel].number) : 0.0f;
      glow[channel] = std::min(1.0f, factor * strength);
    }
    if (std::ranges::any_of(glow, [](float _value) { return _value > 0.0f; }))
    {
      _outColor = glow;
      return std::nullopt;
    }
  }
  const JsonValue* factor = pbr != nullptr ? pbr->Find("baseColorFactor") : nullptr;
  if (factor == nullptr && pbr != nullptr && pbr->Find("baseColorTexture") != nullptr)
  {
    return Fault(where + ".pbrMetallicRoughness",
                 "its colour is only a texture, with no baseColorFactor: multiply the image by the colour with a Mix node, "
                 "set to Multiply, so that the factor is written (README section 8)");
  }
  if (factor != nullptr && !Numbers(factor, 4))
  {
    return Fault(where + ".pbrMetallicRoughness.baseColorFactor", "not four numbers");
  }
  Color color = {1.0f, 1.0f, 1.0f};
  for (std::size_t channel = 0; factor != nullptr && channel < 3; ++channel)
  {
    color[channel] = static_cast<float>(factor->items[channel].number);
  }
  _outColor = color;
  return std::nullopt;
}

/// Which images a material takes (ADR-079): a glTF texture's index in each slot it uses, the normal map's scale, and its
/// emission's factor times its strength.
struct MaterialUse
{
  std::array<std::optional<std::size_t>, MODEL_SLOT_COUNT> textures = {};
  float normalScale = 1.0f;
  Color emission = {0.0f, 0.0f, 0.0f};
};

/// A textureInfo at _where: its texture's index. A texture on a coordinate set other than 0, or moved by
/// KHR_texture_transform, is refused.
[[nodiscard]] std::optional<GltfFault> TextureInfo(const Document& _document, const JsonValue& _info, const std::string& _where,
                                                   std::size_t& _outTexture)
{
  if (_info.kind != JsonKind::Object)
  {
    return Fault(_where, "not a textureInfo");
  }
  if (const JsonValue* set = _info.Find("texCoord"); set != nullptr && !(IsNumber(set) && set->number == 0.0))
  {
    return Fault(_where + ".texCoord", std::format("texture coordinates {}: the game reads TEXCOORD_0 alone", Quoted(set)));
  }
  if (const JsonValue* extensions = _info.Find("extensions"); extensions != nullptr && extensions->Find("KHR_texture_transform") != nullptr)
  {
    return Fault(_where + ".extensions", "KHR_texture_transform: the game moves no texture; bake the move into the coordinates");
  }
  return Index(_info.Find("index"), CountOf(_document.textures), _where + ".index", _outTexture);
}

[[nodiscard]] std::optional<GltfFault> MaterialTextures(const Document& _document, std::size_t _at, MaterialUse& _outUse)
{
  _outUse = MaterialUse{};
  const std::string where = Path("materials", _at);
  const JsonValue& material = _document.materials->items[_at];
  const JsonValue* pbr = material.Find("pbrMetallicRoughness");
  const JsonValue* base = pbr != nullptr ? pbr->Find("baseColorTexture") : nullptr;
  const JsonValue* emissive = material.Find("emissiveTexture");
  const JsonValue* normal = material.Find("normalTexture");
  const std::array<std::pair<const JsonValue*, std::string>, MODEL_SLOT_COUNT> infos = {
    {{base, where + ".pbrMetallicRoughness.baseColorTexture"}, {emissive, where + ".emissiveTexture"}, {normal, where + ".normalTexture"}}};
  for (std::size_t slot = 0; slot < MODEL_SLOT_COUNT; ++slot)
  {
    if (infos[slot].first == nullptr)
    {
      continue;
    }
    std::size_t texture = 0;
    if (auto fault = TextureInfo(_document, *infos[slot].first, infos[slot].second, texture))
    {
      return fault;
    }
    _outUse.textures[slot] = texture;
  }
  if (normal != nullptr)
  {
    if (const JsonValue* scale = normal->Find("scale"); scale != nullptr)
    {
      if (!IsNumber(scale) || !std::isfinite(scale->number))
      {
        return Fault(where + ".normalTexture.scale", "not a number");
      }
      _outUse.normalScale = static_cast<float>(scale->number);
    }
  }
  // The emission a texture is multiplied by: its factor, black when none is given as glTF says, times its strength.
  const JsonValue* factor = material.Find("emissiveFactor");
  if (factor != nullptr && !Numbers(factor, 3))
  {
    return Fault(where + ".emissiveFactor", "not three numbers");
  }
  const JsonValue* extensions = material.Find("extensions");
  const JsonValue* extension = extensions != nullptr ? extensions->Find("KHR_materials_emissive_strength") : nullptr;
  const JsonValue* strength = extension != nullptr ? extension->Find("emissiveStrength") : nullptr;
  const double times = IsNumber(strength) ? strength->number : 1.0;
  for (std::size_t channel = 0; factor != nullptr && channel < 3; ++channel)
  {
    _outUse.emission[channel] = static_cast<float>(factor->items[channel].number * times);
  }
  return std::nullopt;
}

[[nodiscard]] bool Agrees(const Color& _a, const Color& _b) noexcept
{
  for (std::size_t channel = 0; channel < 3; ++channel)
  {
    if (std::abs(_a[channel] - _b[channel]) > MODEL_PALETTE_TOLERANCE)
    {
      return false;
    }
  }
  return true;
}

/// One part as read: its vertices and indices from 0, its colours, its points, and what was dropped.
struct ReadPart
{
  std::vector<ModelVertex> vertices;
  std::vector<std::uint32_t> indices;
  std::optional<bool> glow;
  std::size_t dropped = 0;
  std::array<std::optional<Color>, MODEL_SURFACE_COUNT> colors = {};
  std::vector<ModelAttach> attaches;
  std::vector<ModelLight> lights;
  std::unordered_map<CornerKey, std::uint32_t, CornerKeyHash> seen;
  // Its images (ADR-079), material by material: in each slot the glTF texture the material takes, its emission factor and
  // its normal scale; their looks once read; and the images read, by their glTF index, in the order first read.
  std::array<std::array<std::optional<std::size_t>, MODEL_SLOT_COUNT>, MODEL_SURFACE_COUNT> materialTextures = {};
  std::array<std::optional<Color>, MODEL_SURFACE_COUNT> emissions = {};
  std::array<std::optional<float>, MODEL_SURFACE_COUNT> normalScales = {};
  std::array<ModelMaterialLook, MODEL_SURFACE_COUNT> looks = {};
  bool glowTextured = false;
  std::vector<PngImage> images;
  // For each of images, its PNG's bytes within the file, and the table's image it is when the cache knew those bytes, in
  // which case it was not decoded and is empty.
  std::vector<std::span<const std::byte>> pngs;
  std::vector<std::optional<std::uint32_t>> known;
  double tangentMilliseconds = 0.0; // what MakeTangents took, for the startup timeline (ADR-081)
};

constexpr double QUARTER_TURN_RADIANS = 1.5707963267948966;

/// The lights the file defines (KHR_lights_punctual), before any node places one: a part's light shines every way or in a
/// cone, has a colour of 0 to 1 a channel, an intensity of no less than 0 and a range above 0 where it has one.
[[nodiscard]] std::optional<GltfFault> ReadLights(const Document& _document, std::vector<ModelLight>& _outLights)
{
  const JsonValue* extensions = _document.json.Find("extensions");
  const JsonValue* punctual = extensions != nullptr ? extensions->Find("KHR_lights_punctual") : nullptr;
  if (punctual == nullptr)
  {
    return std::nullopt;
  }
  const JsonValue* lights = punctual->Find("lights");
  const std::string base = "extensions.KHR_lights_punctual.lights";
  if (lights == nullptr || lights->kind != JsonKind::Array ||
      !std::ranges::all_of(lights->items, [](const JsonValue& _item) { return _item.kind == JsonKind::Object; }))
  {
    return Fault(base, "not an array of objects");
  }
  _outLights.reserve(lights->items.size());
  for (std::size_t at = 0; at < lights->items.size(); ++at)
  {
    const JsonValue& light = lights->items[at];
    const std::string where = Path(base, at);
    ModelLight read;
    const JsonValue* type = light.Find("type");
    if (type == nullptr || type->kind != JsonKind::String)
    {
      return Fault(where + ".type", "a light names no type");
    }
    if (type->text == "directional")
    {
      return Fault(where + ".type", "a directional light: a part's light is a point or a spot, and the star is the scene's own");
    }
    if (type->text != "point" && type->text != "spot")
    {
      return Fault(where + ".type", std::format("{} is no light this reader knows", Quoted(type)));
    }
    read.kind = type->text == "spot" ? ModelLightKind::Spot : ModelLightKind::Point;
    if (const JsonValue* color = light.Find("color"); color != nullptr)
    {
      if (!Numbers(color, 3) || !std::ranges::all_of(color->items, [](const JsonValue& _item)
                                                     { return std::isfinite(_item.number) && _item.number >= 0.0 && _item.number <= 1.0; }))
      {
        return Fault(where + ".color", "not three numbers from 0 to 1");
      }
      read.color = {static_cast<float>(color->items[0].number), static_cast<float>(color->items[1].number),
                    static_cast<float>(color->items[2].number)};
    }
    if (const JsonValue* intensity = light.Find("intensity"); intensity != nullptr)
    {
      if (!IsNumber(intensity) || !std::isfinite(intensity->number) || intensity->number < 0.0)
      {
        return Fault(where + ".intensity",
                     std::format("{}: a light's intensity is a number of candela, no less than 0", Quoted(intensity)));
      }
      read.intensityCandela = static_cast<float>(intensity->number);
    }
    if (const JsonValue* range = light.Find("range"); range != nullptr)
    {
      if (!IsNumber(range) || !std::isfinite(range->number) || range->number <= 0.0)
      {
        return Fault(where + ".range", std::format("{}: a light's range is a number of metres above 0", Quoted(range)));
      }
      read.rangeMeters = static_cast<float>(range->number);
    }
    if (read.kind == ModelLightKind::Spot)
    {
      const JsonValue* spot = light.Find("spot");
      if (spot == nullptr || spot->kind != JsonKind::Object)
      {
        return Fault(where + ".spot", "a spot light has no cone");
      }
      double inner = 0.0;
      double outer = QUARTER_TURN_RADIANS * 0.5;
      for (const auto& [key, target] : {std::pair<std::string_view, double*>{"innerConeAngle", &inner}, {"outerConeAngle", &outer}})
      {
        if (const JsonValue* angle = spot->Find(key); angle != nullptr)
        {
          if (!IsNumber(angle) || !std::isfinite(angle->number))
          {
            return Fault(std::format("{}.spot.{}", where, key), "not a number");
          }
          *target = angle->number;
        }
      }
      if (inner < 0.0 || inner >= outer || outer > QUARTER_TURN_RADIANS)
      {
        return Fault(where + ".spot", std::format("a cone from {} to {} radians: 0 <= inner < outer <= pi/2", inner, outer));
      }
      read.innerConeRadians = static_cast<float>(inner);
      read.outerConeRadians = static_cast<float>(outer);
    }
    _outLights.push_back(read);
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> MakeUnit(Point& _normal, const std::string& _where)
{
  const double x = _normal[0];
  const double y = _normal[1];
  const double z = _normal[2];
  const double length = Length(x, y, z);
  if (!std::isfinite(length) || length == 0.0)
  {
    return Fault(_where, "a normal of zero length");
  }
  if (std::abs(length - 1.0) > MODEL_UNIT_TOLERANCE)
  {
    _normal = {static_cast<float>(x / length), static_cast<float>(y / length), static_cast<float>(z / length)};
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> AddMesh(const Document& _document, ReadPart& _part, std::size_t _meshAt, const Matrix& _world,
                                               const std::string& _nodeWhere)
{
  const bool identity = _world == IDENTITY;
  std::array<std::array<double, 3>, 3> cofactors = {};
  const double det = Cofactors(_world, cofactors);
  if (!identity && (det == 0.0 || !std::isfinite(det)))
  {
    return Fault(_nodeWhere, "its transform flattens its mesh");
  }
  const bool mirrored = det < 0.0;
  const JsonValue& mesh = _document.meshes->items[_meshAt];
  const JsonValue* primitives = mesh.Find("primitives");
  const std::size_t primitiveCount = primitives != nullptr && primitives->kind == JsonKind::Array ? primitives->items.size() : 0;
  std::vector<Point> positions;
  std::vector<Point> normals;
  std::vector<Uv> uvs;
  std::vector<Tangent> tangents;
  std::vector<std::uint32_t> indices;
  for (std::size_t primitiveAt = 0; primitiveAt < primitiveCount; ++primitiveAt)
  {
    const std::string where = std::format("meshes[{}].primitives[{}]", _meshAt, primitiveAt);
    const JsonValue& primitive = primitives->items[primitiveAt];
    if (const JsonValue* mode = primitive.Find("mode"); mode != nullptr && !(IsNumber(mode) && mode->number == MODE_TRIANGLES))
    {
      return Fault(where + ".mode", std::format("{}: only triangles, mode 4, are read", Quoted(mode)));
    }
    const JsonValue* extensions = primitive.Find("extensions");
    if (extensions != nullptr && extensions->Find("KHR_draco_mesh_compression") != nullptr)
    {
      return Fault(where + ".extensions", "Draco compression: export without it");
    }
    const JsonValue* materialIndex = primitive.Find("material");
    if (materialIndex == nullptr)
    {
      return Fault(where, "has no material");
    }
    std::size_t materialAt = 0;
    if (auto fault = Index(materialIndex, CountOf(_document.materials), where + ".material", materialAt))
    {
      return fault;
    }
    std::uint32_t material = 0;
    std::optional<Color> color;
    if (auto fault = MaterialColor(_document, materialAt, material, color))
    {
      return fault;
    }
    if (color.has_value())
    {
      std::optional<Color>& known = _part.colors[material];
      if (!known.has_value())
      {
        known = color;
      }
      else if (!Agrees(*known, *color))
      {
        return Fault(where + ".material", std::format("{} is given two colours in this part", MODEL_MATERIAL_NAMES[material]));
      }
    }
    MaterialUse use;
    if (auto fault = MaterialTextures(_document, materialAt, use))
    {
      return fault;
    }
    // Each material of a part carries its own images, one a slot, with one emission factor and one normal scale: two
    // primitives of the same material take the same.
    constexpr std::array<std::string_view, MODEL_SLOT_COUNT> SLOT_NAMES = {"base colour", "emission", "normal map"};
    const bool textured = std::ranges::any_of(use.textures, [](const auto& _texture) { return _texture.has_value(); });
    if (textured && material >= MODEL_SURFACE_COUNT)
    {
      _part.glowTextured = true;
    }
    else if (textured)
    {
      const std::string_view name = MODEL_MATERIAL_NAMES[material];
      for (std::size_t slot = 0; slot < MODEL_SLOT_COUNT; ++slot)
      {
        std::optional<std::size_t>& known = _part.materialTextures[material][slot];
        if (known.has_value() && use.textures[slot] != known)
        {
          return Fault(where + ".material", std::format("{} takes two {} images in this part", name, SLOT_NAMES[slot]));
        }
        known = use.textures[slot];
      }
      if (use.textures[static_cast<std::size_t>(ModelSlot::Emission)].has_value())
      {
        std::optional<Color>& known = _part.emissions[material];
        if (known.has_value() && !Agrees(*known, use.emission))
        {
          return Fault(where + ".material", std::format("{} gives its emission image two factors in this part", name));
        }
        known = use.emission;
      }
      if (use.textures[static_cast<std::size_t>(ModelSlot::Normal)].has_value())
      {
        std::optional<float>& known = _part.normalScales[material];
        if (known.has_value() && std::abs(*known - use.normalScale) > MODEL_PALETTE_TOLERANCE)
        {
          return Fault(where + ".material", std::format("{} gives its normal map two scales in this part", name));
        }
        known = use.normalScale;
      }
    }
    const bool normalMapped = use.textures[static_cast<std::size_t>(ModelSlot::Normal)].has_value();
    const JsonValue* attributes = primitive.Find("attributes");
    const JsonValue* positionIndex = attributes != nullptr ? attributes->Find("POSITION") : nullptr;
    if (positionIndex == nullptr)
    {
      return Fault(where + ".attributes", "has no POSITION");
    }
    std::size_t positionAt = 0;
    if (auto fault = Index(positionIndex, CountOf(_document.accessors), where + ".attributes.POSITION", positionAt))
    {
      return fault;
    }
    if (auto fault = ReadPoints(_document, positionAt, positions))
    {
      return fault;
    }
    for (const Point& position : positions)
    {
      if (!std::ranges::all_of(position, [](float _value) { return std::isfinite(_value); }))
      {
        return Fault(Path("accessors", positionAt), "a position that is not finite");
      }
    }
    const JsonValue* normalIndex = attributes->Find("NORMAL");
    normals.clear();
    if (normalIndex != nullptr)
    {
      std::size_t normalAt = 0;
      if (auto fault = Index(normalIndex, CountOf(_document.accessors), where + ".attributes.NORMAL", normalAt))
      {
        return fault;
      }
      if (auto fault = ReadPoints(_document, normalAt, normals))
      {
        return fault;
      }
      if (normals.size() != positions.size())
      {
        return Fault(Path("accessors", normalAt), "NORMAL and POSITION count differently");
      }
    }
    // A texture's coordinates, which a material with an image needs; its tangents, made at load where a normal map has
    // none (MakeTangents).
    uvs.clear();
    tangents.clear();
    if (const JsonValue* uvIndex = attributes->Find("TEXCOORD_0"); uvIndex != nullptr)
    {
      std::size_t uvAt = 0;
      if (auto fault = Index(uvIndex, CountOf(_document.accessors), where + ".attributes.TEXCOORD_0", uvAt))
      {
        return fault;
      }
      if (auto fault = ReadFloats<2>(_document, uvAt, "VEC2", uvs))
      {
        return fault;
      }
      if (uvs.size() != positions.size())
      {
        return Fault(Path("accessors", uvAt), "TEXCOORD_0 and POSITION count differently");
      }
    }
    else if (textured)
    {
      return Fault(where + ".attributes", "its material takes an image and it has no TEXCOORD_0: export it with UVs");
    }
    if (const JsonValue* tangentIndex = attributes->Find("TANGENT"); tangentIndex != nullptr && normalMapped)
    {
      std::size_t tangentAt = 0;
      if (auto fault = Index(tangentIndex, CountOf(_document.accessors), where + ".attributes.TANGENT", tangentAt))
      {
        return fault;
      }
      if (auto fault = ReadFloats<4>(_document, tangentAt, "VEC4", tangents))
      {
        return fault;
      }
      if (tangents.size() != positions.size())
      {
        return Fault(Path("accessors", tangentAt), "TANGENT and POSITION count differently");
      }
    }
    if (const JsonValue* indexIndex = primitive.Find("indices"))
    {
      std::size_t indexAt = 0;
      if (auto fault = Index(indexIndex, CountOf(_document.accessors), where + ".indices", indexAt))
      {
        return fault;
      }
      if (auto fault = ReadIndices(_document, indexAt, indices))
      {
        return fault;
      }
      for (const std::uint32_t index : indices)
      {
        if (index >= positions.size())
        {
          return Fault(Path("accessors", indexAt), std::format("index {} names none of the {} vertices", index, positions.size()));
        }
      }
    }
    else
    {
      indices.resize(positions.size());
      for (std::size_t at = 0; at < indices.size(); ++at)
      {
        indices[at] = static_cast<std::uint32_t>(at);
      }
    }
    if (indices.size() % 3 != 0)
    {
      return Fault(where, std::format("{} corners are not whole triangles", indices.size()));
    }

    // Every vertex the primitive's triangles use, in the part's space, made as it is first used.
    struct Placed
    {
      Point position;
      std::optional<Point> normal;
      Uv uv;
      Tangent tangent;
    };
    std::map<std::uint32_t, Placed> placed;
    std::optional<GltfFault> cornerFault;
    const auto corner = [&](std::uint32_t _index) -> const Placed*
    {
      if (const auto found = placed.find(_index); found != placed.end())
      {
        return &found->second;
      }
      const Point& source = positions[_index];
      Point position = source;
      if (!identity)
      {
        const double x = source[0];
        const double y = source[1];
        const double z = source[2];
        const Matrix& w = _world;
        position = {static_cast<float>(w[0] * x + w[4] * y + w[8] * z + w[12]), static_cast<float>(w[1] * x + w[5] * y + w[9] * z + w[13]),
                    static_cast<float>(w[2] * x + w[6] * y + w[10] * z + w[14])};
      }
      std::optional<Point> normal;
      if (!normals.empty())
      {
        Point given = normals[_index];
        if (identity)
        {
          if (auto fault = MakeUnit(given, where + ".attributes.NORMAL"))
          {
            cornerFault = std::move(fault);
            return nullptr;
          }
        }
        else
        {
          const double nx = given[0];
          const double ny = given[1];
          const double nz = given[2];
          const double tx = (cofactors[0][0] * nx + cofactors[0][1] * ny + cofactors[0][2] * nz) / det;
          const double ty = (cofactors[1][0] * nx + cofactors[1][1] * ny + cofactors[1][2] * nz) / det;
          const double tz = (cofactors[2][0] * nx + cofactors[2][1] * ny + cofactors[2][2] * nz) / det;
          const double length = Length(tx, ty, tz);
          if (length == 0.0 || !std::isfinite(length))
          {
            cornerFault = Fault(where + ".attributes.NORMAL", "a normal of zero length");
            return nullptr;
          }
          given = {static_cast<float>(tx / length), static_cast<float>(ty / length), static_cast<float>(tz / length)};
        }
        normal = given;
      }
      // A tangent turns with the part's points, not by their inverse transpose, and a mirror turns its bitangent; one
      // with no TANGENT has a fourth of 0, which MakeTangents fills, and one with no normal map none at all.
      Tangent tangent = {0.0f, 0.0f, 0.0f, normalMapped ? 0.0f : 1.0f};
      if (!tangents.empty())
      {
        const Tangent& given = tangents[_index];
        const double x = given[0];
        const double y = given[1];
        const double z = given[2];
        const Matrix& w = _world;
        const double tx = identity ? x : w[0] * x + w[4] * y + w[8] * z;
        const double ty = identity ? y : w[1] * x + w[5] * y + w[9] * z;
        const double tz = identity ? z : w[2] * x + w[6] * y + w[10] * z;
        const double length = Length(tx, ty, tz);
        if (length == 0.0 || !std::isfinite(length))
        {
          cornerFault = Fault(where + ".attributes.TANGENT", "a tangent of zero length");
          return nullptr;
        }
        const float sign = given[3] < 0.0f ? -1.0f : 1.0f;
        tangent = {static_cast<float>(tx / length), static_cast<float>(ty / length), static_cast<float>(tz / length),
                   mirrored ? -sign : sign};
      }
      const Uv uv = uvs.empty() ? Uv{} : uvs[_index];
      return &placed.emplace(_index, Placed{position, normal, uv, tangent}).first->second;
    };

    for (std::size_t at = 0; at < indices.size(); at += 3)
    {
      std::array<std::uint32_t, 3> triangle = {indices[at], indices[at + 1], indices[at + 2]};
      if (mirrored)
      {
        std::swap(triangle[1], triangle[2]);
      }
      std::array<Point, 3> points = {};
      std::array<Point, 3> cornerNormals = {};
      std::array<Uv, 3> cornerUvs = {};
      std::array<Tangent, 3> cornerTangents = {};
      for (std::size_t k = 0; k < 3; ++k)
      {
        const Placed* made = corner(triangle[k]);
        if (made == nullptr)
        {
          return cornerFault;
        }
        points[k] = made->position;
        cornerNormals[k] = made->normal.value_or(Point{});
        cornerUvs[k] = made->uv;
        cornerTangents[k] = made->tangent;
      }
      if (Degenerate(points[0], points[1], points[2]))
      {
        ++_part.dropped;
        continue;
      }
      if (normals.empty())
      {
        const std::optional<Point> flat = FlatNormal(points);
        if (!flat.has_value())
        {
          ++_part.dropped;
          continue;
        }
        cornerNormals = {*flat, *flat, *flat};
      }
      const bool glow = material == MODEL_MATERIAL_GLOW;
      if (!_part.glow.has_value())
      {
        _part.glow = glow;
      }
      else if (glow != *_part.glow)
      {
        return Fault(where, "some faces of the part are glow and some are not");
      }
      for (std::size_t k = 0; k < 3; ++k)
      {
        const Point& position = points[k];
        const Point& normal = cornerNormals[k];
        const Uv& uv = cornerUvs[k];
        const Tangent& tangent = cornerTangents[k];
        const CornerKey key = {position[0], position[1], position[2], normal[0],  normal[1],  normal[2], uv[0],
                               uv[1],       tangent[0],  tangent[1],  tangent[2], tangent[3], material};
        const auto [found, added] = _part.seen.try_emplace(key, static_cast<std::uint32_t>(_part.vertices.size()));
        if (added)
        {
          _part.vertices.push_back({position, normal, material, uv, tangent});
        }
        _part.indices.push_back(found->second);
      }
    }
  }
  return std::nullopt;
}

/// The PNG of glTF image _at, its bytes from its bufferView, PNG alone.
[[nodiscard]] std::optional<GltfFault> ImageBytes(const Document& _document, std::size_t _at, std::span<const std::byte>& _outPng)
{
  const std::string where = Path("images", _at);
  const JsonValue& image = _document.images->items[_at];
  if (image.Find("uri") != nullptr)
  {
    return Fault(where + ".uri", "an image in a file of its own: a part's images are PNG inside its .glb (Images: PNG)");
  }
  const JsonValue* type = image.Find("mimeType");
  if (type == nullptr || type->kind != JsonKind::String || type->text != "image/png")
  {
    const std::string named = type != nullptr && type->kind == JsonKind::String ? type->text : std::string("none");
    return Fault(where + ".mimeType", std::format("{}: the game reads PNG alone, not JPEG, WebP or KTX2 (Images: PNG)", named));
  }
  std::size_t viewAt = 0;
  if (auto fault = Index(image.Find("bufferView"), CountOf(_document.views), where + ".bufferView", viewAt))
  {
    return fault;
  }
  const JsonValue& view = _document.views->items[viewAt];
  const JsonValue* offsetValue = view.Find("byteOffset");
  const JsonValue* lengthValue = view.Find("byteLength");
  const std::optional<std::size_t> offset = offsetValue != nullptr ? offsetValue->Size() : std::optional<std::size_t>{0};
  const std::optional<std::size_t> length = lengthValue != nullptr ? lengthValue->Size() : std::nullopt;
  if (!offset.has_value() || !length.has_value() || *offset + *length > _document.bufferBytes)
  {
    return Fault(Path("bufferViews", viewAt), "an image's bytes run past the buffer");
  }
  _outPng = _document.binary.subspan(*offset, *length);
  return std::nullopt;
}

[[nodiscard]] ModelWrap WrapOf(const JsonValue* _mode) noexcept
{
  constexpr double CLAMP = 33'071.0;
  constexpr double MIRROR = 33'648.0;
  if (IsNumber(_mode) && _mode->number == CLAMP)
  {
    return ModelWrap::Clamp;
  }
  return IsNumber(_mode) && _mode->number == MIRROR ? ModelWrap::Mirror : ModelWrap::Repeat;
}

/// Whether _a and _b hold the same bytes: compared with memcmp, which is fast in a Debug build too.
[[nodiscard]] bool SameBytes(std::span<const std::byte> _a, std::span<const std::byte> _b) noexcept
{
  return _a.size() == _b.size() && (_a.empty() || std::memcmp(_a.data(), _b.data(), _a.size()) == 0);
}

/// The part's textures: each slot's image read once, and its sampler's wraps. A texture of KTX2 or WebP is refused. An
/// image whose PNG _images already holds is not decoded; any other is, no larger than MODEL_IMAGE_MOST_PIXELS a side.
/// Without _decode, none is: each is left empty for the caller to decode (LoadInParallel).
[[nodiscard]] std::optional<GltfFault> ReadTextures(const Document& _document, ReadPart& _part, GltfImageCache* _images, bool _decode)
{
  if (_part.glowTextured)
  {
    return Fault("", "a glow part takes no image: the glow is drawn as light added and reads none (ADR-079)");
  }
  std::map<std::size_t, std::uint32_t> read; // a glTF image's index: where it is in _part.images, read once for all
  for (std::size_t at = 0; at < MODEL_SURFACE_COUNT * MODEL_SLOT_COUNT; ++at)
  {
    const std::size_t material = at / MODEL_SLOT_COUNT;
    const std::size_t slot = at % MODEL_SLOT_COUNT;
    ModelMaterialLook& look = _part.looks[material];
    look.emission = _part.emissions[material].value_or(Color{1.0f, 1.0f, 1.0f});
    look.normalScale = _part.normalScales[material].value_or(1.0f);
    const std::optional<std::size_t>& slotTexture = _part.materialTextures[material][slot];
    if (!slotTexture.has_value())
    {
      continue;
    }
    const std::size_t textureAt = *slotTexture;
    const std::string where = Path("textures", textureAt);
    const JsonValue& texture = _document.textures->items[textureAt];
    if (const JsonValue* extensions = texture.Find("extensions"); extensions != nullptr && extensions->kind == JsonKind::Object)
    {
      for (const std::string& name : extensions->keys)
      {
        if (name == "KHR_texture_basisu" || name == "EXT_texture_webp")
        {
          return Fault(where + ".extensions", std::format("{}: the game reads PNG alone, not KTX2 or WebP (Images: PNG)", name));
        }
      }
    }
    std::size_t imageAt = 0;
    if (auto fault = Index(texture.Find("source"), CountOf(_document.images), where + ".source", imageAt))
    {
      return fault;
    }
    if (!read.contains(imageAt))
    {
      std::span<const std::byte> png;
      if (auto fault = ImageBytes(_document, imageAt, png))
      {
        return fault;
      }
      // Another of this part's images with the same bytes is that one.
      const auto twin = std::ranges::find_if(_part.pngs, [&](std::span<const std::byte> _other) { return SameBytes(_other, png); });
      if (twin != _part.pngs.end())
      {
        read.emplace(imageAt, static_cast<std::uint32_t>(twin - _part.pngs.begin()));
      }
      else
      {
        const std::optional<std::uint32_t> known = _images != nullptr ? _images->Find(png) : std::nullopt;
        PngImage image;
        if (!known.has_value() && _decode)
        {
          const auto decodeStarted = std::chrono::steady_clock::now();
          if (auto fault = DecodePng(png, MODEL_IMAGE_MOST_PIXELS, image))
          {
            return Fault(Path("images", imageAt), *fault);
          }
          if (_images != nullptr)
          {
            ++_images->decodes;
            _images->cost.decodeMilliseconds += MillisecondsSince(decodeStarted);
          }
        }
        read.emplace(imageAt, static_cast<std::uint32_t>(_part.images.size()));
        _part.images.push_back(std::move(image));
        _part.pngs.push_back(png);
        _part.known.push_back(known);
      }
    }
    ModelTexture made;
    made.image = read.at(imageAt);
    if (const JsonValue* samplerIndex = texture.Find("sampler"); samplerIndex != nullptr)
    {
      std::size_t samplerAt = 0;
      if (auto fault = Index(samplerIndex, CountOf(_document.samplers), where + ".sampler", samplerAt))
      {
        return fault;
      }
      const JsonValue& sampler = _document.samplers->items[samplerAt];
      made.wrap = {WrapOf(sampler.Find("wrapS")), WrapOf(sampler.Find("wrapT"))};
    }
    look.textures[slot] = made;
  }
  return std::nullopt;
}

[[nodiscard]] std::optional<GltfFault> ReadPartBytes(std::span<const std::byte> _bytes, ReadPart& _part, GltfImageCache* _images,
                                                     bool _decode = true)
{
  Document document;
  if (auto fault = ReadDocument(_bytes, document))
  {
    return fault;
  }
  const JsonValue* sceneIndex = document.json.Find("scene");
  if (CountOf(document.scenes) == 0)
  {
    return Fault("scenes", "no scene");
  }
  JsonValue zero;
  zero.kind = JsonKind::Number;
  zero.integer = true;
  std::size_t sceneAt = 0;
  if (auto fault = Index(sceneIndex != nullptr ? sceneIndex : &zero, CountOf(document.scenes), "scene", sceneAt))
  {
    return fault;
  }
  const JsonValue* roots = document.scenes->items[sceneAt].Find("nodes");
  const std::size_t nodeCount = CountOf(document.nodes);
  std::vector<std::pair<std::size_t, Matrix>> stack;
  const std::string rootsWhere = std::format("scenes[{}].nodes", sceneAt);
  const std::size_t rootCount = roots != nullptr && roots->kind == JsonKind::Array ? roots->items.size() : 0;
  for (std::size_t at = rootCount; at-- > 0;)
  {
    std::size_t node = 0;
    if (auto fault = Index(&roots->items[at], nodeCount, rootsWhere, node))
    {
      return fault;
    }
    stack.emplace_back(node, IDENTITY);
  }
  std::vector<ModelLight> defined;
  if (auto fault = ReadLights(document, defined))
  {
    return fault;
  }
  std::vector<bool> visited(nodeCount, false);
  while (!stack.empty())
  {
    const auto [at, parent] = stack.back();
    stack.pop_back();
    const std::string where = Path("nodes", at);
    if (visited[at])
    {
      return Fault(where, "reached twice: the node tree has a cycle or a shared node");
    }
    visited[at] = true;
    const JsonValue& node = document.nodes->items[at];
    Matrix local = IDENTITY;
    if (auto fault = LocalMatrix(node, where, local))
    {
      return fault;
    }
    const Matrix world = Multiply(parent, local);
    const JsonValue* children = node.Find("children");
    const std::size_t childCount = children != nullptr && children->kind == JsonKind::Array ? children->items.size() : 0;
    for (std::size_t child = childCount; child-- > 0;)
    {
      std::size_t childAt = 0;
      if (auto fault = Index(&children->items[child], nodeCount, where + ".children", childAt))
      {
        return fault;
      }
      stack.emplace_back(childAt, world);
    }
    const JsonValue* meshIndex = node.Find("mesh");
    const JsonValue* extensions = node.Find("extensions");
    const JsonValue* name = node.Find("name");
    const JsonValue* lighting = extensions != nullptr ? extensions->Find("KHR_lights_punctual") : nullptr;
    if (lighting != nullptr)
    {
      // A light in the part's space: at the node's origin, a spot along its -Z. A scale does not touch a light.
      std::size_t lightAt = 0;
      if (auto fault = Index(lighting->kind == JsonKind::Object ? lighting->Find("light") : nullptr, defined.size(),
                             where + ".extensions.KHR_lights_punctual.light", lightAt))
      {
        return fault;
      }
      ModelLight light = defined[lightAt];
      light.position = {static_cast<float>(world[12]), static_cast<float>(world[13]), static_cast<float>(world[14])};
      const double length = Length(world[8], world[9], world[10]);
      if (length == 0.0 || !std::isfinite(length) ||
          !std::ranges::all_of(light.position, [](float _value) { return std::isfinite(_value); }))
      {
        return Fault(where, "a light with no direction");
      }
      light.direction = {static_cast<float>(-world[8] / length), static_cast<float>(-world[9] / length),
                         static_cast<float>(-world[10] / length)};
      _part.lights.push_back(light);
    }
    if (meshIndex != nullptr)
    {
      std::size_t meshAt = 0;
      if (auto fault = Index(meshIndex, CountOf(document.meshes), where + ".mesh", meshAt))
      {
        return fault;
      }
      if (auto fault = AddMesh(document, _part, meshAt, world, where))
      {
        return fault;
      }
    }
    else if (node.Find("camera") == nullptr && lighting == nullptr && name != nullptr && name->kind == JsonKind::String)
    {
      if (std::ranges::find(_part.attaches, name->text, &ModelAttach::name) != _part.attaches.end())
      {
        return Fault(where + ".name", std::format("two nodes are named '{}'", name->text));
      }
      ModelAttach attach;
      attach.name = name->text;
      attach.position = {static_cast<float>(world[12]), static_cast<float>(world[13]), static_cast<float>(world[14])};
      const double fx = -world[8];
      const double fy = -world[9];
      const double fz = -world[10];
      const double length = Length(fx, fy, fz);
      if (length == 0.0 || !std::isfinite(length) ||
          !std::ranges::all_of(attach.position, [](float _value) { return std::isfinite(_value); }))
      {
        return Fault(where, "an attach point with no direction");
      }
      attach.forward = {static_cast<float>(fx / length), static_cast<float>(fy / length), static_cast<float>(fz / length)};
      _part.attaches.push_back(std::move(attach));
    }
  }
  if (_part.indices.empty())
  {
    return Fault("", "the part has no faces");
  }
  const auto tangentsStarted = std::chrono::steady_clock::now();
  MakeTangents(_part.vertices, _part.indices);
  _part.tangentMilliseconds = MillisecondsSince(tangentsStarted);
  if (_images != nullptr)
  {
    _images->cost.tangentMilliseconds += _part.tangentMilliseconds;
  }
  return ReadTextures(document, _part, _images, _decode);
}

} // namespace

void MakeTangents(std::vector<ModelVertex>& _vertices, std::span<const std::uint32_t> _indices)
{
  using Vector = std::array<double, 3>;
  const auto minus = [](const Point& _a, const Point& _b)
  { return Vector{double{_a[0]} - _b[0], double{_a[1]} - _b[1], double{_a[2]} - _b[2]}; };
  const auto dot = [](const Vector& _a, const Vector& _b) { return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2]; };
  const auto cross = [](const Vector& _a, const Vector& _b)
  { return Vector{_a[1] * _b[2] - _a[2] * _b[1], _a[2] * _b[0] - _a[0] * _b[2], _a[0] * _b[1] - _a[1] * _b[0]}; };
  const auto along = [&](const Vector& _v, const Vector& _normal)
  {
    // _v laid in the plane the normal stands on, and made unit; nothing when it stands along the normal.
    const double share = dot(_v, _normal);
    const Vector flat = {_v[0] - _normal[0] * share, _v[1] - _normal[1] * share, _v[2] - _normal[2] * share};
    const double length = std::sqrt(dot(flat, flat));
    return length > 1e-12 ? std::optional<Vector>{Vector{flat[0] / length, flat[1] / length, flat[2] / length}} : std::nullopt;
  };
  std::vector<Vector> tangents(_vertices.size(), Vector{});
  std::vector<Vector> bitangents(_vertices.size(), Vector{});
  bool needed = false;
  for (std::size_t at = 0; at + 2 < _indices.size(); at += 3)
  {
    const std::array<std::uint32_t, 3> corners = {_indices[at], _indices[at + 1], _indices[at + 2]};
    if (std::ranges::none_of(corners, [&](std::uint32_t _corner) { return _vertices[_corner].tangent[3] == 0.0f; }))
    {
      continue;
    }
    needed = true;
    const ModelVertex& a = _vertices[corners[0]];
    const ModelVertex& b = _vertices[corners[1]];
    const ModelVertex& c = _vertices[corners[2]];
    const Vector edge1 = minus(b.position, a.position);
    const Vector edge2 = minus(c.position, a.position);
    const double du1 = double{b.uv[0]} - a.uv[0];
    const double dv1 = double{b.uv[1]} - a.uv[1];
    const double du2 = double{c.uv[0]} - a.uv[0];
    const double dv2 = double{c.uv[1]} - a.uv[1];
    const double area = du1 * dv2 - du2 * dv1;
    if (std::abs(area) < 1e-20)
    {
      continue; // no extent in the image: it gives no direction
    }
    // The way u grows, and the bitangent: glTF's v runs down the image, so up the image is the way v shrinks, as
    // Blender's exporter writes a tangent's sign.
    const Vector toward = {(edge1[0] * dv2 - edge2[0] * dv1) / area, (edge1[1] * dv2 - edge2[1] * dv1) / area,
                           (edge1[2] * dv2 - edge2[2] * dv1) / area};
    const Vector up = {-(edge2[0] * du1 - edge1[0] * du2) / area, -(edge2[1] * du1 - edge1[1] * du2) / area,
                       -(edge2[2] * du1 - edge1[2] * du2) / area};
    for (std::size_t k = 0; k < 3; ++k)
    {
      // MikkTSpace's weight: each corner takes the triangle's directions, laid on its own normal, by the angle there.
      const ModelVertex& here = _vertices[corners[k]];
      const Vector normal = {here.normal[0], here.normal[1], here.normal[2]};
      const Vector toNext = minus(_vertices[corners[(k + 1) % 3]].position, here.position);
      const Vector toLast = minus(_vertices[corners[(k + 2) % 3]].position, here.position);
      const double lengths = std::sqrt(dot(toNext, toNext) * dot(toLast, toLast));
      const double angle = lengths > 0.0 ? std::acos(std::clamp(dot(toNext, toLast) / lengths, -1.0, 1.0)) : 0.0;
      const std::optional<Vector> laid = along(toward, normal);
      const std::optional<Vector> laidUp = along(up, normal);
      for (std::size_t axis = 0; axis < 3; ++axis)
      {
        tangents[corners[k]][axis] += laid.has_value() ? (*laid)[axis] * angle : 0.0;
        bitangents[corners[k]][axis] += laidUp.has_value() ? (*laidUp)[axis] * angle : 0.0;
      }
    }
  }
  if (!needed)
  {
    return;
  }
  for (std::size_t at = 0; at < _vertices.size(); ++at)
  {
    ModelVertex& vertex = _vertices[at];
    if (vertex.tangent[3] != 0.0f)
    {
      continue;
    }
    const Vector normal = {vertex.normal[0], vertex.normal[1], vertex.normal[2]};
    // A corner its triangles give no direction takes any that stands across its normal.
    const Vector fallback = std::abs(normal[0]) < 0.9 ? Vector{1.0, 0.0, 0.0} : Vector{0.0, 1.0, 0.0};
    const Vector tangent = along(tangents[at], normal).value_or(along(fallback, normal).value_or(Vector{1.0, 0.0, 0.0}));
    const double sign = dot(cross(normal, tangent), bitangents[at]) < 0.0 ? -1.0 : 1.0;
    vertex.tangent = {static_cast<float>(tangent[0]), static_cast<float>(tangent[1]), static_cast<float>(tangent[2]),
                      static_cast<float>(sign)};
  }
}

std::size_t ModelTableBytes(std::size_t _partCount, std::size_t _vertexCount, std::size_t _indexCount) noexcept
{
  constexpr std::size_t HEADER_BYTES = 16;
  constexpr std::size_t PART_BYTES = 48;
  constexpr std::size_t INDEX_BYTES = 4;
  return HEADER_BYTES + _partCount * PART_BYTES + _vertexCount * MODEL_VERTEX_BYTES + _indexCount * INDEX_BYTES;
}

std::optional<std::uint32_t> GltfImageCache::Find(std::span<const std::byte> _png) const noexcept
{
  for (const Entry& entry : entries)
  {
    if (SameBytes(entry.png, _png))
    {
      return entry.image;
    }
  }
  return std::nullopt;
}

namespace
{

/// The read part _part added at the end of _table as AddGltfPart says.
[[nodiscard]] std::optional<GltfFault> AddReadPart(ReadPart& _part, std::uint32_t _partId, ModelTable& _table,
                                                   std::size_t& _droppedTriangles, GltfImageCache* _images)
{
  ReadPart& part = _part;
  const std::size_t vertexCount = _table.vertices.size() + part.vertices.size();
  const std::size_t indexCount = _table.indices.size() + part.indices.size();
  if (vertexCount > MODEL_BUDGET_VERTICES)
  {
    return Fault("", std::format("the parts so far have {} vertices, over the budget of {}", vertexCount, MODEL_BUDGET_VERTICES));
  }
  const std::size_t bytes = ModelTableBytes(_table.parts.size() + 1, vertexCount, indexCount);
  if (bytes > MODEL_BUDGET_BYTES)
  {
    return Fault("", std::format("the parts so far take {} bytes, over the budget of {}", bytes, MODEL_BUDGET_BYTES));
  }
  for (std::size_t material = 0; material < MODEL_SURFACE_COUNT; ++material)
  {
    const std::optional<Color>& color = part.colors[material];
    if (!color.has_value() || !_table.paletteFrom[material].has_value())
    {
      continue;
    }
    const std::array<float, 4>& known = _table.palette[material];
    if (!Agrees({known[0], known[1], known[2]}, *color))
    {
      GltfFault fault =
        Fault("", std::format("gives {} the colour ({}, {}, {}), and another part gave it ({}, {}, {}): every part gives a "
                              "material one colour",
                              MODEL_MATERIAL_NAMES[material], (*color)[0], (*color)[1], (*color)[2], known[0], known[1], known[2]));
      fault.otherPart = _table.paletteFrom[material];
      return fault;
    }
  }

  ModelPart record;
  record.partId = _partId;
  record.firstIndex = static_cast<std::uint32_t>(_table.indices.size());
  record.indexCount = static_cast<std::uint32_t>(part.indices.size());
  record.baseVertex = static_cast<std::int32_t>(_table.vertices.size());
  record.glow = part.glow.value_or(false);
  record.boundsMin = part.vertices.front().position;
  record.boundsMax = part.vertices.front().position;
  for (const ModelVertex& vertex : part.vertices)
  {
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
      if (vertex.position[axis] < record.boundsMin[axis])
      {
        record.boundsMin[axis] = vertex.position[axis];
      }
      if (vertex.position[axis] > record.boundsMax[axis])
      {
        record.boundsMax[axis] = vertex.position[axis];
      }
    }
  }
  for (std::size_t material = 0; material < MODEL_SURFACE_COUNT; ++material)
  {
    if (part.colors[material].has_value() && !_table.paletteFrom[material].has_value())
    {
      const Color& color = *part.colors[material];
      _table.palette[material] = {color[0], color[1], color[2], 1.0f};
      _table.paletteFrom[material] = _partId;
    }
  }
  for (ModelAttach& attach : part.attaches)
  {
    attach.partId = _partId;
    _table.attaches.push_back(std::move(attach));
  }
  // The part's images, after every image before them: one whose PNG the table already took, byte for byte, or that it
  // holds pixel for pixel, a copy encoded again, is that one, so that parts that share an image take its memory once.
  // Its materials' slots name them there.
  std::vector<std::uint32_t> placed;
  placed.reserve(part.images.size());
  for (std::size_t at = 0; at < part.images.size(); ++at)
  {
    if (const std::optional<std::uint32_t> known = part.known[at]; known.has_value())
    {
      placed.push_back(known.value());
      continue;
    }
    PngImage& image = part.images[at];
    const auto same =
      std::ranges::find_if(_table.images, [&](const PngImage& _known)
                           { return _known.width == image.width && _known.height == image.height && _known.rgba == image.rgba; });
    placed.push_back(static_cast<std::uint32_t>(same - _table.images.begin()));
    if (same == _table.images.end())
    {
      _table.images.push_back(std::move(image));
    }
    if (_images != nullptr)
    {
      _images->entries.push_back({.png = std::vector<std::byte>(part.pngs[at].begin(), part.pngs[at].end()), .image = placed.back()});
    }
  }
  record.looks = part.looks;
  for (ModelMaterialLook& look : record.looks)
  {
    for (std::optional<ModelTexture>& texture : look.textures)
    {
      if (texture.has_value())
      {
        texture->image = placed[texture->image];
      }
    }
  }
  record.firstLight = static_cast<std::uint32_t>(_table.lights.size());
  record.lightCount = static_cast<std::uint32_t>(part.lights.size());
  for (ModelLight& light : part.lights)
  {
    light.partId = _partId;
    _table.lights.push_back(light);
  }
  _table.parts.push_back(record);
  _table.vertices.insert(_table.vertices.end(), part.vertices.begin(), part.vertices.end());
  _table.indices.insert(_table.indices.end(), part.indices.begin(), part.indices.end());
  _droppedTriangles += part.dropped;
  return std::nullopt;
}

/// The file _path's bytes into _outBytes, read whole, or why not, naming _fileName as the player is told it.
[[nodiscard]] std::optional<std::string> ReadFileBytes(const std::filesystem::path& _path, const std::string& _fileName,
                                                       std::vector<char>& _outBytes)
{
  std::ifstream in(_path, std::ios::binary | std::ios::ate);
  if (!in)
  {
    return std::format("{} is missing", _fileName);
  }
  const std::streamoff size = in.tellg();
  if (size < 0)
  {
    return std::format("{} could not be read", _fileName);
  }
  _outBytes.resize(static_cast<std::size_t>(size));
  in.seekg(0);
  in.read(_outBytes.data(), size);
  if (in.bad() || in.gcount() != size)
  {
    return std::format("{} could not be read", _fileName);
  }
  return std::nullopt;
}

/// _bytes as the bytes a part is read from.
[[nodiscard]] std::span<const std::byte> AsBytes(const std::vector<char>& _bytes) noexcept
{
  return {reinterpret_cast<const std::byte*>(_bytes.data()), _bytes.size()};
}

/// Reads _files in order, each part added to the table before the next file is read: the load as it has always been, and
/// what names a fault.
[[nodiscard]] std::optional<std::string> LoadInOrder(const std::filesystem::path& _folder, std::span<const GltfFile> _files,
                                                     ModelTable& _outTable, std::size_t& _droppedTriangles, GltfLoadCost& _cost)
{
  const auto started = std::chrono::steady_clock::now();
  ModelTable table;
  GltfImageCache images;
  std::size_t dropped = 0;
  std::vector<char> bytes;
  double readMilliseconds = 0.0;
  for (const GltfFile& file : _files)
  {
    const std::string fileName = std::format("{}.glb", file.name);
    const auto readStarted = std::chrono::steady_clock::now();
    if (std::optional<std::string> fault = ReadFileBytes(_folder / fileName, fileName, bytes))
    {
      return fault;
    }
    readMilliseconds += MillisecondsSince(readStarted);
    if (std::optional<GltfFault> fault = AddGltfPart(AsBytes(bytes), file.partId, table, dropped, &images))
    {
      std::string message = fault->message;
      if (fault->otherPart.has_value())
      {
        const auto other = std::ranges::find(_files, *fault->otherPart, &GltfFile::partId);
        message = std::format("{} (that part is {}.glb)", message, other != _files.end() ? other->name : std::string_view{"another"});
      }
      return fault->where.empty() ? std::format("{}: {}", fileName, message) : std::format("{}, {}: {}", fileName, fault->where, message);
    }
    for (const std::string_view node : file.requiredNodes)
    {
      if (table.FindAttach(file.partId, node) == nullptr)
      {
        return std::format("{}: the part has no node named {}, which the game places parts and ships by", fileName, node);
      }
    }
  }
  _outTable = std::move(table);
  _droppedTriangles = dropped;
  _cost = images.cost;
  _cost.readMilliseconds = readMilliseconds;
  _cost.parseMilliseconds = MillisecondsSince(started) - readMilliseconds - _cost.decodeMilliseconds;
  return std::nullopt;
}

/// Reads _files as LoadInOrder does, to the same table, bit for bit (ADR-081): every part read from its bytes on threads side
/// by side, then each distinct PNG decoded once, side by side, then the parts added to the table in order, each image the
/// table already holds by its bytes taken as that one, as the cache would have known it. False, and _outTable untouched, at
/// any fault or exception: LoadInOrder then reads the files again and names the fault as it always has.
[[nodiscard]] bool LoadInParallel(const std::filesystem::path& _folder, std::span<const GltfFile> _files, ModelTable& _outTable,
                                  std::size_t& _droppedTriangles, GltfLoadCost& _cost) noexcept
{
  try
  {
    GltfLoadCost cost;
    auto started = std::chrono::steady_clock::now();
    std::vector<std::vector<char>> bytes(_files.size());
    for (std::size_t at = 0; at < _files.size(); ++at)
    {
      const std::string fileName = std::format("{}.glb", _files[at].name);
      if (ReadFileBytes(_folder / fileName, fileName, bytes[at]).has_value())
      {
        return false;
      }
    }
    cost.readMilliseconds = MillisecondsSince(started);

    started = std::chrono::steady_clock::now();
    std::vector<ReadPart> parts(_files.size());
    if (!ForEachInParallel(_files.size(), [&](std::size_t _at) { return !ReadPartBytes(AsBytes(bytes[_at]), parts[_at], nullptr, false); }))
    {
      return false;
    }
    cost.parseMilliseconds = MillisecondsSince(started);
    for (const ReadPart& part : parts)
    {
      cost.tangentMilliseconds += part.tangentMilliseconds;
    }

    // Each PNG of distinct bytes, in the order the parts first name it: what the cache would have had decoded.
    struct Distinct
    {
      std::span<const std::byte> png;
      PngImage image;
      bool taken = false;
    };
    started = std::chrono::steady_clock::now();
    std::vector<Distinct> distinct;
    for (const ReadPart& part : parts)
    {
      for (const std::span<const std::byte> png : part.pngs)
      {
        if (std::ranges::none_of(distinct, [&](const Distinct& _known) { return SameBytes(_known.png, png); }))
        {
          distinct.push_back({png, {}, false});
        }
      }
    }
    if (!ForEachInParallel(distinct.size(), [&](std::size_t _at)
                           { return !DecodePng(distinct[_at].png, MODEL_IMAGE_MOST_PIXELS, distinct[_at].image).has_value(); }))
    {
      return false;
    }
    cost.decodeMilliseconds = MillisecondsSince(started);

    started = std::chrono::steady_clock::now();
    ModelTable table;
    GltfImageCache images;
    std::size_t dropped = 0;
    for (std::size_t at = 0; at < _files.size(); ++at)
    {
      ReadPart& part = parts[at];
      for (std::size_t image = 0; image < part.pngs.size(); ++image)
      {
        part.known[image] = images.Find(part.pngs[image]);
        if (part.known[image].has_value())
        {
          continue;
        }
        // The first part to name these bytes takes their image; any later one finds them in the cache, as above.
        const auto source = std::ranges::find_if(distinct, [&](const Distinct& _known) { return SameBytes(_known.png, part.pngs[image]); });
        if (source == distinct.end() || source->taken)
        {
          return false;
        }
        part.images[image] = std::move(source->image);
        source->taken = true;
      }
      if (AddReadPart(part, _files[at].partId, table, dropped, &images).has_value())
      {
        return false;
      }
      for (const std::string_view node : _files[at].requiredNodes)
      {
        if (table.FindAttach(_files[at].partId, node) == nullptr)
        {
          return false;
        }
      }
    }
    cost.assembleMilliseconds = MillisecondsSince(started);
    _outTable = std::move(table);
    _droppedTriangles = dropped;
    _cost = cost;
    return true;
  }
  catch (...)
  {
    return false;
  }
}

} // namespace

std::optional<GltfFault> AddGltfPart(std::span<const std::byte> _bytes, std::uint32_t _partId, ModelTable& _table,
                                     std::size_t& _droppedTriangles, GltfImageCache* _images)
{
  ReadPart part;
  if (auto fault = ReadPartBytes(_bytes, part, _images))
  {
    return fault;
  }
  return AddReadPart(part, _partId, _table, _droppedTriangles, _images);
}

std::optional<std::string> LoadGltfFolder(const std::filesystem::path& _folder, std::span<const GltfFile> _files, ModelTable& _outTable,
                                          std::size_t& _droppedTriangles, GltfLoadCost* _cost)
{
  _outTable = {};
  GltfLoadCost cost;
  if (!LoadInParallel(_folder, _files, _outTable, _droppedTriangles, cost))
  {
    if (std::optional<std::string> fault = LoadInOrder(_folder, _files, _outTable, _droppedTriangles, cost))
    {
      return fault;
    }
  }
  if (_cost != nullptr)
  {
    *_cost = cost;
  }
  return std::nullopt;
}

} // namespace NeuronClient
