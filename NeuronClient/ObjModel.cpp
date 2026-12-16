#include "pch.h"

#include "ObjModel.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <tuple>
#include <utility>
#include <vector>

namespace NeuronClient
{

namespace
{

using Point = std::array<float, 3>;

/// A corner as it is deduplicated: its position, its normal and its material. std::tuple orders floats by <, so 0 and
/// -0 are one key, as they are in the Python mirror's dictionary.
using CornerKey = std::tuple<float, float, float, float, float, float, std::uint32_t>;

/// A failure inside the reading of one file, carried to AddObjPart's caller as an ObjFault.
struct Refusal
{
  std::size_t line = 0;
  std::string message;
};

[[nodiscard]] bool IsSpace(char _char) noexcept
{
  return _char == ' ' || _char == '\t' || _char == '\r' || _char == '\v' || _char == '\f';
}

/// The words of _line, split on blanks.
void SplitWords(std::string_view _line, std::vector<std::string_view>& _outWords)
{
  _outWords.clear();
  std::size_t at = 0;
  while (at < _line.size())
  {
    while (at < _line.size() && IsSpace(_line[at]))
    {
      ++at;
    }
    const std::size_t begin = at;
    while (at < _line.size() && !IsSpace(_line[at]))
    {
      ++at;
    }
    if (at > begin)
    {
      _outWords.push_back(_line.substr(begin, at - begin));
    }
  }
}

/// _word as a single, or a refusal: a number, finite as a single, with nothing after it.
[[nodiscard]] std::optional<Refusal> ParseFloat(std::string_view _word, std::size_t _line, float& _outValue)
{
  std::string_view digits = _word;
  if (!digits.empty() && digits.front() == '+')
  {
    digits.remove_prefix(1);
  }
  float value = 0.0f;
  const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), value, std::chars_format::general);
  if (error == std::errc::result_out_of_range)
  {
    return Refusal{_line, std::format("\"{}\" is not finite as a single", _word)};
  }
  if (error != std::errc{} || end != digits.data() + digits.size())
  {
    return Refusal{_line, std::format("\"{}\" is not a number", _word)};
  }
  if (!std::isfinite(value))
  {
    return Refusal{_line, std::format("\"{}\" is not finite as a single", _word)};
  }
  _outValue = value;
  return std::nullopt;
}

/// _word as a place in a list of _count, from 1 or from the end when negative, or a refusal.
[[nodiscard]] std::optional<Refusal> ParseIndex(std::string_view _word, std::size_t _count, std::string_view _what, std::size_t _line,
                                                std::size_t& _outAt)
{
  long long index = 0;
  const auto [end, error] = std::from_chars(_word.data(), _word.data() + _word.size(), index);
  if (error != std::errc{} || end != _word.data() + _word.size())
  {
    return Refusal{_line, std::format("\"{}\" is not an index", _word)};
  }
  const long long count = static_cast<long long>(_count);
  const long long at = index > 0 ? index - 1 : count + index;
  if (index == 0 || at < 0 || at >= count)
  {
    return Refusal{_line, std::format("{} {} names none of the {} defined before it", _what, index, _count)};
  }
  _outAt = static_cast<std::size_t>(at);
  return std::nullopt;
}

/// Three numbers after the keyword, as a point.
[[nodiscard]] std::optional<Refusal> ParsePoint(std::span<const std::string_view> _words, std::size_t _line, Point& _outPoint)
{
  for (std::size_t axis = 0; axis < 3; ++axis)
  {
    if (auto refusal = ParseFloat(_words[axis + 1], _line, _outPoint[axis]))
    {
      return refusal;
    }
  }
  return std::nullopt;
}

[[nodiscard]] double Length(double _x, double _y, double _z) noexcept
{
  return std::sqrt(_x * _x + _y * _y + _z * _z);
}

/// _normal made unit when it is not within the tolerance, or a refusal when it has no length.
[[nodiscard]] std::optional<Refusal> MakeUnit(Point& _normal, std::size_t _line)
{
  const double x = _normal[0];
  const double y = _normal[1];
  const double z = _normal[2];
  const double length = Length(x, y, z);
  if (!std::isfinite(length) || length == 0.0)
  {
    return Refusal{_line, "a normal of zero length"};
  }
  if (std::abs(length - 1.0) > MODEL_UNIT_TOLERANCE)
  {
    _normal = {static_cast<float>(x / length), static_cast<float>(y / length), static_cast<float>(z / length)};
  }
  return std::nullopt;
}

