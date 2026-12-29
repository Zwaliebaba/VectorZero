#include "pch.h"

#include "StationPlating.h"

#include "Png.h"
#include "StationParts.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <span>
#include <utility>
#include <vector>

namespace NeuronClient
{

std::optional<std::string> LoadStationPlating(const std::filesystem::path& _folder, ModelTable& _table)
{
  constexpr std::array<std::string_view, 2> FILES = {PLATING_COLOR_FILE, PLATING_RELIEF_FILE};
  std::array<PngImage, FILES.size()> images;
  for (std::size_t at = 0; at < FILES.size(); ++at)
  {
    std::ifstream in(_folder / FILES[at], std::ios::binary);
    if (!in)
    {
      return std::format("{}: the file could not be opened", FILES[at]);
    }
    const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (std::optional<std::string> fault = DecodePng(std::as_bytes(std::span(bytes)), MODEL_IMAGE_MOST_PIXELS, images[at]))
    {
      return std::format("{}: {}", FILES[at], *fault);
    }
  }
  const auto first = static_cast<std::uint32_t>(_table.images.size());
  for (PngImage& image : images)
  {
    _table.images.push_back(std::move(image));
  }
  _table.plating = {.color = first, .relief = first + 1};
  for (ModelPart& part : _table.parts)
  {
    part.plating = StationPartPlating(static_cast<StationPart>(part.partId));
  }
  return std::nullopt;
}

} // namespace NeuronClient
