#include "pch.h"

#include "MapLabels.h"

#include <algorithm>
#include <cstdint>
#include <numeric>

namespace GameApp
{

namespace
{

constexpr std::size_t NO_LABEL = SIZE_MAX;

/// The name a cluster of more than one mark goes by.
[[nodiscard]] std::string ClusterName(const CommonLogic::StarSystem& _system, const std::vector<std::size_t>& _bodies,
                                      const std::vector<std::size_t>& _groupSizes)
{
  std::vector<std::size_t> inCluster(_system.GroupCount(), 0);
  for (const std::size_t body : _bodies)
  {
    ++inCluster[_system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(body)}).group.index];
  }

  std::string name;
  const auto append = [&name](const std::string& _part)
  {
    if (!name.empty())
    {
      name += ", ";
    }
    name += _part;
  };
  std::vector<bool> named(_system.GroupCount(), false);
  for (const std::size_t body : _bodies)
  {
    const CommonLogic::Body& entry = _system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(body)});
    const std::size_t group = entry.group.index;
    if (inCluster[group] < _groupSizes[group])
    {
      append(entry.name);
    }
    else if (!named[group])
    {
      append(_system.GroupAt(entry.group).name);
      named[group] = true;
    }
  }
  return name;
}

} // namespace

std::vector<MapLabel> LabelBodies(const CommonLogic::StarSystem& _system, std::span<const std::optional<NeuronClient::Point>> _points,
                                  float _markRadiusPixels, float _mergePixels)
{
  const std::size_t count = std::min(_system.BodyCount(), _points.size());

  // Single-link clusters by union and find, each named by its lowest body; a system has a few dozen
  // bodies at most, so every pair is compared.
  std::vector<std::size_t> parent(count);
  std::iota(parent.begin(), parent.end(), std::size_t{0});
  const auto root = [&parent](std::size_t _body)
  {
    while (parent[_body] != _body)
    {
      parent[_body] = parent[parent[_body]];
      _body = parent[_body];
    }
    return _body;
  };
  for (std::size_t a = 0; a < count; ++a)
  {
    const std::optional<NeuronClient::Point>& pointA = _points[a];
    if (!pointA.has_value())
    {
      continue;
    }
    for (std::size_t b = a + 1; b < count; ++b)
    {
      const std::optional<NeuronClient::Point>& pointB = _points[b];
      if (pointB.has_value() && NeuronClient::Distance(*pointA, *pointB) < _mergePixels)
      {
        const std::size_t rootA = root(a);
        const std::size_t rootB = root(b);
        parent[std::max(rootA, rootB)] = std::min(rootA, rootB);
      }
    }
  }

  std::vector<std::size_t> groupSizes(_system.GroupCount(), 0);
  for (std::size_t body = 0; body < _system.BodyCount(); ++body)
  {
    ++groupSizes[_system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(body)}).group.index];
  }

  std::vector<MapLabel> labels;
  std::vector<std::size_t> labelOf(count, NO_LABEL);
  for (std::size_t body = 0; body < count; ++body)
  {
    const std::optional<NeuronClient::Point>& drawn = _points[body];
    if (!drawn.has_value())
    {
      continue;
    }
    const NeuronClient::Point point = *drawn;
    std::size_t& index = labelOf[root(body)];
    if (index == NO_LABEL)
    {
      index = labels.size();
      labels.push_back({{}, point.x - _markRadiusPixels, point.x + _markRadiusPixels, 0.0f, {}, _markRadiusPixels});
    }
    MapLabel& label = labels[index];
    label.leftPixels = std::min(label.leftPixels, point.x - _markRadiusPixels);
    label.rightPixels = std::max(label.rightPixels, point.x + _markRadiusPixels);
    label.centerYPixels += point.y; // a sum until every mark is in
    label.bodies.push_back(body);
  }

  for (MapLabel& label : labels)
  {
    label.centerYPixels /= static_cast<float>(label.bodies.size());
    label.text = label.bodies.size() == 1 ? _system.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(label.bodies.front())}).name
                                          : ClusterName(_system, label.bodies, groupSizes);
  }
  return labels;
}

} // namespace GameApp
