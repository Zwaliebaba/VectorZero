#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronClient
{

/// Where a rectangle was placed in an atlas, in texels from its top left.
struct AtlasSlot
{
  std::uint32_t x = 0;
  std::uint32_t y = 0;
};

/// Places rectangles in a texture of fixed size on shelves: rows as tall as the first rectangle put
/// on them, filled from the left. Glyphs of one size are nearly the same height, so little is
/// wasted, and placing is a scan of the shelves. Nothing is ever removed: when the atlas is full it
/// is cleared and filled again from what is on screen.
class AtlasPacker
{
public:
  AtlasPacker(std::uint32_t _widthTexels, std::uint32_t _heightTexels, std::uint32_t _gapTexels) noexcept
    : m_width(_widthTexels),
      m_height(_heightTexels),
      m_gap(_gapTexels)
  {
  }

  /// A place for a rectangle of _width × _height texels, kept _gapTexels from every other, or nothing
  /// when the atlas has no room left for it.
  [[nodiscard]] std::optional<AtlasSlot> Place(std::uint32_t _width, std::uint32_t _height);

  void Clear() noexcept;

  [[nodiscard]] std::uint32_t Width() const noexcept
  {
    return m_width;
  }
  [[nodiscard]] std::uint32_t Height() const noexcept
  {
    return m_height;
  }

private:
  struct Shelf
  {
    std::uint32_t top = 0;
    std::uint32_t height = 0;
    std::uint32_t nextX = 0;
  };

  std::uint32_t m_width;
  std::uint32_t m_height;
  std::uint32_t m_gap;
  std::uint32_t m_nextShelfTop = 0;
  std::vector<Shelf> m_shelves;
};

} // namespace NeuronClient