/// Newell's normal of the polygon _points, not made unit: the normal of its best-fit plane, its length twice its area.
[[nodiscard]] std::array<double, 3> Newell(std::span<const Point> _points) noexcept
{
  std::array<double, 3> normal = {0.0, 0.0, 0.0};
  for (std::size_t at = 0; at < _points.size(); ++at)
  {
    const Point& current = _points[at];
    const Point& next = _points[(at + 1) % _points.size()];
    const double cx = current[0];
    const double cy = current[1];
    const double cz = current[2];
    const double qx = next[0];
    const double qy = next[1];
    const double qz = next[2];
    normal[0] += (cy - qy) * (cz + qz);
    normal[1] += (cz - qz) * (cx + qx);
    normal[2] += (cx - qx) * (cy + qy);
  }
  return normal;
}

/// The polygon's triangles, as corner numbers wound as the polygon is: ear clipping in the plane _normal faces, the
/// first ear after the first corner each time, so that a convex polygon is cut as a fan from its first corner.
void EarClip(std::span<const Point> _points, const std::array<double, 3>& _normal, std::vector<std::array<std::size_t, 3>>& _outTriangles)
{
  _outTriangles.clear();
  if (_points.size() == 3)
  {
    _outTriangles.push_back({0, 1, 2});
    return;
  }
  const double ax = std::abs(_normal[0]);
  const double ay = std::abs(_normal[1]);
  const double az = std::abs(_normal[2]);
  std::size_t first = 0;
  std::size_t second = 1;
  double sign = 1.0;
  if (ax > ay && ax > az)
  {
    first = 1;
    second = 2;
    sign = _normal[0] > 0.0 ? 1.0 : -1.0;
  }
  else if (ay > az)
  {
    first = 2;
    second = 0;
    sign = _normal[1] > 0.0 ? 1.0 : -1.0;
  }
  else
  {
    sign = _normal[2] > 0.0 ? 1.0 : -1.0;
  }
  std::vector<std::array<double, 2>> flat;
  flat.reserve(_points.size());
  for (const Point& point : _points)
  {
    flat.push_back({static_cast<double>(point[first]), static_cast<double>(point[second])});
  }
  const auto cross = [&](std::size_t _a, std::size_t _b, std::size_t _c)
  {
    const auto& a = flat[_a];
    const auto& b = flat[_b];
    const auto& c = flat[_c];
    return ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * sign;
  };
  const auto inside = [&](std::size_t _p, std::size_t _a, std::size_t _b, std::size_t _c)
  {
    if (flat[_p] == flat[_a] || flat[_p] == flat[_b] || flat[_p] == flat[_c])
    {
      return false;
    }
    return cross(_a, _b, _p) >= 0.0 && cross(_b, _c, _p) >= 0.0 && cross(_c, _a, _p) >= 0.0;
  };

  std::vector<std::size_t> remaining(_points.size());
  for (std::size_t at = 0; at < remaining.size(); ++at)
  {
    remaining[at] = at;
  }
  for (std::size_t size = remaining.size(); size > 3; --size)
  {
    std::size_t clipped = 1;
    for (std::size_t step = 0; step < size; ++step)
    {
      const std::size_t at = (step + 1) % size;
      const std::size_t a = remaining[(at + size - 1) % size];
      const std::size_t b = remaining[at];
      const std::size_t c = remaining[(at + 1) % size];
      if (cross(a, b, c) <= 0.0)
      {
        continue;
      }
      const bool blocked =
        std::ranges::any_of(remaining, [&](std::size_t _p) { return _p != a && _p != b && _p != c && inside(_p, a, b, c); });
      if (blocked)
      {
        continue;
      }
      clipped = at;
      break;
    }
    // No ear, as in a polygon that crosses itself: the corner after the first, so that the clipping still ends.
    _outTriangles.push_back({remaining[(clipped + size - 1) % size], remaining[clipped], remaining[(clipped + 1) % size]});
    remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(clipped));
  }
  _outTriangles.push_back({remaining[0], remaining[1], remaining[2]});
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

/// One part read from text: its vertices and its indices from 0, and what was dropped.
struct ReadPart
{
  std::vector<ModelVertex> vertices;
  std::vector<std::uint32_t> indices;
  bool glow = false;
  std::size_t dropped = 0;
};

