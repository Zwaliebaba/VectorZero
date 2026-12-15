#include "pch.h"

#include "RaidHours.h"

#include "ResponseBudget.h"
#include "Tuning.h"

#include <algorithm>
#include <span>

namespace GameApp
{

namespace
{

/// The kind of _settlement in _feed's brief, which sets its siege clock: an outpost where the brief
/// does not name it.
[[nodiscard]] CommonLogic::SettlementKind KindOf(const SeatFeed& _feed, CommonLogic::BodyId _settlement) noexcept
{
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    for (const CommonLogic::BriefSettlement& settlement : region.settlements)
    {
      if (settlement.body == _settlement)
      {
        return settlement.kind;
      }
    }
  }
  return CommonLogic::SettlementKind::Outpost;
}

} // namespace

std::optional<StandingSiege> StandingSiegeAt(const SeatFeed& _feed, CommonLogic::BodyId _settlement)
{
  if (!_feed.Ready())
  {
    return std::nullopt;
  }
  const CommonLogic::SettlementReading* reading = _feed.view->FindSettlement(_settlement);
  if (reading == nullptr || !reading->report.siegeSince.has_value())
  {
    return std::nullopt;
  }
  const CommonLogic::SimTime since = *reading->report.siegeSince;
  return StandingSiege{_settlement, since, since + CommonLogic::SiegeClock(KindOf(_feed, _settlement))};
}

std::vector<StandingSiege> StandingSieges(const SeatFeed& _feed)
{
  std::vector<StandingSiege> sieges;
  if (!_feed.Ready())
  {
    return sieges;
  }
  const std::span<const CommonLogic::SettlementReading> readings = _feed.view->Settlements();
  sieges.reserve(readings.size());
  for (const CommonLogic::SettlementReading& reading : readings)
  {
    if (const std::optional<StandingSiege> siege = StandingSiegeAt(_feed, reading.report.settlement); siege.has_value())
    {
      sieges.push_back(*siege);
    }
  }
  return sieges;
}

std::optional<Recovery> RecoveryAt(const SeatFeed& _feed, CommonLogic::BodyId _settlement)
{
  const std::vector<Recovery> recoveries = Recoveries(_feed);
  const auto found = std::ranges::find(recoveries, _settlement, &Recovery::settlement);
  return found != recoveries.end() ? std::optional<Recovery>{*found} : std::nullopt;
}

std::vector<Recovery> Recoveries(const SeatFeed& _feed)
{
  std::vector<Recovery> recoveries;
  if (!_feed.Ready())
  {
    return recoveries;
  }
  const std::span<const CommonLogic::LastTransmissionReading> transmissions = _feed.view->LastTransmissions();
  recoveries.reserve(transmissions.size());
  for (const CommonLogic::LastTransmissionReading& reading : transmissions)
  {
    const CommonLogic::LastTransmission& transmission = reading.transmission;
    const CommonLogic::SimTime returns = transmission.fell + CommonLogic::SimDuration::Days(CommonLogic::SACK_OUTPUT_STOP_DAYS);
    if (_feed.now >= returns)
    {
      continue;
    }
    // A later fall at the same settlement starts its stop again.
    const auto earlier = std::ranges::find(recoveries, transmission.settlement, &Recovery::settlement);
    if (earlier != recoveries.end())
    {
      if (transmission.fell >= earlier->fell)
      {
        *earlier = {transmission.settlement, transmission.fell, returns, transmission.scuttled};
      }
      continue;
    }
    recoveries.push_back({transmission.settlement, transmission.fell, returns, transmission.scuttled});
  }
  return recoveries;
}

void ReadRaid(const SeatFeed& _feed, CommonLogic::BodyId _settlement, BaseSnapshot& _base)
{
  const std::optional<StandingSiege> siege = StandingSiegeAt(_feed, _settlement);
  _base.siegeSince = siege.has_value() ? std::optional<CommonLogic::SimTime>{siege->since} : std::nullopt;
  const std::optional<Recovery> recovery = RecoveryAt(_feed, _settlement);
  _base.recoveringUntil = recovery.has_value() ? std::optional<CommonLogic::SimTime>{recovery->returns} : std::nullopt;
}

} // namespace GameApp
