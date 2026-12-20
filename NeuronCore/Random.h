#pragma once

#include <cstdint>

namespace NeuronCore
{

class SaveArchive;

/// PCG32, the generator of O'Neill's pcg-c-basic (XSH RR, 64-bit state, 32-bit output), written
/// out here rather than taken as a dependency (R14). It is the one source of randomness a run
/// has: it is seeded per run, saved with the state, and nothing reads std::random_device, an
/// address or the wall clock in its place (MvpPlan 3.6, ADR-005).
class Random
{
public:
  /// The pcg-c-basic default: the generator PCG32_INITIALIZER makes.
  Random() noexcept = default;

  /// pcg32_srandom_r: the starting state and the stream. Two generators with the same pair give
  /// the same sequence; two streams with the same state do not overlap.
  Random(std::uint64_t _initialState, std::uint64_t _stream) noexcept;

  /// The next 32 bits of the sequence (pcg32_random_r).
  [[nodiscard]] std::uint32_t Next() noexcept;

  /// A value in [0, _bound), without the bias of a plain modulo (pcg32_boundedrand_r). A bound of
  /// zero returns zero and draws nothing.
  [[nodiscard]] std::uint32_t Below(std::uint32_t _bound) noexcept;

  /// A generator on _stream that starts from this one's state, and draws nothing from it: what is
  /// drawn from the fork leaves this sequence as it was.
  [[nodiscard]] Random Forked(std::uint64_t _stream) const noexcept
  {
    return Random(m_state, _stream);
  }

  void Serialize(SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const Random&, const Random&) noexcept = default;

private:
  std::uint64_t m_state = 0x853C49E6748FEA9BULL;
  std::uint64_t m_increment = 0xDA3E39CB94B95BDBULL;
};

} // namespace NeuronCore
