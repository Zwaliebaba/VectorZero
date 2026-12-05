#pragma once

#include "Geometry.h"
#include "MapLabel.h"
#include "StarSystem.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

// The label and its placement are the kit's (NeuronClient/MapLabel.h); the bodies it names are the game's.
using NeuronClient::MapLabel;

/// The labels for the bodies of _system drawn at _points, where an empty point is a body not drawn.
/// Marks less than _mergePixels apart share one label, and so does a chain of them. A label for
/// one mark is the body's name. A label for several names each bound group whose bodies are all
/// among them, and each other body by its own name, in the system's order: "Home, Vesper". A label's
/// half height is _markRadiusPixels, so that one placed above or below clears its marks.
[[nodiscard]] std::vector<MapLabel> LabelBodies(const CommonLogic::StarSystem& _system,
                                                std::span<const std::optional<NeuronClient::Point>> _points, float _markRadiusPixels,
                                                float _mergePixels);

} // namespace GameApp