[[nodiscard]] std::optional<Refusal> ReadText(std::string_view _text, ReadPart& _part)
{
  std::vector<Point> positions;
  std::vector<Point> normals;
  std::optional<std::uint32_t> material;
  std::optional<bool> firstGlow;
  std::map<CornerKey, std::uint32_t> seen;
  std::vector<std::string_view> words;
  std::vector<Point> points;
  std::vector<Point> cornerNormals;
  std::vector<bool> explicitNormal;
  std::vector<std::array<std::size_t, 3>> triangles;

  std::size_t lineNumber = 0;
  std::size_t lineStart = 0;
  while (lineStart <= _text.size())
  {
    ++lineNumber;
    const std::size_t lineEnd = std::min(_text.find('\n', lineStart), _text.size());
    std::string_view line = _text.substr(lineStart, lineEnd - lineStart);
    lineStart = lineEnd + 1;
    line = line.substr(0, line.find('#'));
    SplitWords(line, words);
    if (words.empty())
    {
      continue;
    }
    const std::string_view keyword = words[0];
    if (keyword == "v")
    {
      if (words.size() < 4)
      {
        return Refusal{lineNumber, "a v needs three numbers"};
      }
      Point point = {};
      if (auto refusal = ParsePoint(words, lineNumber, point))
      {
        return refusal;
      }
      positions.push_back(point);
    }
    else if (keyword == "vn")
    {
      if (words.size() != 4)
      {
        return Refusal{lineNumber, "a vn needs three numbers"};
      }
      Point normal = {};
      if (auto refusal = ParsePoint(words, lineNumber, normal))
      {
        return refusal;
      }
      if (auto refusal = MakeUnit(normal, lineNumber))
      {
        return refusal;
      }
      normals.push_back(normal);
    }
    else if (keyword == "usemtl")
    {
      std::string name;
      for (std::size_t at = 1; at < words.size(); ++at)
      {
        name += at > 1 ? " " : "";
        name += words[at];
      }
      const auto found = std::ranges::find(MODEL_MATERIAL_NAMES, name);
      if (found == MODEL_MATERIAL_NAMES.end())
      {
        return Refusal{lineNumber, std::format("material \"{}\" is none of hull panel glass lamp truss accent glow", name)};
      }
      material = static_cast<std::uint32_t>(found - MODEL_MATERIAL_NAMES.begin());
    }
    else if (keyword == "f")
    {
      if (!material.has_value())
      {
        return Refusal{lineNumber, "a face before any usemtl"};
      }
      if (words.size() < 4)
      {
        return Refusal{lineNumber, "a face needs three corners or more"};
      }
      points.clear();
      cornerNormals.clear();
      explicitNormal.clear();
      for (std::size_t at = 1; at < words.size(); ++at)
      {
        const std::string_view word = words[at];
        const std::size_t firstSlash = word.find('/');
        const std::size_t secondSlash = firstSlash == std::string_view::npos ? std::string_view::npos : word.find('/', firstSlash + 1);
        const bool tooMany = secondSlash != std::string_view::npos && word.find('/', secondSlash + 1) != std::string_view::npos;
        const std::string_view vertexWord = word.substr(0, firstSlash);
        if (tooMany || vertexWord.empty())
        {
          return Refusal{lineNumber, std::format("\"{}\" is not a corner", word)};
        }
        std::size_t vertexAt = 0;
        if (auto refusal = ParseIndex(vertexWord, positions.size(), "vertex", lineNumber, vertexAt))
        {
          return refusal;
        }
        points.push_back(positions[vertexAt]);
        const std::string_view normalWord = secondSlash == std::string_view::npos ? std::string_view{} : word.substr(secondSlash + 1);
        if (normalWord.empty())
        {
          cornerNormals.push_back({});
          explicitNormal.push_back(false);
          continue;
        }
        std::size_t normalAt = 0;
        if (auto refusal = ParseIndex(normalWord, normals.size(), "normal", lineNumber, normalAt))
        {
          return refusal;
        }
        cornerNormals.push_back(normals[normalAt]);
        explicitNormal.push_back(true);
      }
      const bool anyExplicit = std::ranges::find(explicitNormal, true) != explicitNormal.end();
      const bool allExplicit = std::ranges::find(explicitNormal, false) == explicitNormal.end();
      if (anyExplicit && !allExplicit)
      {
        return Refusal{lineNumber, "a face with a normal at some corners and none at others"};
      }
      const std::array<double, 3> newell = Newell(points);
      const double length = Length(newell[0], newell[1], newell[2]);
      if (length == 0.0 || !std::isfinite(length))
      {
        _part.dropped += points.size() - 2;
        continue;
      }
      if (!allExplicit)
      {
        const Point flat = {static_cast<float>(newell[0] / length), static_cast<float>(newell[1] / length),
                            static_cast<float>(newell[2] / length)};
        std::ranges::fill(cornerNormals, flat);
      }
      EarClip(points, newell, triangles);
      for (const auto& triangle : triangles)
      {
        if (Degenerate(points[triangle[0]], points[triangle[1]], points[triangle[2]]))
        {
          ++_part.dropped;
          continue;
        }
        const bool glow = *material == MODEL_MATERIAL_GLOW;
        if (!firstGlow.has_value())
        {
          firstGlow = glow;
        }
        else if (glow != *firstGlow)
        {
          return Refusal{lineNumber, "some faces of the part are glow and some are not"};
        }
        for (const std::size_t corner : triangle)
        {
          const Point& position = points[corner];
          const Point& normal = cornerNormals[corner];
          const CornerKey key = {position[0], position[1], position[2], normal[0], normal[1], normal[2], *material};
          const auto [found, added] = seen.try_emplace(key, static_cast<std::uint32_t>(_part.vertices.size()));
          if (added)
          {
            _part.vertices.push_back({position, normal, *material});
          }
          _part.indices.push_back(found->second);
        }
      }
    }
  }
  if (_part.indices.empty())
  {
    return Refusal{0, "the part has no faces"};
  }
  _part.glow = firstGlow.value_or(false);
  return std::nullopt;
}

} // namespace

