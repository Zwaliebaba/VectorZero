#include "pch.h"

#include "HostedRun.h"

#include "Flight.h"
#include "Pool.h"
#include "RaidPlan.h"
#include "RunLog.h"
#include "SaveArchive.h"
#include "Settlement.h"
#include "World.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace GameLogic
{

namespace
{

/// The run of section 12 with its convoys and the raids _raids asks for, drawn from _raidSeed.
[[nodiscard]] std::unique_ptr<RulersDesk> BuildDesk(std::int32_t _delayScaleHundredths, std::uint64_t _raidSeed, HostedRun::Raids _raids)
{
  auto desk = std::make_unique<RulersDesk>(MakeRulersDesk(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
  AddConvoys(*desk);
  RaidPlan plan = GenerateRaidPlan(*desk, _raidSeed);
  if (_raids != HostedRun::Raids::Fortnight && plan.raids.size() > 1)
  {
    plan.raids.resize(1);
  }
  if (_raids == HostedRun::Raids::Drill)
  {
    // The raid is drawn against the convoys, as the one-raid run's is, so it is the same raid; the
    // drill's run is then built without them (ADR-023).
    desk = std::make_unique<RulersDesk>(MakeRulersDesk(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
  }
  static_cast<void>(ApplyRaidPlan(*desk, plan));
  return desk;
}

[[nodiscard]] std::string_view ResourceName(CommonLogic::Resource _resource) noexcept
{
  return _resource == CommonLogic::Resource::Materials ? "materials" : "propellant";
}

/// Tenths as a number with one decimal: "-12.5".
[[nodiscard]] std::string Tenths(std::int64_t _tenths)
{
  const std::int64_t magnitude = _tenths < 0 ? -_tenths : _tenths;
  return std::format("{}{}.{}", _tenths < 0 ? "-" : "", magnitude / 10, magnitude % 10);
}

} // namespace

HostedRun::HostedRun()
  : m_desk(BuildDesk(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, HOSTED_RUN_SEED, Raids::Fortnight)),
    m_brief(BriefOf(*m_desk))
{
}

bool HostedRun::Begin(std::int32_t _delayScaleHundredths, std::uint64_t _raidSeed, Raids _raids)
{
  if (_delayScaleHundredths < 0)
  {
    return false;
  }
  std::unique_ptr<RulersDesk> desk;
  try
  {
    desk = BuildDesk(_delayScaleHundredths, _raidSeed, _raids);
  }
  catch (const std::exception&)
  {
    // A raid of this seed cannot be flown (ApplyRaidPlan): the run in play goes on.
    return false;
  }
  m_brief = BriefOf(*desk);
  m_desk = std::move(desk);
  return true;
}

void HostedRun::CatchUp(CommonLogic::SimTime _now)
{
  if (_now > m_desk->universe.Now())
  {
    static_cast<void>(m_desk->universe.AdvanceTo(_now));
  }
}

CommonLogic::SeatLocation HostedRun::SeatNow() const
{
  const World& world = m_desk->universe.Truth();
  const Place& seat = world.PlaceAt(world.SeatPlace(m_desk->seat));
  if (!seat.aboard.has_value())
  {
    return {seat.body, std::nullopt};
  }
  const Force& ship = world.ForceAt(*seat.aboard);
  return {ship.body, ship.flight};
}

std::optional<CommonLogic::OrderMoments> HostedRun::Draft(const CommonLogic::OrderRequest& _request) const
{
  return m_desk->universe.Draft(m_desk->seat, _request);
}

std::optional<CommonLogic::OperationPreview> HostedRun::Preview(const CommonLogic::OrderRequest& _request) const
{
  return m_desk->universe.PreviewOperation(m_desk->seat, _request);
}

std::optional<std::uint64_t> HostedRun::Submit(const CommonLogic::OrderRequest& _request)
{
  return m_desk->universe.Submit(m_desk->seat, _request);
}

std::vector<std::byte> HostedRun::SaveBytes() const
{
  return m_desk->universe.Save().Bytes();
}

bool HostedRun::Restore(std::vector<std::byte> _bytes, std::int32_t _delayScaleHundredths)
{
  std::optional<Universe> universe = LoadUniverse(std::move(_bytes), _delayScaleHundredths);
  if (!universe.has_value())
  {
    return false;
  }
  // The ids of section 12's desk are given out in the same order every time it is built, so a
  // fresh desk names what the loaded universe holds (HostedRunTests::TheDeskHandsOutItsIdsInAFixedOrder).
  auto desk = std::make_unique<RulersDesk>(MakeRulersDesk(HOSTED_RUN_SEED, HOSTED_RUN_STREAM, _delayScaleHundredths));
  desk->universe = std::move(*universe);
  m_brief = BriefOf(*desk);
  m_desk = std::move(desk);
  return true;
}

std::optional<Universe> LoadUniverse(std::vector<std::byte> _bytes, std::int32_t _delayScaleHundredths)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  std::optional<Universe> universe = Universe::Load(archive);
  if (!universe.has_value() || universe->DelayScaleHundredths() != _delayScaleHundredths)
  {
    return std::nullopt;
  }
  return universe;
}

bool HostedRun::RevealTruth(const std::filesystem::path& _runFolder) const
{
  std::ofstream file(_runFolder / TRUTH_FILE_NAME, std::ios::binary | std::ios::app);
  if (!file)
  {
    return false;
  }
  const std::string text = FormatTruth(m_desk->universe);
  file.write(text.data(), static_cast<std::streamsize>(text.size()));
  return static_cast<bool>(file);
}

std::string FormatTruth(const Universe& _universe)
{
  const World& world = _universe.Truth();
  const CommonLogic::StarSystem& system = world.System();
  const auto name = [&](CommonLogic::BodyId _body) { return system.BodyAt(_body).name; };

  std::string text =
    std::format("# Truth at {}, delay scale {}\r\n", CommonLogic::FormatRunTime(_universe.Now()), _universe.DelayScaleHundredths());
  for (std::size_t index = 0; index < world.ForceCount(); ++index)
  {
    const Force& force = world.ForceAt(CommonLogic::ForceId{static_cast<std::uint16_t>(index)});
    text += std::format("force\t#{}\t{}\t{} points\t", index,
                        world.IsRaider(force.empire) ? "raiders" : "empire " + std::to_string(force.empire.index), force.strengthPoints);
    if (force.flight.has_value())
    {
      const CommonLogic::Flight& flight = *force.flight;
      text +=
        std::format("flying {} to {} at {} milli-g, left {}, arrives {}", name(flight.from), name(flight.to), flight.profile.thrustMilliG,
                    CommonLogic::FormatRunTime(flight.departure), CommonLogic::FormatRunTime(flight.arrival));
    }
    else
    {
      text += std::format("docked at {}", name(force.body));
    }
    text += "\r\n";
  }
  for (const Settlement& settlement : world.Settlements())
  {
    text += std::format("settlement\t{}\tregion #{}\t", name(settlement.body), settlement.region.index);
    text += settlement.siegeSince.has_value() ? "besieged since " + CommonLogic::FormatRunTime(*settlement.siegeSince)
                                              : std::string("not besieged");
    if (settlement.OutputStoppedAt(_universe.Now()) && settlement.outputStoppedUntil.has_value())
    {
      text += ", output stopped until " + CommonLogic::FormatRunTime(*settlement.outputStoppedUntil);
    }
    text += "\r\n";
  }
  for (std::uint32_t pool = 0; pool < _universe.PoolCount(); ++pool)
  {
    text += std::format("store\t#{}\t{}\t{}\t{} a day\r\n", pool, ResourceName(_universe.PoolResource(pool)),
                        Tenths(_universe.PoolAmountTenths(pool)), Tenths(_universe.PoolRatePerDayTenths(pool)));
  }
  text += "\r\n";
  return text;
}

CommonLogic::SeatBrief BriefOf(const RulersDesk& _desk)
{
  const Universe& universe = _desk.universe;
  const World& world = universe.Truth();
  CommonLogic::SeatBrief brief;
  brief.seat = _desk.seat;
  brief.empire = PLAYER_EMPIRE;

  const auto region = [&](CommonLogic::PlaceId _region, std::string _name)
  {
    const Place& place = world.PlaceAt(_region);
    CommonLogic::BriefRegion made;
    made.region = _region;
    made.name = std::move(_name);
    made.governor = place.body;
    for (const Settlement& settlement : world.Settlements())
    {
      if (settlement.region == _region)
      {
        made.settlements.push_back({settlement.body, settlement.kind});
      }
    }
    for (const std::uint32_t pool : place.pools)
    {
      made.pools.push_back({pool, universe.PoolResource(pool)});
    }
    made.doctrine = place.doctrine;
    made.odds = place.odds;
    brief.regions.push_back(std::move(made));
  };
  region(_desk.home, "Home");
  region(_desk.vesper, "Vesper");
  region(_desk.pale, "the Pale");

  brief.forces = {
    {_desk.homeSquadron, _desk.homeSquadronCommand, "the Home Squadron"}, {_desk.escort, _desk.escortCommand, "the escort"},
    {_desk.courtShip, _desk.courtShipCommand, "the court ship"},          {_desk.vesperGuard, _desk.vesperGuardCommand, "the Vesper Guard"},
    {_desk.paleGuard, _desk.paleGuardCommand, "the Pale Guard"},          {_desk.relief, _desk.reliefCommand, "R-1"},
  };
  brief.aboard = world.PlaceAt(world.SeatPlace(_desk.seat)).aboard;
  return brief;
}

} // namespace GameLogic
