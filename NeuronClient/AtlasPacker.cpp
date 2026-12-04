#include "pch.h"

#include "AtlasPacker.h"

namespace NeuronClient
{

namespace
{

// A shelf takes a rectangle up to this much shorter than itself, as a fraction of its height: room
// for the ascenders and descenders of one size, without wasting a tall shelf on small glyphs.
constexpr std::uint32_t SHELF_SLACK_PERCENT = 30;

} // namespace

std::optional<AtlasSlot> AtlasPacker::Place(std::uint32_t _width, std::uint32_t _height)
{
  const std::uint32_t width = _width + m_gap;
  const std::uint32_t height = _height + m_gap;
  if (width > m_width || height > m_height)
  {
    return std::nullopt;
  }

  for (Shelf& shelf : m_shelves)
  {
    const bool fits = height <= shelf.height && height * 100 >= shelf.height * (100 - SHELF_SLACK_PERCENT);
    if (fits && shelf.nextX + width <= m_width)
    {
      const AtlasSlot slot = {shelf.nextX, shelf.top};
      shelf.nextX += width;
      return slot;
    }
  }

  if (m_nextShelfTop + height > m_height)
  {
    return std::nullopt;
  }
  m_shelves.push_back({m_nextShelfTop, height, width});
  m_nextShelfTop += height;
  return AtlasSlot{0, m_shelves.back().top};
}

void AtlasPacker::Clear() noexcept
{
  m_shelves.clear();
  m_nextShelfTop = 0;
}

} // namespace NeuronClient
