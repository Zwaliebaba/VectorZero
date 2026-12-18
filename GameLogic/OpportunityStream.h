#pragma once

#include "EventQueue.h"
#include "Ids.h"
#include "OpportunityOffer.h"
#include "Random.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace GameLogic
{

class Universe;
struct TraderGoods;

/// The stream of opportunities of D120 (Game/Outpost-Modules.md 3.1; SA.4, ADR-033). Each arises at its origin:
/// the first inside the first session (D262), and the rest about every OPPORTUNITY_EVERY_MINUTES from
/// the end of the first session. Its light carries it to the seat, where it is offered; it is taken
/// or declined there, or expires. A taken one is carried out where the seat's answer lands, at the
/// region that pays for it.
///
/// Its times and kinds come from a PCG32 of its own, seeded with OPPORTUNITY_SEED, so every run sees
/// the same stream whatever the run's own seed. It is state of the universe, changed only inside
/// events and by the seat's answers, and saved with it (ADR-005, ADR-006).
class OpportunityStream
{
public:
  /// The generator's stream of OPPORTUNITY_SEED, apart from any other a run draws on.
  static constexpr std::uint64_t GENERATOR_STREAM = 120;

  /// Whether the stream has been started. A universe without one, such as Arden's, offers nothing.
  [[nodiscard]] bool IsRunning() const noexcept
  {
    return m_running;
  }

  /// Every opportunity that has arisen, in the order it arose; an opportunity's index is its events'
  /// subject.
  [[nodiscard]] std::span<const CommonLogic::OpportunityOffer> Opportunities() const noexcept
  {
    return m_opportunities;
  }

  [[nodiscard]] CommonLogic::SeatId Seat() const noexcept
  {
    return m_seat;
  }
  [[nodiscard]] CommonLogic::PlaceId Region() const noexcept
  {
    return m_region;
  }
  [[nodiscard]] CommonLogic::BodyId Origin() const noexcept
  {
    return m_origin;
  }

  /// Starts the stream: opportunities arise at _origin and are offered to _seat; _region carries out
  /// what the seat takes, from its stores. The first arises OPPORTUNITY_FIRST_ARISES_MINUTES from now
  /// (D262), and the next OPPORTUNITY_EVERY_MINUTES after _firstSessionEnds, give or take its jitter.
  /// False, and nothing started, when it is running already or _firstSessionEnds is past.
  bool Start(Universe& _universe, CommonLogic::SeatId _seat, CommonLogic::PlaceId _region, CommonLogic::BodyId _origin,
             CommonLogic::SimTime _firstSessionEnds);

  /// The seat's answer to opportunity _index, given now: taken, or declined. Nothing when it is
  /// accepted; otherwise why not, and nothing changes.
  std::optional<CommonLogic::OpportunityRefusal> Answer(Universe& _universe, CommonLogic::SeatId _seat, std::uint32_t _index, bool _take);

  // ── Its events (EventKind 32 to 35) ─────────────────────────────────────────────────────────────

  /// OpportunityOffer _index arises at its origin: its kind is drawn, its light set on its way to the
  /// seat, and the next one's time drawn and scheduled.
  void Arise(Universe& _universe, std::uint32_t _index);

  /// Its light reaches the seat: it is open, and its expiry runs from now.
  void Offer(Universe& _universe, std::uint32_t _index);

  /// It expires, if it is still open.
  void Expire(Universe& _universe, std::uint32_t _index);

  /// The seat's taking lands at the region, which carries it out, or lapses it if it cannot pay.
  void Land(Universe& _universe, std::uint32_t _index);

  /// The trader's ship _ship has docked, and its goods changed hands if _traded (D125, D140). The
  /// offer that called it, if one did, tells the seat what came of it.
  void Traded(Universe& _universe, std::uint32_t _ship, bool _traded, const TraderGoods& _goods);

  // ── Saving (ADR-006) ────────────────────────────────────────────────────────────────────────────

  void Serialize(NeuronCore::SaveArchive& _archive);

  /// What a loader counts of the stream's pending events, to check against the stream.
  struct PendingEvents
  {
    std::uint32_t arisings = 0;
    std::vector<std::uint8_t> offers;   // for each opportunity, its offers pending at its offered time
    std::vector<std::uint8_t> expiries; // its expiries pending at its expiry
    std::vector<std::uint8_t> landings; // its answers on their way
  };

  [[nodiscard]] PendingEvents NoEventsYet() const;

  /// Counts _event, one of the stream's kinds, into _pending. False when it is for nothing the
  /// stream holds, or holds in another state.
  [[nodiscard]] bool Count(const Event& _event, PendingEvents& _pending) const;

  /// Whether the stream holds together with _pending, its counted events, in a universe with
  /// _bodies bodies: every opportunity on its way is offered once, every open one expires once,
  /// every taking lands once, and a running stream has its next arising pending.
  [[nodiscard]] bool IsConsistent(CommonLogic::SimTime _now, std::size_t _bodies, const PendingEvents& _pending) const;

  [[nodiscard]] friend bool operator==(const OpportunityStream&, const OpportunityStream&) noexcept = default;

private:
  /// Draws the jitter of opportunity _index and schedules its arising.
  void ScheduleArising(Universe& _universe, std::uint32_t _index);

  /// A survey find, taken: _hours off the item under way in the Lab of the region's empire (D120,
  /// ADR-033). With no Lab, or nothing under way, the hours are lost.
  void TakeHoursOffResearch(Universe& _universe, std::int64_t _hours) const;

  /// A trader's offer, taken: a trader's ship leaves another body of the home bound group for the
  /// home base of the region's empire, and the goods change hands when it docks (D125, D139,
  /// ADR-032, ADR-033). The ship's index; nothing, with no ship sent, when the empire has no home
  /// base, its group has no other body, or the flight cannot be planned.
  std::optional<std::uint32_t> CallTrader(Universe& _universe, const CommonLogic::OpportunityOffer& _offer) const;

  /// What the region does with a taking that has landed: pays for it and carries it out, or lapses it.
  void CarryOut(Universe& _universe, std::uint32_t _index);

  /// Tells the seat where opportunity _index stands now: from the seat itself, or from the region
  /// when the region carried it out (ADR-033).
  void Report(Universe& _universe, std::uint32_t _index, bool _fromRegion) const;

  bool m_running = false;
  CommonLogic::SeatId m_seat;
  CommonLogic::PlaceId m_region;
  CommonLogic::BodyId m_origin;
  CommonLogic::SimTime m_firstSessionEnds;
  NeuronCore::Random m_random{CommonLogic::OPPORTUNITY_SEED, GENERATOR_STREAM};
  std::vector<CommonLogic::OpportunityOffer> m_opportunities;
};

} // namespace GameLogic
