#pragma once

#include "Geometry.h"

#include <span>
#include <vector>

namespace GameApp
{

/// One tag of the leaning view (D455): the plate that names a module, a collar, the Shield or a works, and what it names.
struct StationTag
{
  NeuronClient::Point target; // where its leader ends, in the frame's pixels
  NeuronClient::Size size;    // the plate's
};

/// Something a tag should not cover: a round of the screen, and what covering it costs, in pixels of leader.
struct TagObstacle
{
  NeuronClient::Point at;
  float radius = 0.0f;
  float cost = 0.0f;
};

struct StationTagPlace
{
  NeuronClient::Rect plate;
  NeuronClient::Point end; // where the leader leaves the plate, the middle of the side its target is on
};

/// Where each of _tags stands in _region: as near its target as it can, no nearer than _leastPixels, _gapPixels from every
/// other plate, off the _obstacles where there is room, and with no two leaders crossed where that can be helped. Each
/// takes the best of a grid of places with the others where they are, over a few rounds. The same tags give the same
/// places.
[[nodiscard]] std::vector<StationTagPlace> PlaceStationTags(std::span<const StationTag> _tags, const NeuronClient::Rect& _region,
                                                            std::span<const TagObstacle> _obstacles, float _gapPixels, float _leastPixels);

} // namespace GameApp
