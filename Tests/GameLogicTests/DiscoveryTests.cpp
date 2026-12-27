#include "pch.h"

#include "ChamberlainHint.h"
#include "Chronicle.h"
#include "Discovery.h"
#include "DiscoverySites.h"
#include "EventQueue.h"
#include "FirstWeek.h"
#include "HostedRun.h"
#include "Ids.h"
#include "LightDelay.h"
#include "Message.h"
#include "Module.h"
#include "Order.h"
#include "Outpost.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "RaidPlan.h"
#include "Report.h"
#include "RulersDesk.h"
#include "RunLog.h"
#include "RunRecorder.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "Ship.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StageASave.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "Universe.h"
#include "Valen.h"
#include "Vec2.h"
#include "WeekBeforeTheBases.h"
#include "World.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::DiscoveryRecord;
using CommonLogic::ModuleKind;
using CommonLogic::SendRefusal;
using CommonLogic::ShipErrand;
using CommonLogic::ShipKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::FirstWeekTime;

namespace GameLogicTests
{

namespace
{

constexpr std::uint64_t SEED = 20261222;
constexpr std::uint64_t STREAM = 6;
constexpr CommonLogic::EmpireId EMPIRE{0};

constexpr SimDuration INSPECTION = SimDuration::Minutes(CommonLogic::INSPECTION_MINUTES);
constexpr SimDuration MINUTE = SimDuration::Minutes(1);

// What the section of the sites takes in a save with no inspection under way and nothing heard: the flags,
// the empire, the two bodies and the count of the inspections; then a count for each place.
constexpr std::size_t SITES_BYTES = 1 + 1 + 2 + 2 + 8;
constexpr std::size_t PAD_BYTES = 2;      // the pad's body, where it is kept
constexpr std::size_t DOOR_BYTES = 2 + 1; // the door's body and the later records' flags, where it is kept
constexpr std::size_t OLD_WAR_BYTES = 1;  // the flags of the old war's records, where they are kept
constexpr std::size_t SHELTER_BYTES = 2;  // the shelter's body, where it is kept too
constexpr std::size_t PLACE_BYTES = 8;
constexpr std::size_t INSPECTION_BYTES = 4 + 8;
constexpr std::size_t READING_BYTES = 1 + 2 + 8 + 8;

/// What _value holds, which a test that goes on needs.
template <typename T> [[nodiscard]] T Need(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("Nothing where the test needs something.");
  }
  return *_value;
}

[[nodiscard]] SimTime Need(const std::expected<SimTime, SendRefusal>& _sent)
{
  if (!_sent.has_value())
  {
    throw std::logic_error("A ship the test needs sent was refused.");
  }
  return *_sent;
}

[[nodiscard]] bool Refused(const std::expected<SimTime, SendRefusal>& _sent, SendRefusal _why)
{
  return !_sent.has_value() && _sent.error() == _why;
}

[[nodiscard]] GameLogic::Universe Load(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  std::optional<GameLogic::Universe> loaded = GameLogic::Universe::Load(reader);
  if (!loaded.has_value())
  {
    throw std::logic_error("A save the test needs was refused.");
  }
  return std::move(*loaded);
}

[[nodiscard]] bool Loads(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  return GameLogic::Universe::Load(reader).has_value();
}

[[nodiscard]] GameLogic::Universe SaveAndLoad(const GameLogic::Universe& _universe)
{
  return Load(_universe.Save().Bytes());
}

/// The test layout, as ShipTests has it: an outpost on Arden's Halla, standing for Cradle, with a Shipyard
/// that builds every ship and a seat there; Brask, 400,000 km off in its group, stands for Veil, Tuve is a
/// third body of the group, and Vesper Works is far. The wreck is at Halla and the rack at Brask.
struct Game
{
  GameLogic::Universe universe{SEED, STREAM};
  CommonLogic::PlaceId region;
  std::uint32_t propellant = 0;
  std::uint32_t outpost = 0;
  CommonLogic::SeatId seat;

  [[nodiscard]] BodyId Body(std::string_view _name) const
  {
    return Need(universe.System().FindBody(_name));
  }
  [[nodiscard]] BodyId Cradle() const
  {
    return Body("Halla");
  }
  [[nodiscard]] BodyId Veil() const
  {
    return Body("Brask");
  }
  [[nodiscard]] std::int64_t Propellant() const
  {
    return universe.PoolAmountTenths(propellant);
  }
  [[nodiscard]] const CommonLogic::PlaceView& View() const
  {
    return universe.View(seat);
  }
  [[nodiscard]] const GameLogic::DiscoverySites& Sites() const
  {
    return universe.KeptSites();
  }
  [[nodiscard]] const GameLogic::Ship& ShipAt(std::size_t _ship) const
  {
    return universe.Ships()[_ship];
  }
  void AtTime(SimTime _time)
  {
    static_cast<void>(universe.AdvanceTo(_time));
  }
  [[nodiscard]] std::expected<SimTime, SendRefusal> Inspect(std::uint32_t _ship, BodyId _body)
  {
    return universe.SendShip(_ship, _body, ShipErrand::Inspect);
  }
  /// _ship flies to _body on _errand, and the run is taken to its landing.
  SimTime Fly(std::uint32_t _ship, BodyId _body, ShipErrand _errand)
  {
    const SimTime lands = Need(universe.SendShip(_ship, _body, _errand));
    AtTime(lands);
    return lands;
  }
  /// _ship inspects the site at _body, and the run is taken to the end of it.
  SimTime InspectThrough(std::uint32_t _ship, BodyId _body)
  {
    const SimTime ends = Need(Inspect(_ship, _body));
    AtTime(ends);
    return ends;
  }
};

/// The game an hour in, with _ships built in the order given and docked at Halla. The sites are kept
/// unless _kept says not.
[[nodiscard]] Game MakeGame(std::initializer_list<ShipKind> _ships, bool _kept = true)
{
  Game game;
  GameLogic::Universe& universe = game.universe;
  const BodyId cradle = game.Cradle();
  game.region = universe.AddRegion(EMPIRE, cradle);
  const std::uint32_t materials = universe.AddPool(400 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Materials);
  game.propellant = universe.AddPool(80 * CommonLogic::TENTHS_PER_UNIT, 0, CommonLogic::Resource::Propellant);
  const bool assigned = universe.AssignPool(game.region, materials) && universe.AssignPool(game.region, game.propellant);
  const std::optional<GameLogic::SettlementId> settlement =
    universe.AddSettlement(EMPIRE, cradle, game.region, CommonLogic::SettlementKind::Home, {});
  const std::optional<CommonLogic::SeatId> seat = universe.AddSeat(EMPIRE, cradle);
  if (!assigned || !settlement.has_value() || !seat.has_value())
  {
    throw std::logic_error("The outpost's settlement was refused.");
  }
  game.seat = *seat;
  // Command 2, a Mine and an Ice works, Shipyard 2 and a Dock, in the order of ModuleKind.
  game.outpost = Need(universe.AddOutpost({*settlement, 0, 5, GameLogic::ModuleLevels{2, 1, 1, 0, 0, 0, 2, 0, 0, 1}}));
  if (!universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::SettlerShip) ||
      !universe.AddResearched(EMPIRE, CommonLogic::ResearchItem::GuardShip) ||
      (_kept && !universe.KeepDiscoverySites(EMPIRE, cradle, game.Veil())))
  {
    throw std::logic_error("The game could not be set up.");
  }
  SimTime built = SimTime::Start();
  for (const ShipKind kind : _ships)
  {
    if (!universe.OrderShip(game.outpost, kind).has_value())
    {
      throw std::logic_error("A ship was refused.");
    }
    built = built + CommonLogic::ShipBuildDuration(kind);
    game.AtTime(built);
  }
  game.AtTime(built + SimDuration::Hours(1));
  return game;
}

/// How long light takes from _from to _to, both as they stand at _at: near enough for a second's tolerance.
[[nodiscard]] double LightSeconds(const GameLogic::Universe& _universe, BodyId _from, BodyId _to, SimTime _at)
{
  return CommonLogic::Distance(_universe.System().BodyPositionAt(_from, _at.InSeconds()),
                               _universe.System().BodyPositionAt(_to, _at.InSeconds())) /
         CommonLogic::SPEED_OF_LIGHT_METERS_PER_SECOND;
}

/// How many reports of a record are on their way in _universe.
[[nodiscard]] std::size_t ReportsOnTheirWay(const GameLogic::Universe& _universe)
{
  return static_cast<std::size_t>(std::ranges::count_if(_universe.Truth().Messages(), [](const CommonLogic::Message& _message)
                                                        { return _message.Kind() == CommonLogic::MessageKind::DiscoveryReport; }));
}

/// The first week with a Shipyard and one survey ship docked at Cradle, on day 2 at noon.
[[nodiscard]] GameLogic::FirstWeek WithASurveyShip(GameLogic::FirstWeek _week)
{
  GameLogic::Universe& universe = _week.universe;
  if (!universe.AdvanceTo(SimTime::Start() + MINUTE) || !universe.OrderBuild(_week.start.outpost, ModuleKind::Shipyard, 3).has_value() ||
      !universe.AdvanceTo(FirstWeekTime(2, 8)) || !universe.OrderShip(_week.start.outpost, ShipKind::Survey).has_value() ||
      !universe.AdvanceTo(FirstWeekTime(2, 12)) || universe.Ships().size() != 1)
  {
    throw std::logic_error("The week has no survey ship.");
  }
  return _week;
}

/// The first week as a build from before the sites made it: with the raiders' bases, and without the sites.
[[nodiscard]] GameLogic::FirstWeek MakeWeekBeforeTheSites()
{
  return MakeWeekBeforeTheBases(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM, true);
}

/// The universe a hosted run holds, read from its own save.
[[nodiscard]] GameLogic::Universe HeldBy(const GameLogic::HostedRun& _run)
{
  return Load(_run.SaveBytes());
}

