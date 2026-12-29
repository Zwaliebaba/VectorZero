#include "pch.h"

#include "StationTags.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Point;
using NeuronClient::Rect;

// The grid of places tried across the region and down it, and the rounds each tag is placed again in.
constexpr int PLACES_ACROSS = 48;
constexpr int PLACES_DOWN = 60;
constexpr int PLACING_ROUNDS = 4;
// What a place costs beyond its leader's length, in pixels of leader, for a frame a thousand pixels high; the costs grow
// with the region as the leaders do.
constexpr float COST_REGION_PIXELS = 1'000.0f;
constexpr float OVERLAP_COST = 20'000.0f;
constexpr float TOO_NEAR_COST = 2'000.0f;
constexpr float CROSSING_COST = 900.0f;
constexpr float OTHERS_TARGET_COST = 500.0f;
constexpr float SLOPE_COST = 0.35f; // for each pixel the leader climbs or falls, so that a level one is preferred

/// How far _at is from _rect, 0 inside it.
[[nodiscard]] float Away(const Rect& _rect, Point _at) noexcept
{
  return std::hypot(std::max({_rect.left - _at.x, 0.0f, _at.x - _rect.right}), std::max({_rect.top - _at.y, 0.0f, _at.y - _rect.bottom}));
}

[[nodiscard]] bool Crossed(Point _a, Point _b, Point _c, Point _d) noexcept
{
  const auto side = [](Point _from, Point _to, Point _at)
  { return (_to.x - _from.x) * (_at.y - _from.y) - (_to.y - _from.y) * (_at.x - _from.x); };
  return side(_a, _b, _c) * side(_a, _b, _d) < 0.0f && side(_c, _d, _a) * side(_c, _d, _b) < 0.0f;
}

[[nodiscard]] StationTagPlace PlaceAt(const StationTag& _tag, float _left, float _top) noexcept
{
  const Rect plate = {_left, _top, _left + _tag.size.width, _top + _tag.size.height};
  return {plate, {_tag.target.x < plate.Center().x ? plate.left : plate.right, plate.Center().y}};
}

} // namespace

std::vector<StationTagPlace> PlaceStationTags(std::span<const StationTag> _tags, const Rect& _region,
                                              std::span<const TagObstacle> _obstacles, float _gapPixels, float _leastPixels)
{
  std::vector<StationTagPlace> places(_tags.size());
  const float scale = std::max(0.1f, _region.Height() / COST_REGION_PIXELS);
  // What _place costs the tag _index, the leader's length first; given up once it is no better than _best.
  const auto costOf = [&](std::size_t _index, const StationTagPlace& _place, bool _first, float _best)
  {
    const StationTag& tag = _tags[_index];
    const float reach = Away(_place.plate, tag.target);
    float cost = reach + SLOPE_COST * std::abs(_place.end.y - tag.target.y) + (reach < _leastPixels ? TOO_NEAR_COST * scale : 0.0f);
    for (std::size_t other = 0; other < _tags.size() && cost < _best; ++other)
    {
      if (other == _index)
      {
        continue;
      }
      cost += Away(_place.plate, _tags[other].target) < _gapPixels ? OTHERS_TARGET_COST * scale : 0.0f;
      if (_first && other > _index)
      {
        continue; // not placed yet
      }
      const Rect& there = places[other].plate;
      const bool overlaps = _place.plate.left - _gapPixels < there.right && there.left < _place.plate.right + _gapPixels &&
                            _place.plate.top - _gapPixels < there.bottom && there.top < _place.plate.bottom + _gapPixels;
      cost += overlaps ? OVERLAP_COST * scale : 0.0f;
      cost += Crossed(_place.end, tag.target, places[other].end, _tags[other].target) ? CROSSING_COST * scale : 0.0f;
    }
    for (std::size_t index = 0; index < _obstacles.size() && cost < _best; ++index)
    {
      const TagObstacle& obstacle = _obstacles[index];
      cost += Away(_place.plate, obstacle.at) < obstacle.radius ? obstacle.cost * scale : 0.0f;
    }
    return cost;
  };
  for (int round = 0; round < PLACING_ROUNDS; ++round)
  {
    for (std::size_t index = 0; index < _tags.size(); ++index)
    {
      const StationTag& tag = _tags[index];
      float best = std::numeric_limits<float>::max();
      StationTagPlace chosen;
      for (int across = 0; across <= PLACES_ACROSS; ++across)
      {
        const float room = std::max(0.0f, _region.Width() - tag.size.width);
        const float left = _region.left + room * static_cast<float>(across) / static_cast<float>(PLACES_ACROSS);
        for (int down = 0; down <= PLACES_DOWN; ++down)
        {
          const float fall = std::max(0.0f, _region.Height() - tag.size.height);
          const float top = _region.top + fall * static_cast<float>(down) / static_cast<float>(PLACES_DOWN);
          const StationTagPlace place = PlaceAt(tag, std::round(left), std::round(top));
          const float cost = costOf(index, place, round == 0, best);
          if (cost < best)
          {
            best = cost;
            chosen = place;
          }
        }
      }
      places[index] = chosen;
    }
  }
  return places;
}

} // namespace GameApp
