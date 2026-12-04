#include "pch.h"

#include "Random.h"
#include "SaveArchive.h"

namespace NeuronCore
{

namespace
{

constexpr std::uint64_t MULTIPLIER = 6364136223846793005ULL;

} // namespace

Random::Random(std::uint64_t _initialState, std::uint64_t _stream) noexcept
  : m_state(0),
    m_increment((_stream << 1u) | 1u)
{
  static_cast<void>(Next());
  m_state += _initialState;
  static_cast<void>(Next());
}

std::uint32_t Random::Next() noexcept
{
  const std::uint64_t old = m_state;
  m_state = old * MULTIPLIER + m_increment;
  const auto xorShifted = static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
  const auto rotation = static_cast<std::uint32_t>(old >> 59u);
  return (xorShifted >> rotation) | (xorShifted << ((32u - rotation) & 31u));
}

std::uint32_t Random::Below(std::uint32_t _bound) noexcept
{
  if (_bound == 0)
  {
    return 0;
  }

  // 2^32 mod _bound: the draws below it are the ones a plain modulo would over-represent.
  const std::uint32_t threshold = (0u - _bound) % _bound;
  for (;;)
  {
    const std::uint32_t draw = Next();
    if (draw >= threshold)
    {
      return draw % _bound;
    }
  }
}

void Random::Serialize(SaveArchive& _archive)
{
  _archive.Value(m_state);
  _archive.Value(m_increment);

  // Every increment PCG makes is odd; an even one did not come from a save this code wrote.
  if ((m_increment & 1u) == 0)
  {
    _archive.Fail();
  }
}

} // namespace NeuronCore
