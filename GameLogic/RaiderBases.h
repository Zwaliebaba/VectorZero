#pragma once

#include "EventQueue.h"
#include "Ids.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <span>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

class Universe;
struct Clash;

/// The raiders' bases of the first week's Valen, one standing at a time (D47's first stage, the last part
/// of D418). Where raids recur, the standing base launches one on the home every RECURRING_RAID_INTERVAL_DAYS. It
/// falls when a fight at it destroys the raiders there; RAIDER_BASE_FOLLOWS_DAYS later the next stands farther
/// out from Hollin, with a stronger guard and stronger raids, the raiders left move to it, and one flight from
/// it to the base that fell shows where it is.
///
/// It is state of the universe, changed only inside events, and saved with it (ADR-005, ADR-006). A
/// universe that keeps none, such as Arden's (D86), has no such events and saves no such bytes.
class RaiderBases
{
public:
  /// The stream of the run's generator the next base's bearing is drawn on, forked from it, so the
  /// draw takes nothing from the run's dice.
  static constexpr std::uint64_t BEARING_STREAM = 47;

  /// Whether the universe keeps raiders' bases. One that does not has no raid after its plan's.
  [[nodiscard]] bool IsKept() const noexcept
  {
    return m_kept;
  }

  /// The base that stands; nothing between a fall and the base that follows it.
  [[nodiscard]] std::optional<CommonLogic::BodyId> Standing() const noexcept
  {
    return m_standing;
  }

  /// Whether the base that stands raids the home again and again.
  [[nodiscard]] bool RaidsRecur() const noexcept
  {
    return m_raidsRecur;
  }

  /// Starts keeping them in _universe, whose first base is _base, one of its lone bodies. Without a
  /// _firstRaid none of the bases raids. Where _base _stands, its raids leave at _firstRaid and every RECURRING_RAID_INTERVAL_DAYS after: the next of
  /// those moments that is not past, so a run taken up late flies none of the raids it missed. Where
  /// it has fallen already, the next base stands RAIDER_BASE_FOLLOWS_DAYS from now. False, and
  /// nothing kept, when they are kept already or _base is no lone body.
  bool Keep(Universe& _universe, CommonLogic::BodyId _base, bool _stands, std::optional<CommonLogic::SimTime> _firstRaid);

  /// A universe that keeps bases that do not raid has them raid from now on (D435): the one that stands as
  /// Keep has it, from the next of the moments _firstRaid starts, and every one that follows. False, and
  /// nothing changed, when it keeps none or they raid already.
  bool StartRaids(Universe& _universe, CommonLogic::SimTime _firstRaid);

  /// EventKind::RaidLaunch for the base _subject: a raid leaves it for the home, and the next is
  /// scheduled. No raid leaves for a home that is besieged or recovers from a sack (D435); it stays in its
  /// base until the next. Nothing when that base no longer stands.
  void Launch(Universe& _universe, std::uint32_t _subject);

  /// EventKind::RaiderBaseStands: the next base stands, and the raiders left make it their home.
  void Stand(Universe& _universe);

  /// The meetings of one event: the standing base falls when the raiders lost a fight at it and none
  /// of them is left there.
  void Fought(Universe& _universe, std::span<const Clash> _clashes);

  /// _force has landed: a raider at a base that fell, whose home is the base that stands, flies on to it.
  void Landed(Universe& _universe, CommonLogic::ForceId _force) const;

  /// The pending events of the bases, counted as a save is checked.
  struct PendingEvents
  {
    std::uint32_t launches = 0; // of the standing base
    std::uint32_t stands = 0;
  };

  /// Whether _event, a RaidLaunch or a RaiderBaseStands, is one the bases may hold; it is counted in _pending.
  [[nodiscard]] bool Count(const Universe& _universe, const Event& _event, PendingEvents& _pending) const;

  /// Whether the state fits _universe and the events counted in _pending.
  [[nodiscard]] bool IsConsistent(const Universe& _universe, const PendingEvents& _pending) const;

  /// The section of the save (ADR-006): a byte of flags, 1 for a base that stands and 2 for
  /// raids that recur, and then the standing base's body. Reading it means the universe keeps bases.
  /// A universe that keeps none writes 4 alone, where a later section follows, and reading that keeps none.
  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  /// The standing base's next raid, at the first moment from _firstRaid on, every
  /// RECURRING_RAID_INTERVAL_DAYS, that is not past.
  void ScheduleRaid(Universe& _universe, CommonLogic::SimTime _firstRaid) const;

  bool m_kept = false;
  bool m_raidsRecur = false;
  std::optional<CommonLogic::BodyId> m_standing;
};

} // namespace GameLogic