/// The ship _ship of the home base, as the seat's latest report of the base has it.
[[nodiscard]] CommonLogic::ShipReport Reported(const CommonLogic::PlaceView& _view, std::uint32_t _ship)
{
  const auto outposts = _view.Outposts();
  if (outposts.empty())
  {
    throw std::logic_error("No base has reported.");
  }
  const std::vector<CommonLogic::ShipReport>& fleet = outposts.front().report.fleet;
  const auto found = std::ranges::find(fleet, _ship, &CommonLogic::ShipReport::ship);
  if (found == fleet.end())
  {
    throw std::logic_error("The base reports no such ship.");
  }
  return *found;
}

} // namespace

TEST_CLASS(DiscoveryTests)
{
public:
  // The three records in the order the story tells them: the wreck at home, the signal with the first
  // survey of Veil, the rack at Veil. Each leaves its body as it is found and is heard by light, and the
  // seat keeps them in the order of the records.
  TEST_METHOD(TheMountThenTheSignalThenTheCrate)
  {
    Game game = MakeGame({ShipKind::Survey});
    const BodyId cradle = game.Cradle();
    const BodyId veil = game.Veil();
    Assert::IsTrue(game.Sites().IsKept() && game.View().Discoveries().empty());
    Assert::IsTrue(CommonLogic::SiteToInspect(game.View(), cradle, cradle) == DiscoveryRecord::Mount);
    Assert::IsFalse(CommonLogic::SiteToInspect(game.View(), veil, cradle).has_value(), L"Nothing says a rack is there");
    Assert::IsTrue(CommonLogic::CanInspectFrom(Reported(game.View(), 0), cradle));

    // The wreck: half an hour's work where the ship is docked, and no flight.
    const SimTime began = game.universe.Now();
    const SimTime mountAt = Need(game.Inspect(0, cradle));
    Assert::IsTrue(mountAt == began + INSPECTION);
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Inspecting && game.ShipAt(0).body == cradle &&
                   !game.ShipAt(0).flight.has_value());
    game.AtTime(began + SimDuration::Milliseconds(1)); // its base's report, sent as it began, is with the seat
    const CommonLogic::ShipReport busy = Reported(game.View(), 0);
    Assert::IsTrue(busy.status == CommonLogic::ShipStatus::Inspecting && busy.ends == mountAt && busy.errand == ShipErrand::Inspect &&
                   busy.body == cradle);
    Assert::IsFalse(CommonLogic::CanInspectFrom(busy, cradle));
    game.AtTime(mountAt - SimDuration::Milliseconds(1));
    Assert::IsFalse(game.Sites().IsObserved(DiscoveryRecord::Mount));
    Assert::IsTrue(game.View().Discoveries().empty());
    game.AtTime(mountAt);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Mount));
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Docked && game.ShipAt(0).errand == ShipErrand::Move);
    const CommonLogic::ShipReport free = Reported(game.View(), 0);
    Assert::IsTrue(free.status == CommonLogic::ShipStatus::Docked && !free.ends.has_value() && free.errand == ShipErrand::Move);
    // The seat is at the wreck's body, so it hears at once.
    const CommonLogic::DiscoveryReading* mount = game.View().FindDiscovery(DiscoveryRecord::Mount);
    Assert::IsTrue(mount != nullptr && mount->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Mount, cradle, mountAt} &&
                   mount->received == mountAt);
    Assert::IsFalse(CommonLogic::SiteToInspect(game.View(), cradle, cradle).has_value());
    Assert::IsTrue(Refused(game.Inspect(0, cradle), SendRefusal::Inspected));

    // The signal: with the report of the first survey of Veil, from Veil, at the same moment.
    const SimTime signalAt = game.Fly(0, veil, ShipErrand::Survey);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Signal));
    Assert::IsTrue(game.View().FindDiscovery(DiscoveryRecord::Signal) == nullptr && game.View().FindSurvey(veil) == nullptr);
    Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(game.universe));
    game.AtTime(signalAt + MINUTE);
    const CommonLogic::DiscoveryReading* signal = game.View().FindDiscovery(DiscoveryRecord::Signal);
    const CommonLogic::SurveyReading* survey = game.View().FindSurvey(veil);
    Assert::IsTrue(signal != nullptr && survey != nullptr);
    Assert::IsTrue(signal->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, veil, signalAt});
    Assert::IsTrue(signal->received == survey->received && signal->received > signalAt);
    Assert::IsTrue(CommonLogic::SiteToInspect(game.View(), veil, cradle) == DiscoveryRecord::Crate);

    // The crate: the same work at the rack, heard as late as light is from Veil.
    const SimTime crateAt = game.InspectThrough(0, veil);
    Assert::IsTrue(crateAt == signalAt + MINUTE + INSPECTION);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Crate) && game.View().FindDiscovery(DiscoveryRecord::Crate) == nullptr);
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Docked && game.ShipAt(0).body == veil);
    game.AtTime(crateAt + MINUTE);
    const CommonLogic::DiscoveryReading* crate = game.View().FindDiscovery(DiscoveryRecord::Crate);
    Assert::IsTrue(crate != nullptr && crate->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Crate, veil, crateAt});
    const double delaySeconds = (crate->received - crate->report.observed).InSeconds();
    Assert::AreEqual(LightSeconds(game.universe, veil, cradle, crateAt), delaySeconds, 0.01);
    Assert::IsTrue(delaySeconds > 1.0, L"Veil is more than a light second off");

    const std::span<const CommonLogic::DiscoveryReading> held = game.View().Discoveries();
    Assert::IsTrue(held.size() == 3 && held[0].report.record == DiscoveryRecord::Mount &&
                   held[1].report.record == DiscoveryRecord::Signal && held[2].report.record == DiscoveryRecord::Crate);
    Assert::IsFalse(CommonLogic::SiteToInspect(game.View(), veil, cradle).has_value());
    Assert::IsTrue(Refused(game.Inspect(0, veil), SendRefusal::Inspected));
    Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(game.universe));
    Assert::AreEqual(game.universe.StateHash(), SaveAndLoad(game.universe).StateHash());
  }

  // Veil first, then its rack, and the wreck last: the records do not wait for one another but the crate
  // for the signal, and the seat still holds them in the order of the records.
  TEST_METHOD(TheSignalAndTheCrateBeforeTheMount)
  {
    Game game = MakeGame({ShipKind::Survey});
    const BodyId cradle = game.Cradle();
    const BodyId veil = game.Veil();
    const SimTime signalAt = game.Fly(0, veil, ShipErrand::Survey);
    const SimTime crateAt = game.InspectThrough(0, veil);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Crate) && !game.Sites().IsObserved(DiscoveryRecord::Mount));
    game.AtTime(crateAt + MINUTE);
    Assert::IsTrue(game.View().Discoveries().size() == 2 && CommonLogic::SiteToInspect(game.View(), cradle, cradle).has_value());

    static_cast<void>(game.Fly(0, cradle, ShipErrand::Move));
    const SimTime mountAt = game.InspectThrough(0, cradle);
    const std::span<const CommonLogic::DiscoveryReading> held = game.View().Discoveries();
    Assert::IsTrue(held.size() == 3);
    Assert::IsTrue(held[0].report == CommonLogic::DiscoveryReport{DiscoveryRecord::Mount, cradle, mountAt});
    Assert::IsTrue(held[1].report == CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, veil, signalAt});
    Assert::IsTrue(held[2].report == CommonLogic::DiscoveryReport{DiscoveryRecord::Crate, veil, crateAt});
    Assert::IsTrue(held[0].received > held[2].received && held[2].received > held[1].received);
  }

  // The far body the crate went to: its first survey sees the pad, and only then is the hull beside it a
  // site. It waits for none of the other records, and the bytes of the sites hold it.
  TEST_METHOD(ThePadThenTheHull)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
    const BodyId marrow = game.Body("Vesper Works");
    Assert::IsFalse(game.universe.KeepDiscoveryPad(game.Cradle()) || game.universe.KeepDiscoveryPad(game.Veil()) ||
                    game.universe.KeepDiscoveryPad(BodyId{999}));
    const std::vector<std::byte> without = game.universe.Save().Bytes();
    Assert::IsTrue(Load(without).Save().Bytes() == without && !Load(without).KeptSites().PadBody().has_value());
    Assert::IsTrue(game.universe.KeepDiscoveryPad(marrow) && !game.universe.KeepDiscoveryPad(marrow));
    const std::vector<std::byte> idle = game.universe.Save().Bytes();
    Assert::AreEqual(without.size() + PAD_BYTES, idle.size());
    Assert::IsTrue(Load(idle).Save().Bytes() == idle && Load(idle).KeptSites().PadBody() == marrow);
    const std::size_t flags = idle.size() - game.universe.Truth().PlaceCount() * PLACE_BYTES - SITES_BYTES - PAD_BYTES;
    const auto with = [&](std::size_t _at, std::uint8_t _value)
    {
      std::vector<std::byte> bytes = idle;
      bytes[_at] = std::byte{_value};
      return bytes;
    };
    Assert::IsTrue(idle[flags] == std::byte{0x80} && Loads(with(flags, 0x88)), L"The pad seen");
    Assert::IsFalse(Loads(with(flags, 0x90)), L"The hull is not found before the pad");
    Assert::IsFalse(Loads(with(flags, 0xC0)), L"The old war's records have a byte of their own");
    Assert::IsFalse(Loads(with(flags + 6, static_cast<std::uint8_t>(game.Veil().index))), L"One body for two sites");

    // A ship that only goes there sees nothing; the survey does.
    static_cast<void>(game.Fly(1, marrow, ShipErrand::Move));
    Assert::IsTrue(Refused(game.Inspect(1, marrow), SendRefusal::NoSite));
    const SimTime padAt = game.Fly(0, marrow, ShipErrand::Survey);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Pad) && !game.Sites().IsObserved(DiscoveryRecord::Crate));
    const SimTime hullAt = Need(game.Inspect(1, marrow));
    Assert::IsTrue(Refused(game.Inspect(0, marrow), SendRefusal::Inspected));
    game.universe = SaveAndLoad(game.universe);
    game.AtTime(hullAt);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Hull));
    Assert::AreEqual(game.universe.StateHash(), SaveAndLoad(game.universe).StateHash());
    game.AtTime(hullAt + SimDuration::Days(1));
    const CommonLogic::DiscoveryReading* pad = game.View().FindDiscovery(DiscoveryRecord::Pad);
    const CommonLogic::DiscoveryReading* hull = game.View().FindDiscovery(DiscoveryRecord::Hull);
    Assert::IsTrue(pad != nullptr && pad->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Pad, marrow, padAt});
    Assert::IsTrue(hull != nullptr && hull->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Hull, marrow, hullAt} &&
                   hull->received > hullAt);
    Assert::IsFalse(CommonLogic::SiteToInspect(game.View(), marrow, game.Cradle()).has_value());
    Assert::IsTrue(Refused(game.Inspect(0, marrow), SendRefusal::Inspected));
  }

  // The farthest body: its first survey sees the door, and only then can a survey ship look at what it opens
  // on. The first raiders' base to fall leaves its tallies, and no later one. A save without the door keeps
  // its bytes, and one with it holds all eight records.
  TEST_METHOD(TheTalliesTheDoorAndItsThreshold)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
    const BodyId reach = game.Body("Vesper Works");
    const BodyId tuve = game.Body("Tuve");
    Assert::IsFalse(game.universe.KeepDiscoveryDoor(game.Cradle()) || game.universe.KeepDiscoveryDoor(game.Veil()) ||
                    game.universe.KeepDiscoveryDoor(BodyId{999}));
    const std::vector<std::byte> without = game.universe.Save().Bytes();
    Assert::IsTrue(Load(without).Save().Bytes() == without && !Load(without).KeptSites().DoorBody().has_value());
    Assert::IsTrue(game.universe.KeepDiscoveryDoor(reach) && !game.universe.KeepDiscoveryDoor(reach));
    Assert::IsFalse(game.universe.KeepDiscoveryPad(reach), L"One body for two sites");
    const std::vector<std::byte> idle = game.universe.Save().Bytes();
    Assert::AreEqual(without.size() + DOOR_BYTES, idle.size());
    Assert::IsTrue(Load(idle).Save().Bytes() == idle && Load(idle).KeptSites().DoorBody() == reach);
    const std::size_t flags = idle.size() - game.universe.Truth().PlaceCount() * PLACE_BYTES - SITES_BYTES - DOOR_BYTES;
    const std::size_t later = flags + 8;
    const auto with = [&](std::size_t _at, std::uint8_t _value)
    {
      std::vector<std::byte> bytes = idle;
      bytes[_at] = std::byte{_value};
      return bytes;
    };
    Assert::IsTrue(idle[flags] == std::byte{0x20} && idle[later] == std::byte{0});
    Assert::IsTrue(Loads(with(later, 0x01)) && Loads(with(later, 0x02)) && Loads(with(later, 0x07)));
    Assert::IsTrue(Load(with(later, 0x07)).Save().Bytes() == with(later, 0x07));
    Assert::IsFalse(Loads(with(later, 0x04)), L"The threshold is not found before the door");
    Assert::IsFalse(Loads(with(later, 0x08)), L"No record has that bit");
    Assert::IsFalse(Loads(with(flags + 6, static_cast<std::uint8_t>(game.Veil().index))), L"One body for two sites");

    static_cast<void>(game.Fly(1, reach, ShipErrand::Move));
    Assert::IsTrue(Refused(game.Inspect(1, reach), SendRefusal::NoSite));
    const SimTime doorAt = game.Fly(0, reach, ShipErrand::Survey);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Door) && !game.Sites().IsObserved(DiscoveryRecord::Tally));
    const SimTime thresholdAt = Need(game.Inspect(1, reach));
    game.universe = SaveAndLoad(game.universe);
    game.AtTime(thresholdAt);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Threshold));
    Assert::AreEqual(game.universe.StateHash(), SaveAndLoad(game.universe).StateHash());
    game.AtTime(thresholdAt + SimDuration::Days(1));
    const CommonLogic::DiscoveryReading* door = game.View().FindDiscovery(DiscoveryRecord::Door);
    const CommonLogic::DiscoveryReading* threshold = game.View().FindDiscovery(DiscoveryRecord::Threshold);
    Assert::IsTrue(door != nullptr && door->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Door, reach, doorAt});
    Assert::IsTrue(threshold != nullptr &&
                   threshold->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Threshold, reach, thresholdAt} &&
                   threshold->received > thresholdAt);
    Assert::IsTrue(Refused(game.Inspect(0, reach), SendRefusal::Inspected));

    // Kept where a base has fallen already: its tallies are read as the door is.
    Game carried = MakeGame({});
    Assert::IsTrue(carried.universe.KeepDiscoveryDoor(reach, tuve));
    Assert::IsTrue(carried.Sites().IsObserved(DiscoveryRecord::Tally) && !carried.Sites().IsObserved(DiscoveryRecord::Door));
    Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(carried.universe));
  }

  // The old war, planted at home by what the player does there: the first research done, the first Defenses
  // built and the first trade each find a record, once, and a second of any finds none.
  TEST_METHOD(TheOldWarIsReadAtHome)
  {
    GameLogic::FirstWeek week = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM);
    GameLogic::Universe& universe = week.universe;
    const auto deliver = [&]
    {
      const SimTime at = universe.Now() + MINUTE;
      Assert::IsTrue(universe.ScheduleDelivery(week.start.materials, at, 200 * CommonLogic::TENTHS_PER_UNIT) &&
                     universe.ScheduleDelivery(week.start.propellant, at, 200 * CommonLogic::TENTHS_PER_UNIT) && universe.AdvanceTo(at));
    };
    const auto finds = [&](DiscoveryRecord _record, SimTime _at)
    {
      Assert::IsTrue(universe.AdvanceTo(_at - SimDuration::Milliseconds(1)));
      Assert::IsFalse(universe.KeptSites().IsObserved(_record));
      Assert::IsTrue(universe.AdvanceTo(_at));
      Assert::IsTrue(universe.KeptSites().IsObserved(_record));
      const CommonLogic::DiscoveryReading* const read = universe.View(week.seat).FindDiscovery(_record);
      Assert::IsTrue(read != nullptr && read->report == CommonLogic::DiscoveryReport{_record, week.cradle, _at} && read->received == _at);
      Assert::AreEqual(universe.StateHash(), SaveAndLoad(universe).StateHash());
    };
    Assert::IsTrue(universe.AdvanceTo(SimTime::Start() + MINUTE));

    const std::optional<std::uint32_t> trader = universe.DispatchTrader(
      week.start.outpost, week.veil, {{0, 4 * CommonLogic::TENTHS_PER_UNIT}, {6 * CommonLogic::TENTHS_PER_UNIT, 0}});
    const std::optional<CommonLogic::Flight> flight = universe.Ships()[Need(trader)].flight;
    finds(DiscoveryRecord::Half, Need(flight).arrival);

    deliver();
    Assert::IsTrue(universe.OrderBuild(week.start.outpost, ModuleKind::Defenses).has_value());
    finds(DiscoveryRecord::Drill, Need(universe.Outposts()[week.start.outpost].Queue().front().done));

    deliver();
    Assert::IsTrue(universe.OrderBuild(week.start.outpost, ModuleKind::Lab, 3).has_value());
    Assert::IsTrue(universe.AdvanceTo(Need(universe.Outposts()[week.start.outpost].Queue().front().done)));
    deliver();
    Assert::IsTrue(universe.OrderResearch(GameLogic::PLAYER_EMPIRE, CommonLogic::ResearchItem::SettlerShip).has_value());
    const auto researched = [&]
    {
      const GameLogic::Research* const research = universe.ResearchOf(GameLogic::PLAYER_EMPIRE);
      return Need(research != nullptr && !research->Queue().empty() ? research->Queue().front().done : std::nullopt);
    };
    finds(DiscoveryRecord::Minute, researched());

    // A second trade, a second research: no record, and none of them opens a site at home.
    Assert::AreEqual(std::size_t{3}, universe.View(week.seat).Discoveries().size());
    deliver();
    Assert::IsTrue(universe.OrderResearch(GameLogic::PLAYER_EMPIRE, CommonLogic::ResearchItem::GuardShip).has_value());
    Assert::IsTrue(
      universe.DispatchTrader(week.start.outpost, week.veil, {{0, 4 * CommonLogic::TENTHS_PER_UNIT}, {6 * CommonLogic::TENTHS_PER_UNIT, 0}})
        .has_value());
    Assert::IsTrue(universe.AdvanceTo(researched()));
    Assert::AreEqual(std::size_t{3}, universe.View(week.seat).Discoveries().size());
    Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(universe));
    Assert::IsTrue(CommonLogic::SiteToInspect(universe.View(week.seat), week.cradle, week.cradle) == DiscoveryRecord::Mount);
  }

  // Without the records of the old war, as in a build before them, the same acts find nothing.
  TEST_METHOD(TheOldWarIsReadOnlyWhereItIsKept)
  {
    Game game = MakeGame({});
    Assert::IsFalse(game.Sites().KeepsOldWar());
    Assert::IsTrue(game.universe.OrderBuild(game.outpost, ModuleKind::Defenses).has_value());
    game.AtTime(Need(game.universe.Outposts()[game.outpost].Queue().front().done));
    Assert::AreEqual(1, game.universe.Outposts()[game.outpost].Level(ModuleKind::Defenses));
    Assert::IsTrue(game.View().Discoveries().empty() && ReportsOnTheirWay(game.universe) == 0);
  }

  // The moon beside Marrow: its first survey sees the shelter, and only then is the notebook in it to be
  // found. The bytes of the sites hold both, with the shelter's body or without one.
  TEST_METHOD(TheShelterThenTheNotebook)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
    const BodyId splint = game.Body("Tuve");
    Assert::IsFalse(game.universe.KeepDiscoveryOldWar(game.Cradle()) || game.universe.KeepDiscoveryOldWar(game.Veil()) ||
                    game.universe.KeepDiscoveryOldWar(BodyId{999}));
    const std::vector<std::byte> without = game.universe.Save().Bytes();
    Assert::IsTrue(Load(without).Save().Bytes() == without && !Load(without).KeptSites().KeepsOldWar());
    GameLogic::Universe bare = Load(without);
    // The setup's research was done before the records were kept: its record is found as they are.
    Assert::IsTrue(bare.KeepDiscoveryOldWar(std::nullopt) && !bare.KeepDiscoveryOldWar(splint));
    Assert::IsTrue(bare.KeptSites().IsObserved(DiscoveryRecord::Minute) && !bare.KeptSites().IsObserved(DiscoveryRecord::Drill));
    Assert::IsTrue(bare.KeptSites().KeepsOldWar() && !bare.KeptSites().ShelterBody().has_value());
    Assert::AreEqual(bare.StateHash(), SaveAndLoad(bare).StateHash());

    Assert::IsTrue(game.universe.KeepDiscoveryOldWar(splint) && !game.universe.KeepDiscoveryOldWar(splint));
    Assert::IsFalse(game.universe.KeepDiscoveryPad(splint) || game.universe.KeepDiscoveryDoor(splint), L"One body for two sites");
    game.AtTime(game.universe.Now() + MINUTE);
    const std::vector<std::byte> idle = game.universe.Save().Bytes();
    Assert::AreEqual(without.size() + OLD_WAR_BYTES + SHELTER_BYTES + READING_BYTES, idle.size());
    Assert::IsTrue(Load(idle).Save().Bytes() == idle && Load(idle).KeptSites().ShelterBody() == splint);
    const std::size_t flags =
      idle.size() - READING_BYTES - game.universe.Truth().PlaceCount() * PLACE_BYTES - SITES_BYTES - OLD_WAR_BYTES - SHELTER_BYTES;
    const std::size_t oldWar = flags + 6;
    const auto with = [&](std::size_t _at, std::uint8_t _value)
    {
      std::vector<std::byte> bytes = idle;
      bytes[_at] = std::byte{_value};
      return bytes;
    };
    Assert::IsTrue(idle[flags] == std::byte{0x40} && idle[oldWar] == std::byte{0x81}, L"The minute found, and the shelter kept");
    Assert::IsTrue(Loads(with(oldWar, 0x87)) && Loads(with(oldWar, 0x89)) && Loads(with(oldWar, 0x9F)));
    Assert::IsTrue(Load(with(oldWar, 0x9F)).Save().Bytes() == with(oldWar, 0x9F));
    Assert::IsFalse(Loads(with(oldWar, 0x91)), L"The notebook is not found before the shelter");
    Assert::IsFalse(Loads(with(oldWar, 0xA1)), L"No record has that bit");
    Assert::IsFalse(Loads(with(oldWar, 0x01)), L"The shelter's body left over");
    Assert::IsFalse(Loads(with(oldWar + 1, static_cast<std::uint8_t>(game.Veil().index))), L"One body for two sites");
    Assert::IsFalse(Loads(with(oldWar + 2, 0x7F)), L"A body the system has not");

    static_cast<void>(game.Fly(1, splint, ShipErrand::Move));
    Assert::IsTrue(Refused(game.Inspect(1, splint), SendRefusal::NoSite));
    const SimTime shelterAt = game.Fly(0, splint, ShipErrand::Survey);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Shelter));
    const SimTime notebookAt = Need(game.Inspect(1, splint));
    Assert::IsTrue(Refused(game.Inspect(0, splint), SendRefusal::Inspected));
    game.universe = SaveAndLoad(game.universe);
    game.AtTime(notebookAt);
    Assert::IsTrue(game.Sites().IsObserved(DiscoveryRecord::Notebook));
    Assert::AreEqual(game.universe.StateHash(), SaveAndLoad(game.universe).StateHash());
    game.AtTime(notebookAt + MINUTE);
    const CommonLogic::DiscoveryReading* shelter = game.View().FindDiscovery(DiscoveryRecord::Shelter);
    const CommonLogic::DiscoveryReading* notebook = game.View().FindDiscovery(DiscoveryRecord::Notebook);
    Assert::IsTrue(shelter != nullptr && shelter->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Shelter, splint, shelterAt});
    Assert::IsTrue(notebook != nullptr && notebook->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Notebook, splint, notebookAt} &&
                   notebook->received > notebookAt);
    Assert::IsFalse(CommonLogic::SiteToInspect(game.View(), splint, game.Cradle()).has_value());
  }

  // A run saved by the build before the old war's records gains them as it is taken up: research and
  // Defenses it has already are read then, once, and a trade it made waits for the next. One from stage A
  // has no Splint, and gains them without the shelter.
  TEST_METHOD(ACarriedSaveGainsTheOldWar)
  {
    for (const bool done : {false, true})
    {
      GameLogic::FirstWeek old = MakeWeekBeforeTheSites();
      GameLogic::Universe& universe = old.universe;
      Assert::IsTrue(universe.KeepDiscoverySites(GameLogic::PLAYER_EMPIRE, old.cradle, old.veil) && universe.KeepDiscoveryPad(old.marrow) &&
                     universe.KeepDiscoveryDoor(old.tessalyReach));
      Assert::IsTrue(universe.AdvanceTo(SimTime::Start() + MINUTE));
      if (done)
      {
        Assert::IsTrue(universe.AddResearched(GameLogic::PLAYER_EMPIRE, CommonLogic::ResearchItem::SettlerShip));
        Assert::IsTrue(universe.OrderBuild(old.start.outpost, ModuleKind::Defenses).has_value());
        Assert::IsTrue(
          universe
            .DispatchTrader(old.start.outpost, old.veil, {{0, 4 * CommonLogic::TENTHS_PER_UNIT}, {6 * CommonLogic::TENTHS_PER_UNIT, 0}})
            .has_value());
      }
      Assert::IsTrue(universe.AdvanceTo(FirstWeekTime(2, 12)));
      Assert::IsTrue(universe.View(old.seat).Discoveries().empty());
      const std::vector<std::byte> bytes = universe.Save().Bytes();
      Assert::IsTrue(Load(bytes).Save().Bytes() == bytes, L"Not carried, it saves to its own bytes");

      GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
      Assert::IsTrue(run.Restore(bytes, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      const GameLogic::Universe carried = HeldBy(run);
      const GameLogic::DiscoverySites& sites = carried.KeptSites();
      Assert::IsTrue(sites.KeepsOldWar() && sites.ShelterBody() == carried.System().FindBody("Splint") && sites.ShelterBody().has_value());
      Assert::IsTrue(sites.IsObserved(DiscoveryRecord::Minute) == done && sites.IsObserved(DiscoveryRecord::Drill) == done);
      Assert::IsFalse(sites.IsObserved(DiscoveryRecord::Half) || sites.IsObserved(DiscoveryRecord::Shelter));
      GameLogic::HostedRun again(GameLogic::HostedRun::Scenario::FirstWeek);
      Assert::IsTrue(again.Restore(run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      Assert::IsTrue(again.SaveBytes() == run.SaveBytes());
      again.CatchUp(FirstWeekTime(2, 13));
      Assert::AreEqual(std::size_t{done ? 2U : 0U}, again.View().Discoveries().size());
    }

    std::vector<std::byte> stageA;
    stageA.reserve(STAGE_A_SAVE.size());
    for (const std::uint8_t value : STAGE_A_SAVE)
    {
      stageA.push_back(static_cast<std::byte>(value));
    }
    GameLogic::HostedRun carried(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(carried.Restore(stageA, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(HeldBy(carried).KeptSites().KeepsOldWar() && !HeldBy(carried).KeptSites().ShelterBody().has_value());
  }

  // A run saved by a build that kept the wreck and the rack alone gains the pad as it is taken up; where
  // Marrow is surveyed already, the pad is seen once, from there, and nothing found before is told again.
  TEST_METHOD(ACarriedSaveWithTheFirstSitesGainsThePad)
  {
    for (const bool surveyed : {false, true})
    {
      GameLogic::FirstWeek old = WithASurveyShip(MakeWeekBeforeTheSites());
      Assert::IsTrue(old.universe.KeepDiscoverySites(GameLogic::PLAYER_EMPIRE, old.cradle, old.veil));
      Assert::IsTrue(old.universe.AdvanceTo(Need(old.universe.SendShip(0, old.cradle, ShipErrand::Inspect))));
      const SimTime lands = Need(old.universe.SendShip(0, old.marrow, ShipErrand::Survey));
      Assert::IsTrue(old.universe.AdvanceTo(surveyed ? lands + SimDuration::Hours(5) : lands - SimDuration::Hours(5)));
      const SimTime saved = old.universe.Now();
      GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
      Assert::IsTrue(run.Restore(old.universe.Save().Bytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      Assert::IsTrue(HeldBy(run).KeptSites().PadBody() == old.marrow);
      Assert::IsTrue(HeldBy(run).KeptSites().IsObserved(DiscoveryRecord::Pad) == surveyed);
      Assert::AreEqual(std::size_t{surveyed ? 1U : 0U}, ReportsOnTheirWay(HeldBy(run)));
      GameLogic::HostedRun again(GameLogic::HostedRun::Scenario::FirstWeek);
      Assert::IsTrue(again.Restore(run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      Assert::IsTrue(again.SaveBytes() == run.SaveBytes());
      run.CatchUp(saved + SimDuration::Hours(6));
      const CommonLogic::DiscoveryReading* pad = run.View().FindDiscovery(DiscoveryRecord::Pad);
      Assert::IsTrue(pad != nullptr && pad->report.observed == (surveyed ? saved : lands));
      Assert::IsTrue(run.View().Discoveries().size() == 2);
    }
  }

  // A settlement founded at Veil hears the signal where no survey did, as it is founded, and once.
  TEST_METHOD(AFoundingHearsTheSignalWhereNoSurveyDid)
  {
    Game game = MakeGame({ShipKind::Settler, ShipKind::Survey});
    const BodyId veil = game.Veil();
    const SimTime lands = Need(game.universe.SendShip(0, veil, ShipErrand::Found));
    const SimTime founded = lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS);
    game.AtTime(founded - SimDuration::Milliseconds(1));
    Assert::IsFalse(game.Sites().IsObserved(DiscoveryRecord::Signal), L"A settler on its way, or at work, hears nothing");
    game.AtTime(founded);
    Assert::IsTrue(game.universe.Truth().SettlementAtBody(veil).has_value() && game.Sites().IsObserved(DiscoveryRecord::Signal));
    Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(game.universe));
    game.AtTime(founded + MINUTE);
    const CommonLogic::DiscoveryReading* signal = game.View().FindDiscovery(DiscoveryRecord::Signal);
    Assert::IsTrue(signal != nullptr && signal->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, veil, founded});
    Assert::AreEqual(LightSeconds(game.universe, veil, game.Cradle(), founded), (signal->received - founded).InSeconds(), 0.01);

    // The rack is a site from then on, for a ship that goes there.
    static_cast<void>(game.Fly(1, veil, ShipErrand::Move));
    Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(game.universe));
    const SimTime crateAt = game.InspectThrough(1, veil);
    game.AtTime(crateAt + MINUTE);
    Assert::IsTrue(game.View().Discoveries().size() == 2 && game.View().FindDiscovery(DiscoveryRecord::Crate) != nullptr);
  }

  // The signal is heard once: a founding at Veil after its survey sends none, and a second survey ship
  // that lands there sends none either.
  TEST_METHOD(TheSignalIsHeardOnce)
  {
    Game game = MakeGame({ShipKind::Settler, ShipKind::Survey, ShipKind::Survey});
    const BodyId veil = game.Veil();
    const SimTime surveyed = game.Fly(1, veil, ShipErrand::Survey);
    game.AtTime(surveyed + MINUTE);
    Assert::IsTrue(Refused(game.universe.SendShip(2, veil, ShipErrand::Survey), SendRefusal::Surveyed));
    static_cast<void>(game.Fly(2, veil, ShipErrand::Move));
    Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(game.universe));

    const SimTime lands = Need(game.universe.SendShip(0, veil, ShipErrand::Found));
    game.AtTime(lands + SimDuration::Days(CommonLogic::FOUND_BUILD_DAYS));
    Assert::IsTrue(game.universe.Truth().SettlementAtBody(veil).has_value());
    Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(game.universe));
    const std::span<const CommonLogic::DiscoveryReading> held = game.View().Discoveries();
    Assert::IsTrue(held.size() == 1 && held[0].report.observed == surveyed);
  }

  // A survey elsewhere, and a ship that only goes to Veil, hear nothing; and the rack is no site until
  // the signal has been heard there.
  TEST_METHOD(TheRackIsNoSiteBeforeTheSignal)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
    const BodyId veil = game.Veil();
    const BodyId tuve = game.Body("Tuve");
    const SimTime surveyed = game.Fly(0, tuve, ShipErrand::Survey);
    static_cast<void>(game.Fly(1, veil, ShipErrand::Move));
    game.AtTime(std::max(surveyed, game.universe.Now()) + MINUTE);
    Assert::IsFalse(game.Sites().IsObserved(DiscoveryRecord::Signal));
    Assert::IsTrue(game.View().Discoveries().empty() && game.View().FindSurvey(tuve) != nullptr);
    Assert::IsTrue(Refused(game.Inspect(1, veil), SendRefusal::NoSite));
    Assert::IsTrue(Refused(game.Inspect(0, tuve), SendRefusal::NoSite), L"A body with no site");

    // Once another ship's survey has heard it, the ship that waited there may inspect.
    static_cast<void>(game.Fly(0, veil, ShipErrand::Survey));
    Assert::IsFalse(game.universe.SendRefusalAt(1, veil, ShipErrand::Inspect).has_value());
  }

  // Each refusal, in the order's own style; nothing is paid and no ship is held for any of them.
  TEST_METHOD(AnInspectionIsRefusedForEachReason)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Settler, ShipKind::Guard, ShipKind::Survey});
    const BodyId cradle = game.Cradle();
    const BodyId veil = game.Veil();
    const std::int64_t propellant = game.Propellant();
    Assert::IsTrue(Refused(game.Inspect(9, cradle), SendRefusal::NoSuchShip));
    Assert::IsTrue(Refused(game.Inspect(1, cradle), SendRefusal::WrongKind), L"A settler");
    Assert::IsTrue(Refused(game.Inspect(2, cradle), SendRefusal::WrongKind), L"A guard ship");
    Assert::IsTrue(Refused(game.Inspect(0, BodyId{999}), SendRefusal::NoSuchBody));
    Assert::IsTrue(Refused(game.Inspect(0, veil), SendRefusal::NoSite), L"The ship is not at that body");
    Assert::IsTrue(Refused(game.Inspect(0, game.Body("Vesper Works")), SendRefusal::NoSite));
    Assert::IsFalse(game.universe.SendRefusalAt(0, cradle, ShipErrand::Inspect).has_value(), L"Docked where it is sent is no refusal");
    Assert::IsTrue(game.universe.SendRefusalAt(0, cradle, ShipErrand::Move) == SendRefusal::AlreadyThere);
    Assert::IsTrue(game.universe.SendRefusalAt(0, cradle, ShipErrand::Survey) == SendRefusal::AlreadyThere);
    Assert::AreEqual(propellant, game.Propellant());
    Assert::IsTrue(
      std::ranges::all_of(game.universe.Ships(), [](const GameLogic::Ship& _ship) { return _ship.state == GameLogic::ShipState::Docked; }));

    // A ship on its flight is not docked.
    const SimTime lands = Need(game.universe.SendShip(3, veil, ShipErrand::Survey));
    Assert::IsTrue(Refused(game.Inspect(3, veil), SendRefusal::NotDocked));
    Assert::IsTrue(Refused(game.Inspect(3, cradle), SendRefusal::NotDocked));
    game.AtTime(lands);

    // Propellant short above the reserve: all but a tenth of the two it takes is drawn off.
    const std::int64_t above = game.Propellant() - game.universe.PoolReserveTenths(game.propellant);
    Assert::IsTrue(
      game.universe.ScheduleDelivery(game.propellant, lands + MINUTE, -(above - CommonLogic::INSPECTION_PROPELLANT_TENTHS + 1)));
    game.AtTime(lands + MINUTE);
    const std::int64_t left = game.Propellant() - game.universe.PoolReserveTenths(game.propellant);
    Assert::IsTrue(left >= 0 && left < CommonLogic::INSPECTION_PROPELLANT_TENTHS);
    Assert::IsTrue(Refused(game.Inspect(0, cradle), SendRefusal::GoodsShort));
    Assert::IsTrue(Refused(game.Inspect(3, veil), SendRefusal::GoodsShort));
    Assert::IsTrue(game.universe.ScheduleDelivery(game.propellant, lands + MINUTE + MINUTE, CommonLogic::INSPECTION_PROPELLANT_TENTHS));
    game.AtTime(lands + MINUTE + MINUTE);
    Assert::IsTrue(game.Inspect(0, cradle).has_value());
    Assert::IsTrue(Refused(game.Inspect(3, veil), SendRefusal::GoodsShort), L"And no more than once");

    // A universe that keeps no sites has none to inspect.
    Game bare = MakeGame({ShipKind::Survey}, false);
    Assert::IsFalse(bare.Sites().IsKept());
    Assert::IsTrue(Refused(bare.Inspect(0, bare.Cradle()), SendRefusal::NoSite));
    static_cast<void>(bare.Fly(0, bare.Veil(), ShipErrand::Survey));
    Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(bare.universe));
    Assert::IsTrue(Refused(bare.Inspect(0, bare.Veil()), SendRefusal::NoSite));
  }

  // The charge is two tenths of propellant from the base's region, taken once as the order is accepted;
  // and the ship is busy until the end: it is not sent, does not inspect, and carries no governor.
  TEST_METHOD(TheChargeIsTakenOnceAndTheShipIsBusy)
  {
    Game game = MakeGame({ShipKind::Survey});
    const BodyId cradle = game.Cradle();
    const std::int64_t propellant = game.Propellant();
    const SimTime ends = Need(game.Inspect(0, cradle));
    Assert::AreEqual(propellant - CommonLogic::INSPECTION_PROPELLANT_TENTHS, game.Propellant());
    Assert::AreEqual(std::int64_t{2}, CommonLogic::INSPECTION_PROPELLANT_TENTHS);
    Assert::AreEqual(std::int64_t{30}, CommonLogic::INSPECTION_MINUTES);
    Assert::AreEqual(1, game.universe.BerthsUsed(game.outpost), L"It holds its berth");

    for (const SimTime at : {game.universe.Now(), ends - SimDuration::Milliseconds(1)})
    {
      game.AtTime(at);
      Assert::IsTrue(Refused(game.universe.SendShip(0, game.Veil(), ShipErrand::Move), SendRefusal::NotDocked));
      Assert::IsTrue(Refused(game.universe.SendShip(0, game.Veil(), ShipErrand::Survey), SendRefusal::NotDocked));
      Assert::IsTrue(Refused(game.Inspect(0, cradle), SendRefusal::NotDocked));
      Assert::IsTrue(Refused(game.universe.SendShip(0, game.Veil(), ShipErrand::Govern), SendRefusal::NotDocked));
    }
    const std::int64_t before = game.Propellant();
    game.AtTime(ends);
    Assert::IsTrue(game.Propellant() >= before, L"Nothing more at the end");
    Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Docked);
    Assert::IsFalse(game.universe.SendRefusalAt(0, game.Veil(), ShipErrand::Survey).has_value(), L"And it is free again");
  }

  // Two ships ordered to one site: the first is accepted and the second refused, unpaid, while the
  // first is at work and after it.
  TEST_METHOD(TwoShipsAreOrderedToOneSite)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
    const BodyId cradle = game.Cradle();
    const std::int64_t propellant = game.Propellant();
    const SimTime ends = Need(game.Inspect(0, cradle));
    Assert::IsTrue(Refused(game.Inspect(1, cradle), SendRefusal::Inspected));
    Assert::IsTrue(game.ShipAt(1).state == GameLogic::ShipState::Docked);
    Assert::AreEqual(propellant - CommonLogic::INSPECTION_PROPELLANT_TENTHS, game.Propellant());
    game.AtTime(ends);
    Assert::IsTrue(Refused(game.Inspect(1, cradle), SendRefusal::Inspected));
    Assert::IsTrue(Refused(game.Inspect(0, cradle), SendRefusal::Inspected));
    Assert::IsTrue(game.View().Discoveries().size() == 1);

    // One at each site at once is two inspections.
    static_cast<void>(game.Fly(0, game.Veil(), ShipErrand::Survey));
    static_cast<void>(game.Fly(1, game.Veil(), ShipErrand::Move));
    const SimTime crateAt = Need(game.Inspect(1, game.Veil()));
    Assert::IsTrue(Refused(game.Inspect(0, game.Veil()), SendRefusal::Inspected));
    game.AtTime(crateAt + MINUTE);
    Assert::IsTrue(game.View().Discoveries().size() == 3);
  }

  // A ship lost before the end of its work finds nothing, and its site can be inspected again. No rule
  // of this build loses a survey ship at its dock, so the save says it: the ship is marked gone in it.
  TEST_METHOD(AShipLostAtItsWorkFindsNothingAndTheSiteIsInspectedAgain)
  {
    Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
    const BodyId cradle = game.Cradle();
    const SimTime ends = Need(game.Inspect(0, cradle));
    game.AtTime(ends - SimDuration::Minutes(10));

    // The ship in the save: docked at Halla with no flight, inspecting, on the errand, founding nothing.
    std::vector<std::byte> bytes = game.universe.Save().Bytes();
    const std::vector<std::byte> inspecting = {std::byte{static_cast<std::uint8_t>(cradle.index)},
                                               std::byte{0},
                                               std::byte{0},
                                               std::byte{static_cast<std::uint8_t>(GameLogic::ShipState::Inspecting)},
                                               std::byte{static_cast<std::uint8_t>(ShipErrand::Inspect)},
                                               std::byte{0},
                                               std::byte{0}};
    const auto found = std::ranges::search(bytes, inspecting);
    Assert::IsFalse(found.empty());
    Assert::IsTrue(std::ranges::search(found.end(), bytes.end(), inspecting.begin(), inspecting.end()).empty(), L"One such ship");
    found.begin()[3] = std::byte{static_cast<std::uint8_t>(GameLogic::ShipState::Gone)};
    game.universe = Load(bytes);
    Assert::IsTrue(game.universe.IsShipLost(0));

    Assert::IsTrue(Refused(game.Inspect(1, cradle), SendRefusal::Inspected), L"Until its work would have ended");
    const std::int64_t propellant = game.Propellant();
    game.AtTime(ends + MINUTE);
    Assert::IsFalse(game.Sites().IsObserved(DiscoveryRecord::Mount));
    Assert::IsTrue(game.View().Discoveries().empty() && game.universe.IsShipLost(0));
    Assert::AreEqual(propellant, game.Propellant(), L"What it cost is not given back");
    Assert::AreEqual(game.universe.StateHash(), SaveAndLoad(game.universe).StateHash());

    const SimTime again = game.InspectThrough(1, cradle);
    const CommonLogic::DiscoveryReading* mount = game.View().FindDiscovery(DiscoveryRecord::Mount);
    Assert::IsTrue(mount != nullptr && mount->report.observed == again);
  }

  // A run saved and loaded while a ship inspects, while a report is on its way, and after, ends as one
  // never saved.
  TEST_METHOD(ARunSavedAtEachMomentEndsAsOneNeverSaved)
  {
    const auto play = [](bool _saved)
    {
      Game game = MakeGame({ShipKind::Survey, ShipKind::Survey});
      const auto reach = [&](SimTime _time)
      {
        game.AtTime(_time);
        if (_saved)
        {
          const std::uint64_t hash = game.universe.StateHash();
          game.universe = SaveAndLoad(game.universe);
          Assert::AreEqual(hash, game.universe.StateHash());
        }
      };
      const SimTime mountAt = Need(game.Inspect(0, game.Cradle()));
      const SimTime signalAt = Need(game.universe.SendShip(1, game.Veil(), ShipErrand::Survey));
      reach(mountAt - SimDuration::Minutes(7)); // one at work, one flying
      Assert::IsTrue(game.ShipAt(0).state == GameLogic::ShipState::Inspecting);
      Assert::IsTrue(Reported(game.View(), 0).ends == mountAt);
      reach(signalAt); // the signal on its way
      Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(game.universe));
      reach(std::max(mountAt, signalAt) + MINUTE);
      const SimTime crateAt = Need(game.Inspect(1, game.Veil()));
      reach(crateAt - MINUTE);
      reach(crateAt); // the crate on its way, the ship docked again
      Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(game.universe));
      Assert::IsTrue(game.ShipAt(1).state == GameLogic::ShipState::Docked);
      reach(crateAt + MINUTE);
      Assert::IsTrue(game.View().Discoveries().size() == 3);
      game.AtTime(crateAt + SimDuration::Days(2));
      return game.universe.StateHash();
    };
    Assert::AreEqual(play(false), play(true));
  }

  // What a save holds of the sites, and what is refused when it is read: a flag that is no record's, more
  // inspections than there are sites, an inspection with no ship at work, and one whose end is not due.
  TEST_METHOD(TheSectionIsCheckedAsItIsRead)
  {
    Game bare = MakeGame({ShipKind::Survey}, false);
    Game game = MakeGame({ShipKind::Survey});
    const std::vector<std::byte> without = bare.universe.Save().Bytes();
    const std::vector<std::byte> idle = game.universe.Save().Bytes();
    const std::size_t places = game.universe.Truth().PlaceCount();
    // The sections before it are written, empty: five counts, a count of request readings and of raid
    // sources a place, and the bases' byte that says none is kept.
    const std::size_t before = std::size_t{5} * 8 + places * 8 + 8 + places * 8 + 1;
    Assert::AreEqual(without.size() + before + SITES_BYTES + places * PLACE_BYTES, idle.size());
    Assert::IsTrue(Load(without).Save().Bytes() == without && !Load(without).KeptSites().IsKept());
    Assert::IsTrue(Load(idle).Save().Bytes() == idle && Load(idle).KeptSites().IsKept());
    Assert::IsFalse(Load(idle).KeptBases().IsKept());

    const std::size_t flags = idle.size() - places * PLACE_BYTES - SITES_BYTES;
    const auto with = [](std::vector<std::byte> _bytes, std::size_t _at, std::uint8_t _value)
    {
      _bytes[_at] = std::byte{_value};
      return _bytes;
    };
    Assert::IsTrue(idle[flags] == std::byte{0} && idle[flags - 1] == std::byte{4});
    Assert::IsTrue(Loads(with(idle, flags, 1)), L"The mount found");
    Assert::IsTrue(Loads(with(idle, flags, 3)));
    Assert::IsFalse(Loads(with(idle, flags, 8)), L"No record has that bit");
    Assert::IsFalse(Loads(with(idle, flags, 4)), L"The crate is not found before the signal");
    Assert::IsFalse(Loads(with(idle, flags + 2, static_cast<std::uint8_t>(game.Veil().index))), L"One body for both sites");
    Assert::IsFalse(Loads(with(idle, flags + 3, 0x7F)), L"A body the system has not");
    Assert::IsFalse(Loads(with(idle, flags + 6, 1)), L"An inspection with nothing after it");
    Assert::IsFalse(Loads(with(idle, flags - 1, 5)), L"The bases' byte is none kept, or its two flags");
    Assert::IsFalse(Loads(std::vector<std::byte>(idle.begin(), idle.end() - 1)));

    // With an inspection under way the section is twelve bytes longer; and one found and heard, nineteen.
    const SimTime ends = Need(game.Inspect(0, game.Cradle()));
    const std::vector<std::byte> busy = game.universe.Save().Bytes();
    const std::size_t count = busy.size() - places * PLACE_BYTES - INSPECTION_BYTES - 8;
    Assert::IsTrue(busy[count] == std::byte{1} && busy[count + 8] == std::byte{0}, L"One inspection, of ship 0");
    Assert::IsTrue(Load(busy).Save().Bytes() == busy);
    Assert::IsFalse(Loads(with(busy, count, 0)), L"A ship inspecting for no inspection, and bytes left over");
    Assert::IsFalse(Loads(with(busy, count + 8, 1)), L"A ship that does not exist");
    Assert::IsFalse(Loads(with(busy, count + 12, static_cast<std::uint8_t>(std::to_integer<std::uint8_t>(busy[count + 12]) ^ 1U))),
                    L"An end no event is due at");
    Assert::IsFalse(Loads(with(busy, count - 6, 1)), L"An inspection of a site already inspected");
    game.AtTime(ends);
    const std::vector<std::byte> heard = game.universe.Save().Bytes();
    Assert::IsTrue(Load(heard).Save().Bytes() == heard);
    Assert::IsTrue(Load(heard).View(game.seat).FindDiscovery(DiscoveryRecord::Mount) != nullptr);
    const std::size_t reading = heard.size() - READING_BYTES;
    Assert::IsTrue(heard[reading] == std::byte{1}, L"The seat is the last place, and its one reading the mount");
    Assert::IsFalse(Loads(with(heard, reading, 0)));
    Assert::IsFalse(Loads(with(heard, reading, CommonLogic::DISCOVERY_RECORD_COUNT + 1)));
    Assert::IsFalse(Loads(with(heard, reading + 1, 0x7F)), L"A body the system has not");
    Assert::IsFalse(Loads(with(heard, heard.size() - 1, 0x40)), L"Heard later than now");
  }

  // The first week keeps the sites, the wreck at Cradle and the rack at Veil, and an order from the seat
  // sends the ship: a SendShip to the body it is docked at. A second such order is refused when it lands.
  TEST_METHOD(TheFirstWeeksSeatOrdersAnInspection)
  {
    GameLogic::FirstWeek week = WithASurveyShip(GameLogic::MakeFirstWeek(SEED, STREAM));
    GameLogic::Universe& universe = week.universe;
    Assert::IsTrue(universe.KeptSites().IsKept());
    Assert::IsTrue(Refused(universe.SendShip(0, week.veil, ShipErrand::Inspect), SendRefusal::NoSite));
    Assert::IsTrue(CommonLogic::CanInspectFrom(Reported(universe.View(week.seat), 0), week.cradle));

    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SendShip;
    request.recipient = week.start.region;
    request.ship = 0;
    request.site = week.cradle;
    request.errand = ShipErrand::Inspect;
    const SimTime sent = universe.Now();
    const std::uint64_t first = Need(universe.Submit(week.seat, request));
    Assert::IsTrue(universe.AdvanceTo(sent + MINUTE));
    Assert::IsTrue(universe.Ships()[0].state == GameLogic::ShipState::Inspecting);
    const CommonLogic::ShipReport busy = Reported(universe.View(week.seat), 0);
    Assert::IsTrue(busy.status == CommonLogic::ShipStatus::Inspecting && busy.ends.has_value());
    const SimTime ends = busy.ends.value_or(SimTime{});
    Assert::IsTrue(ends > sent && ends <= sent + INSPECTION + MINUTE);
    const CommonLogic::OrderRecord* done = universe.View(week.seat).FindOrder(first);
    Assert::IsTrue(done != nullptr && done->order.errand == ShipErrand::Inspect && !done->lapsed && !done->sendRefusal.has_value());

    const std::uint64_t second = Need(universe.Submit(week.seat, request));
    Assert::IsTrue(universe.AdvanceTo(ends + MINUTE));
    const CommonLogic::OrderRecord* refused = universe.View(week.seat).FindOrder(second);
    Assert::IsTrue(refused != nullptr && refused->lapsed && refused->sendRefusal == SendRefusal::NotDocked);
    const std::uint64_t third = Need(universe.Submit(week.seat, request));
    Assert::IsTrue(universe.AdvanceTo(ends + MINUTE + MINUTE));
    const CommonLogic::OrderRecord* again = universe.View(week.seat).FindOrder(third);
    Assert::IsTrue(again != nullptr && again->lapsed && again->sendRefusal == SendRefusal::Inspected);

    const CommonLogic::DiscoveryReading* mount = universe.View(week.seat).FindDiscovery(DiscoveryRecord::Mount);
    Assert::IsTrue(mount != nullptr && mount->report == CommonLogic::DiscoveryReport{DiscoveryRecord::Mount, week.cradle, ends});
    Assert::IsTrue(Reported(universe.View(week.seat), 0).status == CommonLogic::ShipStatus::Docked);
    // The orders and the report read back from the save as they were.
    const GameLogic::Universe loaded = SaveAndLoad(universe);
    Assert::AreEqual(universe.StateHash(), loaded.StateHash());
    const CommonLogic::OrderRecord* kept = loaded.View(week.seat).FindOrder(third);
    Assert::IsTrue(kept != nullptr && kept->sendRefusal == SendRefusal::Inspected);
  }

  // The hints do not count an inspection as a survey, and point at no send while the only survey ship
  // inspects; the send to Veil is hinted again once the ship is docked.
  TEST_METHOD(TheHintsDoNotTakeAnInspectionForASurvey)
  {
    GameLogic::FirstWeek week = WithASurveyShip(GameLogic::MakeFirstWeek(SEED, STREAM));
    GameLogic::Universe& universe = week.universe;
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const auto surveyHint = [&]() -> std::optional<CommonLogic::ChamberlainHint>
    {
      for (const CommonLogic::ChamberlainHint& hint : CommonLogic::PendingHintsAt(universe.View(week.seat), valen, universe.Now()))
      {
        if (hint.kind == CommonLogic::HintKind::SurveyShip || hint.kind == CommonLogic::HintKind::SurveyOnward)
        {
          return hint;
        }
      }
      return std::nullopt;
    };
    const auto isTheSendToVeil = [&](const std::optional<CommonLogic::ChamberlainHint>& _hint)
    {
      return _hint.has_value() && _hint->kind == CommonLogic::HintKind::SurveyShip && _hint->point == CommonLogic::HintPoint::Send &&
             _hint->ship == 0 && _hint->to == week.veil && _hint->errand == ShipErrand::Survey;
    };
    Assert::IsTrue(isTheSendToVeil(surveyHint()));

    CommonLogic::OrderRequest request;
    request.kind = CommonLogic::OrderKind::SendShip;
    request.recipient = week.start.region;
    request.ship = 0;
    request.site = week.cradle;
    request.errand = ShipErrand::Inspect;
    const SimTime sent = universe.Now();
    Assert::IsTrue(universe.Submit(week.seat, request).has_value());
    Assert::IsTrue(universe.AdvanceTo(sent + MINUTE));
    Assert::IsTrue(universe.Ships()[0].state == GameLogic::ShipState::Inspecting);
    const std::optional<CommonLogic::ChamberlainHint> busy = surveyHint();
    // The survey is still to send, but no send is pointed at while the ship is at work.
    Assert::IsTrue(busy.has_value() && busy->kind == CommonLogic::HintKind::SurveyShip && busy->point != CommonLogic::HintPoint::Send);

    Assert::IsTrue(universe.AdvanceTo(sent + INSPECTION + MINUTE + MINUTE));
    Assert::IsTrue(universe.View(week.seat).FindDiscovery(DiscoveryRecord::Mount) != nullptr);
    Assert::IsTrue(isTheSendToVeil(surveyHint()), L"An inspection sent is no survey sent");
  }

  // The sites change nothing of a run that sends no ship to them: a first week with them fires the events
  // of one without, and its save is the other's with the sites' section after it.
  TEST_METHOD(AnUntouchedRunIsTheSameWithTheSites)
  {
    GameLogic::FirstWeek with = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM);
    GameLogic::FirstWeek without = MakeWeekBeforeTheSites();
    Assert::IsTrue(with.universe.KeptSites().IsKept() && !without.universe.KeptSites().IsKept());
    for (const SimTime at : {SimTime::Start(), FirstWeekTime(4, 0), FirstWeekTime(12, 0), FirstWeekTime(26, 0)})
    {
      Assert::IsTrue(at == SimTime::Start() || (with.universe.AdvanceTo(at) && without.universe.AdvanceTo(at)));
      Assert::AreEqual(without.universe.EventsFired(), with.universe.EventsFired());
      const std::vector<std::byte> longer = with.universe.Save().Bytes();
      const std::vector<std::byte> shorter = without.universe.Save().Bytes();
      // The seat's chronicle is saved after the sites (D426): a flag for each place, its count and its entries.
      const CommonLogic::Chronicle* const chronicle = with.universe.View(with.seat).Chronicled();
      Assert::IsTrue(chronicle != nullptr);
      const std::size_t places = with.universe.Truth().PlaceCount();
      const std::size_t entries = chronicle != nullptr ? chronicle->Entries().size() : 0;
      Assert::AreEqual(shorter.size() + SITES_BYTES + PAD_BYTES + DOOR_BYTES + OLD_WAR_BYTES + SHELTER_BYTES + places * PLACE_BYTES +
                         places + 8 + entries * CommonLogic::CHRONICLE_ENTRY_BYTES,
                       longer.size());
      Assert::IsTrue(std::equal(shorter.begin(), shorter.end(), longer.begin()));
    }
  }

  // What happens while a run is caught up is in the seat's chronicle, however long it was closed (D426).
  TEST_METHOD(ACatchUpFillsTheChronicle)
  {
    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    run.CatchUp(FirstWeekTime(12, 0));
    const CommonLogic::Chronicle* const whole = run.View().Chronicled();
    Assert::IsTrue(whole != nullptr);
    const std::vector<CommonLogic::ChronicleEntry> atOnce(whole->Entries().begin(), whole->Entries().end());
    const auto holds = [&](CommonLogic::ChronicleKind _kind)
    { return std::ranges::any_of(atOnce, [&](const CommonLogic::ChronicleEntry& _entry) { return _entry.kind == _kind; }); };
    Assert::IsTrue(holds(CommonLogic::ChronicleKind::Besieged) && holds(CommonLogic::ChronicleKind::Traced));
    Assert::IsTrue(std::ranges::is_sorted(atOnce, {}, &CommonLogic::ChronicleEntry::heard));

    // The same as a run that was there day by day, saved and restored on the way.
    GameLogic::HostedRun daily(GameLogic::HostedRun::Scenario::FirstWeek);
    for (int day = 2; day <= 12; ++day)
    {
      daily.CatchUp(FirstWeekTime(day, 0));
      const std::vector<std::byte> bytes = daily.SaveBytes();
      Assert::IsTrue(daily.Restore(bytes, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      Assert::IsTrue(daily.SaveBytes() == bytes);
    }
    const CommonLogic::Chronicle* const kept = daily.View().Chronicled();
    Assert::IsTrue(kept != nullptr && std::ranges::equal(atOnce, kept->Entries()));
  }

  // A save from before the chronicle gains one as it is restored, begun with what the seat still holds.
  TEST_METHOD(ACarriedSaveGainsAChronicle)
  {
    GameLogic::FirstWeek old = WithASurveyShip(MakeWeekBeforeTheSites());
    const SimTime lands = Need(old.universe.SendShip(0, old.veil, ShipErrand::Survey));
    Assert::IsTrue(old.universe.AdvanceTo(lands + SimDuration::Hours(5)));
    Assert::IsTrue(old.universe.View(old.seat).Chronicled() == nullptr);
    Assert::IsFalse(old.universe.KeepChronicle(old.seat), L"It is saved after the sites, which this week has none of");

    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(old.universe.Save().Bytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    const CommonLogic::Chronicle* const chronicle = run.View().Chronicled();
    Assert::IsTrue(chronicle != nullptr);
    Assert::IsTrue(std::ranges::any_of(chronicle->Entries(), [&](const CommonLogic::ChronicleEntry& _entry)
                                       { return _entry.kind == CommonLogic::ChronicleKind::Surveyed && _entry.body == old.veil; }));
    GameLogic::HostedRun again(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(again.Restore(run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(again.SaveBytes() == run.SaveBytes());
  }

  // A run carried from a save made before the sites gains them as it is restored. With Veil unknown
  // nothing is heard; the wreck and, later, the rack are there to inspect.
  TEST_METHOD(ACarriedSaveWithVeilUnknownGainsTheSites)
  {
    // Three saves of one moment: before the bases and the sites, with the bases alone, and with both.
    for (const bool bases : {false, true})
    {
      GameLogic::FirstWeek old = WithASurveyShip(bases ? MakeWeekBeforeTheSites()
                                                       : MakeWeekBeforeTheBases(GameLogic::HOSTED_RUN_SEED, GameLogic::HOSTED_RUN_STREAM));
      const std::vector<std::byte> bytes = old.universe.Save().Bytes();
      const GameLogic::Universe plain = Load(bytes);
      Assert::IsTrue(plain.KeptBases().IsKept() == bases && !plain.KeptSites().IsKept());
      Assert::IsTrue(plain.Save().Bytes() == bytes, L"Not carried, it saves to its own bytes");

      GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
      Assert::IsTrue(run.Restore(bytes, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      GameLogic::Universe carried = HeldBy(run);
      Assert::IsTrue(carried.KeptBases().IsKept() && carried.KeptSites().IsKept());
      for (const DiscoveryRecord record :
           {DiscoveryRecord::Mount, DiscoveryRecord::Signal, DiscoveryRecord::Crate, DiscoveryRecord::Pad, DiscoveryRecord::Hull})
      {
        Assert::IsFalse(carried.KeptSites().IsObserved(record));
      }
      Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(carried));
      // Only the bases it gains add an event, their next raid where raids recur: nothing is due for the sites.
      const std::size_t gained = !bases && CommonLogic::RAIDS_RECUR ? 1 : 0;
      Assert::AreEqual(old.universe.PendingEventCount() + gained, carried.PendingEventCount());
      Assert::IsTrue(Refused(carried.SendShip(0, old.veil, ShipErrand::Inspect), SendRefusal::NoSite));
      Assert::IsTrue(carried.SendShip(0, old.cradle, ShipErrand::Inspect).has_value());

      // Its own save holds both sections, and is restored again to the same.
      GameLogic::HostedRun again(GameLogic::HostedRun::Scenario::FirstWeek);
      Assert::IsTrue(again.Restore(run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
      Assert::IsTrue(again.SaveBytes() == run.SaveBytes());
    }
  }

  // A carried run that has surveyed Veil already hears the signal once, from Veil, at the moment it is
  // taken up, by light; nothing is made up for the wreck or the rack.
  TEST_METHOD(ACarriedSaveWithVeilSurveyedHearsTheSignalAsItIsTakenUp)
  {
    GameLogic::FirstWeek old = WithASurveyShip(MakeWeekBeforeTheSites());
    const SimTime lands = Need(old.universe.SendShip(0, old.veil, ShipErrand::Survey));
    const SimTime saved = lands + SimDuration::Hours(5);
    Assert::IsTrue(old.universe.AdvanceTo(saved));
    Assert::IsTrue(old.universe.View(old.seat).FindSurvey(old.veil) != nullptr);
    const std::vector<std::byte> bytes = old.universe.Save().Bytes();
    Assert::IsTrue(Load(bytes).Save().Bytes() == bytes && !Load(bytes).KeptSites().IsKept());

    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(bytes, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    const GameLogic::Universe carried = HeldBy(run);
    Assert::IsTrue(carried.KeptSites().IsObserved(DiscoveryRecord::Signal));
    Assert::IsFalse(carried.KeptSites().IsObserved(DiscoveryRecord::Mount) || carried.KeptSites().IsObserved(DiscoveryRecord::Crate));
    Assert::IsTrue(run.View().Discoveries().empty(), L"Its light is on the way");
    Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(carried));

    // Restored again from its own save, it is not heard a second time.
    GameLogic::HostedRun again(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(again.Restore(run.SaveBytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(again.SaveBytes() == run.SaveBytes());
    for (GameLogic::HostedRun* each : {&run, &again})
    {
      each->CatchUp(saved + MINUTE);
      const std::span<const CommonLogic::DiscoveryReading> held = each->View().Discoveries();
      Assert::IsTrue(held.size() == 1 && held[0].report == CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, old.veil, saved});
      Assert::AreEqual(LightSeconds(carried, old.veil, old.cradle, saved), (held[0].received - saved).InSeconds(), 0.01);
      Assert::AreEqual(std::size_t{0}, ReportsOnTheirWay(HeldBy(*each)));
    }
    // The ship at Veil may inspect the rack, as the client's rule says from what the seat heard.
    Assert::IsTrue(CommonLogic::SiteToInspect(run.View(), old.veil, old.cradle) == DiscoveryRecord::Crate);
    Assert::IsFalse(HeldBy(run).SendRefusalAt(0, old.veil, ShipErrand::Inspect).has_value());
  }

  // A carried run with a settlement at Veil, and no survey of it, hears the signal the same way.
  TEST_METHOD(ACarriedSaveWithVeilSettledHearsTheSignalAsItIsTakenUp)
  {
    GameLogic::FirstWeek old = WithASurveyShip(MakeWeekBeforeTheSites());
    GameLogic::Outpost::Desc desc;
    desc.settlement =
      Need(old.universe.AddSettlement(GameLogic::PLAYER_EMPIRE, old.veil, old.start.region, CommonLogic::SettlementKind::Outpost, {}));
    desc.fewerSites = CommonLogic::OUTPOST_FEWER_SITES;
    desc.commandHighestLevel = CommonLogic::OUTPOST_COMMAND_HIGHEST_LEVEL;
    desc.levels[static_cast<std::size_t>(ModuleKind::Command)] = 1;
    Assert::IsTrue(old.universe.AddOutpost(desc).has_value());
    const SimTime saved = FirstWeekTime(2, 18);
    Assert::IsTrue(old.universe.AdvanceTo(saved));
    Assert::IsTrue(old.universe.Surveys().empty());
    const std::vector<std::byte> bytes = old.universe.Save().Bytes();
    Assert::IsTrue(Load(bytes).Save().Bytes() == bytes && !Load(bytes).KeptSites().IsKept());

    GameLogic::HostedRun run(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(run.Restore(bytes, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(HeldBy(run).KeptSites().IsObserved(DiscoveryRecord::Signal));
    Assert::AreEqual(std::size_t{1}, ReportsOnTheirWay(HeldBy(run)));
    run.CatchUp(saved + MINUTE);
    const std::span<const CommonLogic::DiscoveryReading> held = run.View().Discoveries();
    Assert::IsTrue(held.size() == 1 && held[0].report == CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, old.veil, saved});
    Assert::IsTrue(held[0].received > saved);
  }

  // A new hosted run keeps the sites; stage A's save of day 7, which holds neither section, gains them
  // carried; and the Ruler's Desk keeps none, new or restored, and saves no bytes for them.
  TEST_METHOD(TheFirstWeekKeepsTheSitesAndTheDeskKeepsNone)
  {
    GameLogic::HostedRun week(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(week.BeginFirstWeek(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(HeldBy(week).KeptSites().IsKept() && HeldBy(week).KeptBases().IsKept());

    std::vector<std::byte> stageA;
    stageA.reserve(STAGE_A_SAVE.size());
    for (const std::uint8_t value : STAGE_A_SAVE)
    {
      stageA.push_back(static_cast<std::byte>(value));
    }
    Assert::IsFalse(Load(stageA).KeptSites().IsKept());
    GameLogic::HostedRun carried(GameLogic::HostedRun::Scenario::FirstWeek);
    Assert::IsTrue(carried.Restore(stageA, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsTrue(HeldBy(carried).KeptSites().IsKept());

    GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(SEED, STREAM);
    Assert::IsFalse(desk.universe.KeptSites().IsKept());
    const std::vector<std::byte> bytes = desk.universe.Save().Bytes();
    Assert::IsFalse(Load(bytes).KeptSites().IsKept());
    GameLogic::HostedRun hosted(GameLogic::HostedRun::Scenario::RulersDesk);
    Assert::IsTrue(hosted.Restore(bytes, CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    Assert::IsFalse(HeldBy(hosted).KeptSites().IsKept());
    Assert::IsTrue(hosted.SaveBytes() == bytes, L"Not a byte for them");
  }

  // The logs name the new event and the new message as they name the others.
  TEST_METHOD(TheLogsNameTheInspectionAndItsRecord)
  {
    Assert::IsTrue(GameLogic::EventWord(GameLogic::EventKind::InspectionDone) == "inspection-done");
    Assert::AreEqual(45, static_cast<int>(GameLogic::EVENT_KIND_COUNT));
    const CommonLogic::StarSystem valen = CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen);
    const BodyId veil = Need(valen.FindBody("Veil"));
    const std::string told = GameLogic::DescribeMessage(CommonLogic::DiscoveryReport{DiscoveryRecord::Signal, veil, SimTime::Start()},
                                                        valen, CommonLogic::RunStartSinceMonday(CommonLogic::SystemKind::Valen));
    Assert::IsTrue(told.starts_with("the radio's signal found at Veil at "));
    Assert::IsTrue(told != "a message");
  }
};

} // namespace GameLogicTests
