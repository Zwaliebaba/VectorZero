#pragma once

#include "EventQueue.h"
#include "Ids.h"
#include "Report.h"
#include "ShipKind.h"
#include "SimTime.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

class Universe;

/// The sites of the missing radio in the first week's Valen: a dark wreck at the home body, a service rack
/// at the near moon and, where it is kept too, a landing pad with a dark hull beside it on the far body the
/// crate went to; one to a body, and which of the records one empire has found. The mount
/// is found by a survey ship that inspects the wreck. The signal is heard by the empire's first survey of
/// the rack's body, or by its first settlement there when no survey heard it. The crate is found by a
/// survey ship that inspects the rack, once the signal has been heard there. The pad and its hull go as
/// the signal and its rack do, and so do the door at the farthest body, where it is kept, and its threshold.
/// The tallies are read in the first raiders' base to fall. The records of the old war, where they are kept,
/// are found at home by the first research done, the first Defenses built there and the first trade; and on
/// the moon beside the far body, where the system has it, a shelter and its notebook as the pad and its
/// hull. Each is found once, and its report leaves the
/// body for every seat of the empire by light.
///
/// It is state of the universe, changed only inside events, and saved with it (ADR-005, ADR-006). A
/// universe that keeps none, such as Arden's (D86), has no such events and saves no such bytes.
class DiscoverySites
{
public:
  /// Whether the universe keeps the sites.
  [[nodiscard]] bool IsKept() const noexcept
  {
    return m_kept;
  }

  /// Whether _record has been found, whether or not a seat has heard of it yet.
  [[nodiscard]] bool IsObserved(CommonLogic::DiscoveryRecord _record) const noexcept;

  /// Starts keeping them in _universe for _empire: the wreck at _wreck and the rack at _rack. An empire
  /// that has surveyed _rack already, or has a settlement there, hears the signal now, once, from there;
  /// nothing else is found. False, and nothing kept, when they are kept already or the bodies are not two
  /// of the system's.
  bool Keep(Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::BodyId _wreck, CommonLogic::BodyId _rack);

  /// Adds the pad at _pad to sites that are kept. An empire that has surveyed _pad already, or has a
  /// settlement there, sees it now, once. False, and nothing changed, when it is kept already, no sites
  /// are, or _pad is another site's body or none of the system's.
  bool KeepPad(Universe& _universe, CommonLogic::BodyId _pad);

  /// The body the pad is on, where it is kept.
  [[nodiscard]] std::optional<CommonLogic::BodyId> PadBody() const noexcept
  {
    return m_pad;
  }

  /// Adds the door at _door to sites that are kept, and with it the tallies, which name its body. An empire
  /// that has surveyed _door already, or has a settlement there, sees it now, once; where a raiders' base
  /// fell already, at _fallen, its tallies are read now. False, and nothing changed, when it is kept
  /// already, no sites are, or _door is another site's body or none of the system's.
  bool KeepDoor(Universe& _universe, CommonLogic::BodyId _door, std::optional<CommonLogic::BodyId> _fallen);

  /// The body the door is at, where it is kept.
  [[nodiscard]] std::optional<CommonLogic::BodyId> DoorBody() const noexcept
  {
    return m_door;
  }

  /// Adds the records of the old war to sites that are kept, with the shelter at _shelter, or without one
  /// in a system that has no such body. An empire that has researched anything, or has Defenses at home,
  /// reads those records now, once, and one that has surveyed _shelter or has a settlement there sees it; a
  /// trade comes again, so its record waits for the next. False, and nothing changed, when they are kept
  /// already, no sites are, or _shelter is another site's body or none of the system's.
  bool KeepOldWar(Universe& _universe, std::optional<CommonLogic::BodyId> _shelter);

  /// Whether the records of the old war are kept.
  [[nodiscard]] bool KeepsOldWar() const noexcept
  {
    return m_oldWar;
  }

  /// The body the shelter is on, where it is kept.
  [[nodiscard]] std::optional<CommonLogic::BodyId> ShelterBody() const noexcept
  {
    return m_shelter;
  }

  /// _empire has done, now, what finds _record at its home: the minute, the drill or the half. It is found
  /// the first time, where the records of the old war are kept.
  void FoundAtHome(Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::DiscoveryRecord _record);

