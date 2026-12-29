#include "pch.h"

#include "BaseModel.h"
#include "ResearchTree.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "Temperament.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace GameApp
{

std::wstring_view ModuleLabel(ModuleKind _kind) noexcept
{
  switch (_kind)
  {
  case ModuleKind::Command:
    return L"Command";
  case ModuleKind::Mine:
    return L"Mine";
  case ModuleKind::IceWorks:
    return L"Ice works";
  case ModuleKind::Depot:
    return L"Depot";
  case ModuleKind::Shipyard:
    return L"Shipyard";
  case ModuleKind::Array:
    return L"Array";
  case ModuleKind::Lab:
    return L"Lab";
  case ModuleKind::Defenses:
    return L"Shield"; // D198
  case ModuleKind::Dock:
    return L"Dock";
  case ModuleKind::Habitat:
    return L"Habitat";
  }
  return L"Module";
}

std::wstring PlanText(const CommonLogic::GovernorPlan& _plan, const std::wstring& _sendTo)
{
  return std::format(L"{} · {} {} · keep {} days, the rest {}", _plan.dial == CommonLogic::Dial::Arm ? L"Arm" : L"Grow",
                     ModuleLabel(_plan.project), _plan.projectLevel, _plan.keepDays, _sendTo);
}

std::wstring_view DialText(CommonLogic::Dial _dial) noexcept
{
  return _dial == CommonLogic::Dial::Arm ? L"Arm builds Defences, then guard ships, while the project waits."
                                         : L"Grow builds the cheapest of the economy's modules while the project waits.";
}

std::wstring ModuleLevelName(ModuleKind _kind, std::int32_t _level)
{
  return std::format(L"{} {}", ModuleLabel(_kind), _level);
}

std::wstring UnitsText(std::int64_t _tenths)
{
  const std::int64_t magnitude = _tenths < 0 ? -_tenths : _tenths;
  const std::wstring sign = _tenths < 0 ? L"-" : L"";
  if (magnitude % 10 == 0)
  {
    return std::format(L"{}{}", sign, magnitude / 10);
  }
  return std::format(L"{}{}.{}", sign, magnitude / 10, magnitude % 10);
}

std::int32_t BaseSnapshot::SitesUsed() const noexcept
{
  // A site is used when a module stands on it or a new one is queued for it.
  std::int32_t used = 0;
  for (std::uint32_t site = 0; site < sites.size(); ++site)
  {
    if (sites[site].kind.has_value() || QueuedOn(site) != nullptr)
    {
      ++used;
    }
  }
  return used;
}

const BaseQueueEntry* BaseSnapshot::QueuedOn(std::uint32_t _site) const noexcept
{
  const auto found = std::ranges::find(queue, _site, &BaseQueueEntry::site);
  return found == queue.end() ? nullptr : &*found;
}

std::wstring SentText(CommonLogic::SimTime _lands, CommonLogic::SimTime _known, CommonLogic::SimTime _now,
                      CommonLogic::SimDuration _startSinceMonday)
{
  if (_known - _now < CommonLogic::SimDuration::Minutes(1))
  {
    return L"awaiting reply";
  }
  return _now < _lands ? L"lands " + ClockText(_lands, _now, _startSinceMonday) : L"reply " + ClockText(_known, _now, _startSinceMonday);
}

const SentBuild* BaseSnapshot::SentFor(std::uint32_t _site) const noexcept
{
  const SentBuild* last = nullptr;
  for (const SentBuild& sent : sentBuilds)
  {
    if (sent.site == _site)
    {
      last = &sent;
    }
  }
  return last;
}

const RefusedBuild* BaseSnapshot::RefusedOn(std::uint32_t _site) const noexcept
{
  const auto found = std::ranges::find(refusedBuilds, _site, &RefusedBuild::site);
  return found == refusedBuilds.end() ? nullptr : &*found;
}

std::wstring RunName(std::int32_t _run)
{
  constexpr std::array<std::wstring_view, CommonLogic::RUN_LENGTHS> NAMES = {L"Half a day", L"A day", L"2 days", L"4 days", L"A week"};
  return _run >= 0 && static_cast<std::size_t>(_run) < NAMES.size() ? std::wstring(NAMES[static_cast<std::size_t>(_run)]) : std::wstring();
}

std::wstring GroundRefusalText(const GroundAction& _action, const BaseSnapshot& _base)
{
  if (!_action.refusal.has_value())
  {
    return {};
  }
  // The words that differ on one field from a site's; the rest are a site's own.
  const bool foot = _action.kind == GroundActionKind::MoveFoot;
  if (*_action.refusal == BuildRefusal::FieldTaken)
  {
    return foot ? L"The foot stands here already." : L"A works stands on this field, or is queued for it.";
  }
  if (*_action.refusal == BuildRefusal::Moving)
  {
    return foot ? L"The foot is on the move." : L"The works is on the move.";
  }
  SiteOffer offer;
  offer.kind = _action.module;
  offer.level = 1;
  offer.cost = _action.cost;
  offer.staffAfter = _base.staffNeeded + CommonLogic::StaffFor(_action.module, 1);
  offer.staffHoused = _base.staffHoused;
  offer.refusal = _action.refusal;
  return RefusalText(offer, _base);
}

std::wstring LockText(ModuleKind _kind, const BoardLevel& _level)
{
  if (_level.lock == BuildRefusal::NotAllowedYet || _level.lock == BuildRefusal::TooFarAboveCommand)
  {
    return std::format(L"needs Command {}", _level.commandLevelNeeded);
  }
  if (_level.lock == BuildRefusal::NotResearched)
  {
    const std::optional<CommonLogic::ResearchItem> item = CommonLogic::ResearchNeededFor(_kind, _level.level);
    if (!item.has_value())
    {
      return L"needs research first";
    }
    const std::string_view name = CommonLogic::ResearchName(*item);
    return std::format(L"needs {} researched at the Lab", std::wstring(name.begin(), name.end()));
  }
  if (_level.lock == BuildRefusal::NotAtHome)
  {
    return L"stands only at the home settlement";
  }
  return {};
}

std::wstring RefusalText(const SiteOffer& _offer, const BaseSnapshot& _base)
{
  if (_offer.standsOnSite.has_value())
  {
    return std::format(L"{} has its {}, on site {}: upgrade it there.", _base.place, ModuleLabel(_offer.kind), *_offer.standsOnSite + 1);
  }
  if (!_offer.refusal.has_value())
  {
    return _offer.sent ? std::wstring(L"An order for it is on its way.") : std::wstring();
  }
  switch (*_offer.refusal)
  {
  case BuildRefusal::NoSuchOutpost:
    return L"There is no outpost here.";
  case BuildRefusal::HighestLevel:
    return L"At its highest level.";
  case BuildRefusal::NotAllowedYet:
  case BuildRefusal::TooFarAboveCommand:
    return std::format(L"Needs Command {}.", _offer.commandLevelNeeded);
  case BuildRefusal::NotResearched:
  {
    const std::optional<CommonLogic::ResearchItem> item = CommonLogic::ResearchNeededFor(_offer.kind, _offer.level);
    if (!item.has_value())
    {
      return L"Needs research first.";
    }
    const std::string_view name = CommonLogic::ResearchName(*item);
    return std::format(L"Needs {} researched at the Lab.", std::wstring(name.begin(), name.end()));
  }
  case BuildRefusal::NotAtHome:
    return CommonLogic::IsWorks(_offer.kind) ? std::format(L"A second {} stands only at the home settlement.", ModuleLabel(_offer.kind))
                                             : std::format(L"A {} stands only at the home settlement.", ModuleLabel(_offer.kind));
  case BuildRefusal::AlreadyQueued:
    return L"A level of it is already in the queue.";
  case BuildRefusal::QueueFull:
    return std::format(L"The queue is full: {} of {} slots.", _base.queue.size(), _base.queueSlots);
  case BuildRefusal::NoFreeSite:
    return L"Every site is built on or queued for.";
  case BuildRefusal::SiteNeeded:
    return L"Tap a free site to build it on.";
  case BuildRefusal::SiteOutOfRange:
    return std::format(L"Command {} does not open this site yet.", _base.commandLevel);
  case BuildRefusal::SiteOccupied:
    return L"Something else stands on this site.";
  case BuildRefusal::NotItsSite:
    return std::format(L"{} stands on another site: upgrade it there.", ModuleLabel(_offer.kind));
  case BuildRefusal::StaffShort:
    return std::format(L"Needs staff: {} of {} housed. A Habitat houses more.", _offer.staffAfter, _offer.staffHoused);
  case BuildRefusal::GoodsShort:
  {
    const std::int64_t materials = std::max<std::int64_t>(0, _base.pool.materials.amountTenths - _base.pool.materials.reserveTenths);
    const std::int64_t propellant = std::max<std::int64_t>(0, _base.pool.propellant.amountTenths - _base.pool.propellant.reserveTenths);
    if (materials < _offer.cost.materialsTenths)
    {
      return std::format(L"Needs {} materials above the reserve; {} spare.", UnitsText(_offer.cost.materialsTenths), UnitsText(materials));
    }
    return std::format(L"Needs {} propellant above the reserve; {} spare.", UnitsText(_offer.cost.propellantTenths), UnitsText(propellant));
  }
  case BuildRefusal::Governed:
    return L"Its governor builds here, as its plan says.";
  case BuildRefusal::NoSuchField:
    return L"There is no such field below the station.";
  case BuildRefusal::FieldTaken:
    return L"Every field below the station is worked already.";
  case BuildRefusal::PowerShort:
    return std::format(L"Needs power: {} of {} drawn. A higher Command gives more.", UnitsText(_base.powerUsedTenths),
                       UnitsText(_base.powerHeldTenths));
  case BuildRefusal::NoWorksThere:
    return L"No Mine or Ice works stands here.";
  case BuildRefusal::Moving:
    return L"It is on the move.";
  case BuildRefusal::NoSuchRun:
    return L"There is no run of that length.";
  case BuildRefusal::NoLooks:
    return L"The Array has no look to spend.";
  case BuildRefusal::PartsShort:
  {
    const std::int32_t needed = CommonLogic::PartsFor(_offer.kind, _offer.level, true);
    return std::format(L"Needs {} {}; {} held. The Shipyard makes them.", needed, needed == 1 ? L"part" : L"parts", _base.parts);
  }
  }
  return {};
}

std::wstring ShipLabel(CommonLogic::ShipKind _kind)
{
  switch (_kind)
  {
  case CommonLogic::ShipKind::Survey:
    return L"Survey ship";
  case CommonLogic::ShipKind::Settler:
    return L"Settler";
  case CommonLogic::ShipKind::Guard:
    return L"Guard ship";
  case CommonLogic::ShipKind::Trader:
    return L"Trader's ship";
  case CommonLogic::ShipKind::Freighter:
    return L"Freighter";
  case CommonLogic::ShipKind::PicketBuoy:
    return L"Picket buoy";
  case CommonLogic::ShipKind::SurveyDrone:
    return L"Survey drone";
  }
  return L"Ship";
}

std::wstring SendErrandText(const SendOption& _option)
{
  switch (_option.errand)
  {
  case CommonLogic::ShipErrand::Survey:
    return _option.kind == CommonLogic::ShipKind::PicketBuoy ? std::format(L"Watch for {} days", CommonLogic::BUOY_WATCH_DAYS)
                                                             : L"Survey " + _option.toPlace;
  case CommonLogic::ShipErrand::Found:
    if (_option.temperament.has_value())
    {
      const std::string_view word = CommonLogic::TemperamentWord(*_option.temperament);
      // What tells its three rows apart comes first: a narrow sheet cuts the line's end.
      return std::format(L"{} colony on {}", Capitalized(std::wstring(word.begin(), word.end())), _option.toPlace);
    }
    return L"Found on " + _option.toPlace;
  case CommonLogic::ShipErrand::Govern:
    if (_option.temperament.has_value())
    {
      const std::string_view word = CommonLogic::TemperamentWord(*_option.temperament);
      return std::format(L"Carry a {} governor to {}", std::wstring(word.begin(), word.end()), _option.toPlace);
    }
    return L"Carry a governor to " + _option.toPlace;
  case CommonLogic::ShipErrand::Inspect:
    return L"Inspect at " + _option.toPlace;
  case CommonLogic::ShipErrand::Move:
  case CommonLogic::ShipErrand::Trade:
  case CommonLogic::ShipErrand::Leave:
    break;
  }
  return L"Go to " + _option.toPlace;
}

std::optional<std::int32_t> MostFought(std::size_t _ships, CommonLogic::AcceptedOdds _odds, bool _runsDark) noexcept
{
  if (_odds == CommonLogic::AcceptedOdds::Any)
  {
    return std::nullopt;
  }
  // The rule itself is asked, so that the sheet and the fight can never disagree.
  const std::int32_t own = static_cast<std::int32_t>(_ships) + (_runsDark ? CommonLogic::CAUGHT_COLD_POINTS : 0);
  std::int32_t most = 0;
  while (CommonLogic::Accepts(_odds, own, most + 1))
  {
    ++most;
  }
  return most;
}

std::vector<std::int32_t> SendThrusts(const CommonLogic::ResearchedItems& _researched)
{
  const auto has = [&](CommonLogic::ResearchItem _item) { return _researched[static_cast<std::size_t>(_item)]; };
  std::vector<std::int32_t> thrusts = {CommonLogic::OWN_THRUST};
  if (has(CommonLogic::ResearchItem::HardBurnDrive))
  {
    thrusts.push_back(CommonLogic::OPERATION_THRUSTS_MILLI_G.front());
  }
  if (has(CommonLogic::ResearchItem::LowThrustDrive))
  {
    thrusts.insert(thrusts.end(), CommonLogic::OPERATION_THRUSTS_MILLI_G.begin() + 1, CommonLogic::OPERATION_THRUSTS_MILLI_G.end());
  }
  return thrusts;
}

std::wstring_view ThrustLabel(std::int32_t _thrustMilliG) noexcept
{
  constexpr std::array<std::wstring_view, 3> LABELS = {L"1 g", L"0.3 g", L"0.1 g"};
  const auto choice = std::ranges::find(CommonLogic::OPERATION_THRUSTS_MILLI_G, _thrustMilliG);
  return choice == CommonLogic::OPERATION_THRUSTS_MILLI_G.end()
           ? std::wstring_view(L"As built")
           : LABELS.at(static_cast<std::size_t>(choice - CommonLogic::OPERATION_THRUSTS_MILLI_G.begin()));
}

std::wstring SendRefusalText(const SendOption& _option)
{
  if (!_option.refusal.has_value())
  {
    return {};
  }
  using CommonLogic::SendRefusal;
  switch (*_option.refusal)
  {
  case SendRefusal::NoSuchShip:
    return L"That ship is no longer the base's.";
  case SendRefusal::NotDocked:
    return L"It is not docked: it can be sent once it lands.";
  case SendRefusal::NoSuchBody:
    return L"There is no such place.";
  case SendRefusal::AlreadyThere:
    return std::format(L"It is at {} already.", _option.toPlace);
  case SendRefusal::WrongKind:
    return _option.errand == CommonLogic::ShipErrand::Found ? std::wstring(L"Only a settler founds a settlement.")
                                                            : std::wstring(L"Only a survey ship surveys.");
  case SendRefusal::OutsideHomeGroup:
    return L"A settlement outside the home group needs the Governor's charter, researched at the Lab.";
  case SendRefusal::Settled:
    return _option.errand == CommonLogic::ShipErrand::Survey ? std::format(L"{} is yours: there is nothing to survey.", _option.toPlace)
                                                             : std::format(L"{} is settled already.", _option.toPlace);
  case SendRefusal::Surveyed:
    return std::format(L"{} is surveyed already.", _option.toPlace);
  case SendRefusal::NoDestination:
    return std::format(L"A cargo goes to a settlement of yours beyond the base's region, and {} is not one.", _option.toPlace);
  case SendRefusal::BadLoad:
    return L"A cargo is something, and no more than a freighter holds.";
  case SendRefusal::NotFromHome:
    return L"A new governor sails from home, in a ship of the home base docked there.";
  case SendRefusal::NotAColony:
    return std::format(L"A new governor goes to a colony of yours, and {} is not where one is governed.", _option.toPlace);
  case SendRefusal::NoSite:
    return std::format(L"There is nothing to inspect at {}.", _option.toPlace);
  case SendRefusal::Inspected:
    return L"It is inspected already.";
  case SendRefusal::DriveNeeded:
  {
    const std::optional<CommonLogic::ResearchItem> drive = CommonLogic::DriveNeededFor(_option.kind, _option.thrustMilliG);
    return drive.has_value() ? std::format(L"Needs {} researched at the Lab.", ResearchLabel(*drive))
                             : std::wstring(L"Needs a drive researched at the Lab.");
  }
  case SendRefusal::HostilesThere:
    return std::format(L"Raiders are at {}: a settler can found there once they have left.", _option.toPlace);
  case SendRefusal::NoFlight:
    return L"No flight can be planned there now.";
  case SendRefusal::GoodsShort:
    if (_option.materialsTenths > 0)
    {
      return std::format(L"Needs {} materials and {} propellant above the reserve.", UnitsText(_option.materialsTenths),
                         UnitsText(_option.propellantTenths));
    }
    return std::format(L"Needs {} propellant above the reserve.", UnitsText(_option.propellantTenths));
  }
  return {};
}

std::wstring ShipRefusalText(const ShipOffer& _offer, const BaseSnapshot& _base)
{
  if (!_offer.refusal.has_value())
  {
    return {};
  }
  using CommonLogic::ShipRefusal;
  switch (*_offer.refusal)
  {
  case ShipRefusal::NoSuchOutpost:
    return L"There is no outpost here.";
  case ShipRefusal::NotBuiltHere:
    return L"A Shipyard does not build it.";
  case ShipRefusal::NotResearched:
  {
    // SA.2's words, as a module gated by research has them.
    const std::optional<CommonLogic::ResearchItem> item = CommonLogic::ResearchNeededFor(_offer.kind);
    if (!item.has_value())
    {
      return L"Needs research first.";
    }
    const std::string_view name = CommonLogic::ResearchName(*item);
    return std::format(L"Needs {} researched at the Lab.", std::wstring(name.begin(), name.end()));
  }
  case ShipRefusal::ShipyardTooLow:
    return std::format(L"Needs Shipyard {}.", CommonLogic::ShipyardLevelFor(_offer.kind));
  case ShipRefusal::QueueFull:
    return std::format(L"The Shipyard's queue is full: {} of {}.", _base.shipQueue.size(), CommonLogic::SHIPYARD_QUEUE_SLOTS);
  case ShipRefusal::NoFreeBerth:
    return std::format(L"No free berth: {} of {} in use. A Dock adds berths.", _base.berthsUsed, _base.berths);
  case ShipRefusal::GoodsShort:
  {
    const std::int64_t materials = std::max<std::int64_t>(0, _base.pool.materials.amountTenths - _base.pool.materials.reserveTenths);
    const std::int64_t propellant = std::max<std::int64_t>(0, _base.pool.propellant.amountTenths - _base.pool.propellant.reserveTenths);
    if (materials < _offer.cost.materialsTenths)
    {
      return std::format(L"Needs {} materials above the reserve; {} spare.", UnitsText(_offer.cost.materialsTenths), UnitsText(materials));
    }
    return std::format(L"Needs {} propellant above the reserve; {} spare.", UnitsText(_offer.cost.propellantTenths), UnitsText(propellant));
  }
  case ShipRefusal::NotAtHome:
    return L"Parts are made at the home settlement only.";
  }
  return {};
}

std::wstring ResearchLabel(CommonLogic::ResearchItem _item)
{
  const std::string_view name = CommonLogic::ResearchName(_item);
  return std::wstring(name.begin(), name.end());
}

std::wstring_view BranchLabel(CommonLogic::ResearchBranch _branch) noexcept
{
  switch (_branch)
  {
  case CommonLogic::ResearchBranch::Reach:
    return L"Reach";
  case CommonLogic::ResearchBranch::Sight:
    return L"Sight";
  case CommonLogic::ResearchBranch::Drive:
    return L"Drive";
  case CommonLogic::ResearchBranch::Guard:
    return L"Guard";
  }
  return {};
}

bool LabListsItem(CommonLogic::ResearchItem _item) noexcept
{
  using CommonLogic::ResearchItem;
  switch (_item)
  {
  case ResearchItem::SettlerShip:
  case ResearchItem::Freighter:
  case ResearchItem::GovernorsCharter:
  case ResearchItem::DeepArray:
  case ResearchItem::GuardShip:
  case ResearchItem::DugInDefenses:
  case ResearchItem::LowThrustDrive:
  case ResearchItem::HardBurnDrive:
  case ResearchItem::PicketBuoy:
  case ResearchItem::SurveyDrone:
  case ResearchItem::ConvoyEscort:
  case ResearchItem::ReliefStandingOrder:
  case ResearchItem::RunningDark:
    return true;
  }
  return false;
}

bool ResearchEnded(std::span<const ResearchOffer> _offers) noexcept
{
  return !_offers.empty() && std::ranges::all_of(_offers,
                                                 [](const ResearchOffer& _offer) {
                                                   return _offer.refusal == CommonLogic::ResearchRefusal::Researched ||
                                                          _offer.refusal == CommonLogic::ResearchRefusal::TreeDone;
                                                 });
}

std::wstring ResearchRefusalText(const ResearchOffer& _offer, const BaseSnapshot& _base)
{
  if (!_offer.refusal.has_value())
  {
    return {};
  }
  using CommonLogic::ResearchRefusal;
  switch (*_offer.refusal)
  {
  case ResearchRefusal::NoLab:
    return L"Needs a Lab at home.";
  case ResearchRefusal::TreeDone:
    return std::wstring(RESEARCH_ENDED_TEXT);
  case ResearchRefusal::Researched:
    return L"Researched.";
  case ResearchRefusal::AlreadyQueued:
    return L"In the Lab's queue.";
  case ResearchRefusal::EarlierNeeded:
  {
    const std::optional<CommonLogic::ResearchItem> earlier = CommonLogic::EarlierItem(_offer.item);
    return earlier.has_value() ? std::format(L"Needs {} first.", ResearchLabel(*earlier))
                               : std::wstring(L"Needs the item before it first.");
  }
  case ResearchRefusal::LabTooLow:
    return std::format(L"Needs Lab {}.", CommonLogic::LabLevelFor(_offer.item));
  case ResearchRefusal::QueueFull:
    return std::format(L"The Lab is busy: {} of {} in its queue.", _base.research.size(), CommonLogic::RESEARCH_QUEUE_SLOTS);
  case ResearchRefusal::GoodsShort:
  {
    const std::int64_t materials = std::max<std::int64_t>(0, _base.pool.materials.amountTenths - _base.pool.materials.reserveTenths);
    const std::int64_t propellant = std::max<std::int64_t>(0, _base.pool.propellant.amountTenths - _base.pool.propellant.reserveTenths);
    if (materials < _offer.cost.materialsTenths)
    {
      return std::format(L"Needs {} materials above the reserve; {} spare.", UnitsText(_offer.cost.materialsTenths), UnitsText(materials));
    }
    return std::format(L"Needs {} propellant above the reserve; {} spare.", UnitsText(_offer.cost.propellantTenths), UnitsText(propellant));
  }
  }
  return {};
}

} // namespace GameApp