std::size_t ModelTableBytes(std::size_t _partCount, std::size_t _vertexCount, std::size_t _indexCount) noexcept
{
  constexpr std::size_t HEADER_BYTES = 16;
  constexpr std::size_t PART_BYTES = 48;
  constexpr std::size_t INDEX_BYTES = 4;
  return HEADER_BYTES + _partCount * PART_BYTES + _vertexCount * MODEL_VERTEX_BYTES + _indexCount * INDEX_BYTES;
}

std::optional<ObjFault> AddObjPart(std::string_view _text, std::uint32_t _partId, ModelTable& _table, std::size_t& _droppedTriangles)
{
  ReadPart part;
  if (auto refusal = ReadText(_text, part))
  {
    return ObjFault{refusal->line, std::move(refusal->message)};
  }
  const std::size_t vertexCount = _table.vertices.size() + part.vertices.size();
  const std::size_t indexCount = _table.indices.size() + part.indices.size();
  if (vertexCount > MODEL_BUDGET_VERTICES)
  {
    return ObjFault{0, std::format("the parts so far have {} vertices, over the budget of {}", vertexCount, MODEL_BUDGET_VERTICES)};
  }
  const std::size_t bytes = ModelTableBytes(_table.parts.size() + 1, vertexCount, indexCount);
  if (bytes > MODEL_BUDGET_BYTES)
  {
    return ObjFault{0, std::format("the parts so far take {} bytes, over the budget of {}", bytes, MODEL_BUDGET_BYTES)};
  }

  ModelPart record;
  record.partId = _partId;
  record.firstIndex = static_cast<std::uint32_t>(_table.indices.size());
  record.indexCount = static_cast<std::uint32_t>(part.indices.size());
  record.baseVertex = static_cast<std::int32_t>(_table.vertices.size());
  record.glow = part.glow;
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
  _table.parts.push_back(record);
  _table.vertices.insert(_table.vertices.end(), part.vertices.begin(), part.vertices.end());
  _table.indices.insert(_table.indices.end(), part.indices.begin(), part.indices.end());
  _droppedTriangles += part.dropped;
  return std::nullopt;
}

std::optional<std::string> LoadObjFolder(const std::filesystem::path& _folder, std::span<const ObjFile> _files, ModelTable& _outTable,
                                         std::size_t& _droppedTriangles)
{
  _outTable = {};
  ModelTable table;
  std::size_t dropped = 0;
  for (const ObjFile& file : _files)
  {
    const std::string fileName = std::format("{}.obj", file.name);
    std::ifstream in(_folder / fileName, std::ios::binary);
    if (!in)
    {
      return std::format("{} is missing", fileName);
    }
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad())
    {
      return std::format("{} could not be read", fileName);
    }
    if (auto fault = AddObjPart(text, file.partId, table, dropped))
    {
      return fault->line > 0 ? std::format("{}, line {}: {}", fileName, fault->line, fault->message)
                             : std::format("{}: {}", fileName, fault->message);
    }
  }
  _outTable = std::move(table);
  _droppedTriangles = dropped;
  return std::nullopt;
}

} // namespace NeuronClient
