#pragma once

#include "Module.h"
#include "OutpostState.h"
#include "SimTime.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronCore
{
class Random;
class SaveArchive;
} // namespace NeuronCore

namespace GameLogic
{

/// The stream the ground is drawn on: a fork of the run's generator, so that no draw the run makes
/// moves (ADR-005, ADR-085).
inline constexpr std::uint64_t GROUND_STREAM = 0x47'52'4F'55'4E'44ULL;

/// The goods of the ground, as an index: ore, which a Mine works, and ice, which an Ice works does.
inline constexpr std::size_t GROUND_GOODS = 2;
[[nodiscard]] constexpr std::size_t GoodOf(CommonLogic::ModuleKind _kind) noexcept
{
  return _kind == CommonLogic::ModuleKind::IceWorks ? 1 : 0;
}

/// How a field's richness in one good drifts about its mean, of itself (D385): a triangle of the
/// reach either way, over its period, from its phase. In thousandths, and minutes.
struct FieldWave
{
  std::int32_t meanThousandths = 1000;
  std::int32_t periodMinutes = 1;
  std::int32_t phaseThousandths = 0;

  [[nodiscard]] friend bool operator==(const FieldWave&, const FieldWave&) noexcept = default;
};

/// A field of the ground (D379): where it lies, how its richness in each good drifts, and how far it is
/// thinned in each, in thousandths (D385).
struct GroundField
{
  CommonLogic::FieldPlace place;
  std::array<FieldWave, GROUND_GOODS> waves{};
  std::array<std::int32_t, GROUND_GOODS> thinThousandths{};

  [[nodiscard]] friend bool operator==(const GroundField&, const GroundField&) noexcept = default;
};

/// A Mine or an Ice works on the ground: its kind, the site it stands on or is queued for, its field,
/// and, while it moves to that field, when it is there (D384).
struct WorksPlacement
{
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Mine;
  std::int32_t site = CommonLogic::NO_SITE;
  std::int32_t field = CommonLogic::NO_FIELD;
  std::optional<CommonLogic::SimTime> movingUntil;

  [[nodiscard]] friend bool operator==(const WorksPlacement&, const WorksPlacement&) noexcept = default;
};

/// The ground below the home station (D379, D384, D385, D391; C-58, ADR-085): its fields, the foot of
/// the station's lifter, and the field each works stands on. Only the home has one (D392).
///
/// It is drawn once, in integers, from its own stream. A field's richness drifts as a function of the
/// clock and is not stored; its thinning is, and changes a step of the ground at a time. A move is held
/// until its end's event clears it, so that what the rules read needs no clock.
class Ground
{
public:
  /// The ground _random draws: GROUND_FIELDS fields evenly over the disc, no two nearer than the
  /// spacing, numbered by their distance from the foot, which stands on the field nearest the centre
  /// (D391). Field 0 is the foot's. The first works of each kind stand on fields 0 and 1, as the
  /// first expedition left them, so those are plain in their goods.
  [[nodiscard]] static Ground Drawn(NeuronCore::Random _random);

  [[nodiscard]] std::span<const GroundField> Fields() const noexcept
  {
    return m_fields;
  }
  [[nodiscard]] std::int32_t Foot() const noexcept
  {
    return m_foot;
  }
  [[nodiscard]] std::optional<CommonLogic::SimTime> FootMovingUntil() const noexcept
  {
    return m_footUntil;
  }
  /// The works on the ground, in the order of their sites.
  [[nodiscard]] std::span<const WorksPlacement> Placements() const noexcept
  {
    return m_works;
  }

  /// A field's richness in _good at _now, in thousandths of the plain rate: its drift about its mean,
  /// less its thinning.
  [[nodiscard]] std::int32_t RichnessThousandths(std::int32_t _field, std::size_t _good, CommonLogic::SimTime _now) const noexcept;
  /// What the works on _site stands on.
  [[nodiscard]] const WorksPlacement* PlacementAt(std::int32_t _site) const noexcept;
  /// Whether the works on _site makes nothing: on the move, or with the foot on the move (D384).
  [[nodiscard]] bool MakesNothing(std::int32_t _site) const noexcept;

  /// Puts a works of _kind on _site onto _field, or onto the free field nearest the foot. False when
  /// the site holds one already, or the field is not free.
  bool Place(CommonLogic::ModuleKind _kind, std::int32_t _site, std::optional<std::int32_t> _field = std::nullopt);
  /// Takes the works on _site off the ground.
  void Remove(std::int32_t _site);
  /// Moves the works on _site to _field, there at _until; and the foot.
  void Move(std::int32_t _site, std::int32_t _field, CommonLogic::SimTime _until);
  void MoveFoot(std::int32_t _field, CommonLogic::SimTime _until);
  /// Ends every move that is done by _now. True when one was.
  bool EndMoves(CommonLogic::SimTime _now);
  /// A step of the ground (C-58): every field a works makes from thins in its good, and every other
  /// recovers.
  void Step();

  /// What the rules read of it (CommonLogic::GroundState).
  [[nodiscard]] CommonLogic::GroundState State() const noexcept;

  void Serialize(NeuronCore::SaveArchive& _archive);
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now) const;

  [[nodiscard]] friend bool operator==(const Ground&, const Ground&) noexcept = default;

private:
  [[nodiscard]] WorksPlacement* Find(std::int32_t _site) noexcept;

  std::vector<GroundField> m_fields;
  std::int32_t m_foot = CommonLogic::NO_FIELD;
  std::optional<CommonLogic::SimTime> m_footUntil;
  std::vector<WorksPlacement> m_works; // in the order of their sites
};

} // namespace GameLogic