  /// The raiders' base at _body has fallen, now: the first time, its tallies are read there.
  void BaseFell(Universe& _universe, CommonLogic::BodyId _body);

  /// Why a survey ship of _empire docked at _here may not inspect the site at _to; nothing when it may.
  [[nodiscard]] std::optional<CommonLogic::SendRefusal> RefusalFor(const Universe& _universe, CommonLogic::EmpireId _empire,
                                                                   CommonLogic::BodyId _here, CommonLogic::BodyId _to) const;

  /// _ship, which may, begins to inspect the site at its body: its base's region pays, and it is busy
  /// there until the moment returned.
  CommonLogic::SimTime Begin(Universe& _universe, std::uint32_t _ship);

  /// EventKind::InspectionDone: _ship's inspection, due at _ends, is over. It is docked again, and what it
  /// found leaves for the seats. A ship that was lost finds nothing, and its site may be inspected again.
  void Done(Universe& _universe, std::uint32_t _ship, CommonLogic::SimTime _ends);

  /// A ship of _empire has surveyed _body, or _empire has founded a settlement there, now: at the rack's
  /// body the signal is heard, and at the pad's, the door's or the shelter's that is seen, the first time.
  void Reached(Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::BodyId _body);

  /// When _ship's inspection ends, or nothing for a ship that is not inspecting.
  [[nodiscard]] std::optional<CommonLogic::SimTime> EndsFor(std::uint32_t _ship) const noexcept;

  /// The pending events of the inspections under way, counted as a save is checked: a bit for each.
  struct PendingEvents
  {
    std::uint32_t done = 0;
  };

  /// Whether _event, an InspectionDone, is of an inspection under way; it is counted in _pending.
  [[nodiscard]] bool Count(const Event& _event, PendingEvents& _pending) const;

  /// Whether the state fits _universe and the events counted in _pending.
  [[nodiscard]] bool IsConsistent(const Universe& _universe, const PendingEvents& _pending) const;

  /// The section of the save (ADR-006): a byte of flags, one bit for each of the first five records found,
  /// one where the door is kept, one where the records of the old war are and the highest where the pad is;
  /// the empire; the wreck's body, the rack's and, where it is kept, the pad's; where the door is kept, its
  /// body and a byte of flags for the later records; where the old war's are, a byte of flags for them, the
  /// highest where the shelter is kept, and then its body; and the inspections under way, each its ship and its end. Reading it means the universe keeps
  /// the sites.
  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  /// An inspection under way. Which site it is of is where its ship is.
  struct Inspection
  {
    std::uint32_t ship = 0;
    CommonLogic::SimTime ends;
  };

  /// Whether _empire has surveyed _body, or has a settlement there.
  [[nodiscard]] static bool Knows(const Universe& _universe, CommonLogic::EmpireId _empire, CommonLogic::BodyId _body);

  /// The record a first survey or founding at _body finds, or nothing where it finds none.
  [[nodiscard]] std::optional<CommonLogic::DiscoveryRecord> FirstRecordAt(CommonLogic::BodyId _body) const noexcept;

  /// Whether _record may be found by an inspection yet: the crate, the hull, the threshold and the
  /// notebook only once what shows them is.
  [[nodiscard]] bool IsOpen(CommonLogic::DiscoveryRecord _record) const noexcept;

  /// The record the site at _body gives, or nothing where there is no site.
  [[nodiscard]] std::optional<CommonLogic::DiscoveryRecord> RecordAt(CommonLogic::BodyId _body) const noexcept;

  /// _record is found at _body now: its report leaves for every seat of the empire.
  void Observe(Universe& _universe, CommonLogic::DiscoveryRecord _record, CommonLogic::BodyId _body);

  bool m_kept = false;
  bool m_oldWar = false;        // whether the records of the old war are kept
  std::uint16_t m_observed = 0; // a bit for each record found, the first for the mount
  CommonLogic::EmpireId m_empire;
  CommonLogic::BodyId m_wreck;
  CommonLogic::BodyId m_rack;
  std::optional<CommonLogic::BodyId> m_pad;
  std::optional<CommonLogic::BodyId> m_door;
  std::optional<CommonLogic::BodyId> m_shelter;
  std::vector<Inspection> m_inspections; // in the order they began, one to a site at most
};

} // namespace GameLogic
