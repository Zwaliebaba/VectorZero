#pragma once

#include "Ids.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

struct LastTransmission;
struct OperationReport;
struct OutpostReport;
struct ResearchReport;
struct SettlementFight;
struct SituationReport;

/// What an entry of the chronicle says happened. The values are saved, so they are never renumbered.
enum class ChronicleKind : std::uint8_t
{
  Built = 0,       // what: the ModuleKind; amount: its level
  ShipBuilt = 1,   // what: the ShipKind
  Researched = 2,  // what: the ResearchItem
  Surveyed = 3,    // the body
  Founded = 4,     // the body
  Traced = 5,      // where raids fly from: the body
  Found = 6,       // what: the DiscoveryRecord
  RaidArrived = 7, // raiders at the body, a settlement
  Besieged = 8,    // the body
  SiegeEnded = 9,  // the body, which stands
  Fought = 10,     // a fight at the body, a strike's or a settlement's; what: the FOUGHT_ bits; amount: its own points lost
  Fell = 11        // the body; what: a ChronicleFall
};

inline constexpr std::uint8_t CHRONICLE_KIND_COUNT = 12;

/// The bits of Fought's `what`.
inline constexpr std::uint8_t FOUGHT_BATTLE = 1; // neither side refused battle
inline constexpr std::uint8_t FOUGHT_HELD = 2;   // its side held the field
inline constexpr std::uint8_t FOUGHT_LOST = 4;   // no word came of it, and none will

/// How a settlement of Fell went, in its `what`.
enum class ChronicleFall : std::uint8_t
{
  Taken = 0,
  Sacked = 1, // a home: the raiders left with what they took
  Scuttled = 2
};

/// One thing that happened, as its seat heard of it: when it happened there, and when word of it came.
/// It holds what the words need and none of the words.
struct ChronicleEntry
{
  ChronicleKind kind = ChronicleKind::Built;
  std::uint8_t what = 0;
  std::uint8_t amount = 0;
  BodyId body;
  SimTime at;
  SimTime heard;

  void Serialize(NeuronCore::SaveArchive& _archive);

  [[nodiscard]] friend bool operator==(const ChronicleEntry&, const ChronicleEntry&) noexcept = default;
};

/// The bytes of one entry in a save.
inline constexpr std::size_t CHRONICLE_ENTRY_BYTES = 1 + 1 + 1 + 2 + 8 + 8;

/// What a seat has heard happen, in the order the word came. A view that keeps one writes it as reports
/// reach it, so it misses nothing of the time the player is away. It never holds what the seat was not
/// told (D27), and nothing in it changes a rule.
class Chronicle
{
public:
  [[nodiscard]] std::span<const ChronicleEntry> Entries() const noexcept
  {
    return m_entries;
  }

  void Add(const ChronicleEntry& _entry);

  /// What _report says that the report before it, _before, did not: each level finished and each ship
  /// built. _known tells a ship that is new to this outpost and not to the seat.
  void Compare(const OutpostReport& _before, const OutpostReport& _report, SimTime _heard, std::span<const std::uint32_t> _known);
  /// Each item researched since _before.
  void Compare(const ResearchReport& _before, const ResearchReport& _report, BodyId _lab, SimTime _heard);
  /// What _report says of its situation that _before, the last heard of it or null, did not.
  void Compare(const SituationReport* _before, const SituationReport& _report, SimTime _heard);
  void Hear(const OperationReport& _report, SimTime _heard);
  /// A fight at _settlement, the empire's own.
  void Hear(BodyId _settlement, const SettlementFight& _fight, SimTime _heard);
  void Hear(const LastTransmission& _transmission, SimTime _heard);

  /// Puts the entries in the order their word came, those of one moment by when they happened.
  void Order();

  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  std::vector<ChronicleEntry> m_entries;
};

} // namespace CommonLogic
