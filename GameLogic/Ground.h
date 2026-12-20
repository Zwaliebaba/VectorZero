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
/// moves (ADR-005, ADR-086).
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
/// and, while it moves to that field, when it is there (D384); and its run (D378): the last one set, an
/// index into RUN_MINUTES, and while it has not ended, when it does. NO_RUN until the works is built.
struct WorksPlacement
{
  CommonLogic::ModuleKind kind = CommonLogic::ModuleKind::Mine;
  std::int32_t site = CommonLogic::NO_SITE;
  std::int32_t field = CommonLogic::NO_FIELD;
  std::optional<CommonLogic::SimTime> movingUntil;
  std::int32_t run = CommonLogic::NO_RUN;
  std::optional<CommonLogic::SimTime> runUntil;

  [[nodiscard]] friend bool operator==(const WorksPlacement&, const WorksPlacement&) noexcept = default;
};

/// The ground below the home station (D379, D384, D385, D391; C-58, ADR-086): its fields, the foot of
/// the station's lifter, and the field each works stands on. Only the home has one (D392).
///
/// It is drawn once, in integers, from its own stream. A field's richness drifts as a function of the
/// clock and is not stored; its thinning is, and changes a step of the ground at a time. The works make
/// what their fields held at the last step (C-59). A move, and a run, is held until its end's event
/// clears it, so that what the rules read needs no clock.
class Ground
{
public:
  /// The ground _random draws: GROUND_FIELDS fields evenly over the disc, no two nearer than the
  /// spacing, numbered by their distance from the foot, which stands on the field nearest the centre
  /// (D391). Field 0 is the foot's. The first works of each kind stand on fields 0 and 1, as the
  /// first expedition left them, so those are plain in their goods. Its first step is _now.
  [[nodiscard]] static Ground Drawn(NeuronCore::Random _random, CommonLogic::SimTime _now);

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
  /// A field's richness in _good as the last step of the ground left it: what a works on it makes by
  /// (C-59, ADR-086).
  [[nodiscard]] std::int32_t SteppedRichnessThousandths(std::int32_t _field, std::size_t _good) const noexcept;
  /// When the ground last stepped.
  [[nodiscard]] CommonLogic::SimTime SteppedAt() const noexcept
  {
    return m_steppedAt;
  }
  /// What the works on _site stands on.
  [[nodiscard]] const WorksPlacement* PlacementAt(std::int32_t _site) const noexcept;
  /// Whether the works on _site makes nothing: with no run going (D378), on the move, or with the foot
  /// on the move (D384).
  [[nodiscard]] bool MakesNothing(std::int32_t _site) const noexcept;
  /// The share of its level's rate the works on _site makes, in thousandths: its run's, or 0 when it
  /// makes nothing.
  [[nodiscard]] std::int32_t RunRateThousandths(std::int32_t _site) const noexcept;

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
  /// Sets the works on _site on _run, which ends at _until (D378).
  void SetRun(std::int32_t _site, std::int32_t _run, CommonLogic::SimTime _until);
  /// Ends every run that is done by _now. True when one was.
  bool EndRuns(CommonLogic::SimTime _now);
  /// A step of the ground at _now (C-58): every field a works makes from thins in its good, by its
  /// run's rate (C-59), and every other recovers.
  void Step(CommonLogic::SimTime _now);

  /// The looks the home's Array held at their time (C-60, ADR-086); what it holds later is
  /// CommonLogic::LooksAt's.
  [[nodiscard]] const CommonLogic::Looks& LooksHeld() const noexcept
  {
    return m_looks;
  }
  /// The last reading of each field, by its index.
  [[nodiscard]] std::span<const std::optional<CommonLogic::FieldReading>> Readings() const noexcept
  {
    return m_readings;
  }
  /// The Array raised from _from to _to at _now: what it earned at _from is counted, and a new one
  /// starts with half a day of looks (LOOKS_AT_FIRST_DAY_THOUSANDTHS).
  void RaiseArray(std::int32_t _from, std::int32_t _to, CommonLogic::SimTime _now);
  /// Spends a look of an Array at _arrayLevel at _now. False when it holds none.
  bool SpendLook(std::int32_t _arrayLevel, CommonLogic::SimTime _now);
  /// Reads _field at _now, as an Array at _arrayLevel tells it, from what it holds at the last step.
  void Read(std::int32_t _field, std::int32_t _arrayLevel, CommonLogic::SimTime _now);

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
  CommonLogic::SimTime m_steppedAt;
  std::vector<WorksPlacement> m_works; // in the order of their sites
  CommonLogic::Looks m_looks;
  std::vector<std::optional<CommonLogic::FieldReading>> m_readings; // by the field's index
};

} // namespace GameLogic
