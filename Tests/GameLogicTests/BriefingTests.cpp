#include "pch.h"

#include "AnswerComparison.h"
#include "Arden.h"
#include "Briefing.h"
#include "Catalogue.h"
#include "Desk.h"
#include "Doctrine.h"
#include "Fight.h"
#include "FirstWeek.h"
#include "Flight.h"
#include "HostedRun.h"
#include "Ids.h"
#include "Ledger.h"
#include "Module.h"
#include "Order.h"
#include "PlaceView.h"
#include "RulersDesk.h"
#include "SeatBrief.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BriefingCard;
using CommonLogic::BriefingGroup;
using CommonLogic::CardKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::HostedRun;

namespace GameLogicTests
{

namespace
{

// The runs of Archive/Interface.md 15. The run starts on Monday 07:00 (MvpPlan 3.2).
constexpr SimTime MONDAY_0703 = SimTime::Milliseconds(3 * CommonLogic::MILLISECONDS_PER_MINUTE);
constexpr SimTime MONDAY_0720 = SimTime::Milliseconds(20 * CommonLogic::MILLISECONDS_PER_MINUTE);
constexpr SimTime WEDNESDAY_0600 = SimTime::Milliseconds(2 * CommonLogic::MILLISECONDS_PER_DAY - CommonLogic::MILLISECONDS_PER_HOUR);
constexpr SimTime THURSDAY_0700 = SimTime::Milliseconds(3 * CommonLogic::MILLISECONDS_PER_DAY);

/// The Briefing of _run's seat at its own time, read as the client reads the desk.
class BriefingBench
{
public:
  explicit BriefingBench(const HostedRun& _run)
    : m_run(_run),
      m_arden(CommonLogic::MakeSystem(_run.Brief().system))
  {
    for (const CommonLogic::BriefRegion& region : _run.Brief().regions)
    {
      m_regions.push_back({region.region, region.governor});
    }
  }

  [[nodiscard]] CommonLogic::DeskInputs Inputs()
  {
    m_inMotion = CommonLogic::OperationsInMotion(m_run.View());
    CommonLogic::DeskInputs inputs;
    inputs.now = m_run.Now();
    inputs.seat = m_run.SeatNow();
    inputs.delayScaleHundredths = m_run.DelayScaleHundredths();
    inputs.regions = m_regions;
    inputs.inMotion = m_inMotion;
    return inputs;
  }

  [[nodiscard]] CommonLogic::Briefing Read()
  {
    return CommonLogic::ReadBriefing(m_run.View(), m_arden, Inputs());
  }

  [[nodiscard]] const CommonLogic::BriefRegion& Region(const std::string& _name) const
  {
    for (const CommonLogic::BriefRegion& region : m_run.Brief().regions)
    {
      if (region.name == _name)
      {
        return region;
      }
    }
    throw std::logic_error("The brief has no such region.");
  }

  /// The names of the places _readings are about.
  [[nodiscard]] std::set<std::string> PlacesOf(const std::vector<std::size_t>& _readings) const
  {
    std::set<std::string> names;
    for (const std::size_t reading : _readings)
    {
      const CommonLogic::Situation& situation = m_run.View().Situations()[reading].report.situation;
      names.insert(m_arden.BodyAt(CommonLogic::BodyId{static_cast<std::uint16_t>(situation.about.subject)}).name);
    }
    return names;
  }

  /// The one raid card of _region; the test fails unless there is exactly one.
  [[nodiscard]] static const BriefingCard& OnlyRaidOf(const CommonLogic::Briefing& _briefing, CommonLogic::PlaceId _region)
  {
    const BriefingCard* raid = nullptr;
    for (const BriefingCard& card : _briefing.cards)
    {
      if (card.kind == CardKind::Raid && card.region == _region)
      {
        if (raid != nullptr)
        {
          throw std::logic_error("The region has more than one raid card.");
        }
        raid = &card;
      }
    }
    if (raid == nullptr)
    {
      throw std::logic_error("The region has no raid card.");
    }
    return *raid;
  }

  [[nodiscard]] const CommonLogic::StarSystem& Arden() const noexcept
  {
    return m_arden;
  }

private:
  const HostedRun& m_run;
  CommonLogic::StarSystem m_arden;
  std::vector<CommonLogic::DeskRegion> m_regions;
  std::vector<CommonLogic::InMotion> m_inMotion;
};

/// The value a test expects to be there; a test that finds none fails here.
template <typename T> [[nodiscard]] const T& Held(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("A value was expected and there was none.");
  }
  return *_value;
}

[[nodiscard]] HostedRun OneRaidRun()
{
  HostedRun run;
  if (!run.Begin(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, GameLogic::HOSTED_RUN_SEED, HostedRun::Raids::OneRaid))
  {
    throw std::logic_error("The one-raid run could not be built.");
  }
  return run;
}

/// The Ruler's Desk with a raider of _points from Ashfall landing at Farpoint, the Pale's outpost, on
/// Monday at 13:00, and the Pale standing to against unknown ships and on _assault to a siege; hosted,
/// as the seat reads it, until a day and a half after it lands. Standing to, the Pale Guard does not
/// shadow the raider, so it is not identified on its way and its raid runs on to its siege. A raider
/// of 5 is more than the Pale Guard of 2 will relieve, so the siege runs on: to Farpoint's fall when the
/// clock runs out, or to its scuttle in the clock's last hours.
[[nodiscard]] HostedRun FarpointRaid(std::int32_t _points, CommonLogic::Response _assault)
{
  constexpr CommonLogic::BodyId ASHFALL{5};
  constexpr CommonLogic::BodyId FARPOINT{7};
  constexpr int DEPARTURE_CORRECTIONS = 4;
  const CommonLogic::FlightProfile oneG{CommonLogic::MILLI_G_PER_G, std::nullopt};
  GameLogic::RulersDesk desk = GameLogic::MakeRulersDesk(GameLogic::HOSTED_RUN_SEED, 1);
  CommonLogic::Doctrine doctrine;
  doctrine.Stand(CommonLogic::Response::StandTo);
  doctrine.Stand(_assault);
  const SimTime lands = SimTime::Start() + SimDuration::Hours(6);
  SimTime departure = lands;
  for (int correction = 0; correction < DEPARTURE_CORRECTIONS; ++correction)
  {
    const std::optional<CommonLogic::Flight> flight = CommonLogic::PlanFlight(desk.universe.System(), ASHFALL, FARPOINT, departure, oneG);
    departure = departure + (lands - Held(flight).arrival);
  }
  const std::optional<CommonLogic::ForceId> raider =
    desk.universe.AddForceInFlight(GameLogic::RAIDER_EMPIRE, _points, ASHFALL, FARPOINT, departure, oneG);
  if (!desk.universe.SetDoctrine(desk.pale, doctrine) || !raider.has_value() || !desk.universe.SetHome(*raider, ASHFALL))
  {
    throw std::logic_error("The raid on Farpoint could not be set.");
  }
  HostedRun run;
  if (!run.Begin(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, GameLogic::HOSTED_RUN_SEED, HostedRun::Raids::Drill) ||
      !run.Restore(desk.universe.Save().Bytes(), CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS))
  {
    throw std::logic_error("The raid on Farpoint could not be hosted.");
  }
  run.CatchUp(lands + SimDuration::Hours(36));
  return run;
}

/// That the groups of _briefing come in the order of BriefingGroup.
[[nodiscard]] bool GroupsInOrder(const CommonLogic::Briefing& _briefing)
{
  return std::ranges::is_sorted(_briefing.cards, {}, &BriefingCard::group);
}

} // namespace

// MvpPlan S4.13: the model of UIDesignSystem.md 6.2, on the runs of Archive/Interface.md 15.
TEST_CLASS(BriefingTests)
{
public:
  // The owner's moment: one raid card for Vesper, yours to change, holding Vesper Works and Vesper Cut.
  TEST_METHOD(AtTheOwnersMomentVesperHasOneRaidCardThatIsYoursToChange)
  {
    HostedRun run;
    run.CatchUp(MONDAY_0703);
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    Assert::IsTrue(GroupsInOrder(briefing));

    const CommonLogic::BriefRegion& vesper = bench.Region("Vesper");
    const BriefingCard& raid = BriefingBench::OnlyRaidOf(briefing, vesper.region);
    Assert::IsTrue(raid.group == BriefingGroup::YoursToChange);
    Assert::IsTrue(bench.PlacesOf(raid.situations) == std::set<std::string>{"Vesper Works", "Vesper Cut"});
    Assert::IsTrue(bench.PlacesOf(raid.help) == std::set<std::string>{"Vesper Cut"}, L"the help raised with the raid is on its card");
    Assert::IsTrue(raid.contact.has_value() && raid.contact->index == 8);

    // A change still lands in time: change by is after now and before standing orders act.
    Assert::IsTrue(raid.actBy.has_value() && raid.decideBy.has_value());
    Assert::IsTrue(run.Now() < Held(raid.decideBy) && Held(raid.decideBy) < Held(raid.actBy));
    // As the mockup draws it: standing orders act at 09:50, the governor's own act-by (ADR-011), so a
    // change must leave by 09:48.
    Assert::AreEqual(std::string("Mon 09:50"), CommonLogic::FormatClock(Held(raid.actBy), SimDuration::Hours(7)));
    Assert::IsFalse(raid.actByEstimated);
    Assert::AreEqual(std::string("Mon 09:48"), CommonLogic::FormatClock(Held(raid.decideBy), SimDuration::Hours(7)));

    // Nothing else of Vesper is left over as a card of its own to decide.
    for (const BriefingCard& card : briefing.cards)
    {
      Assert::IsFalse(&card != &raid && card.region == vesper.region &&
                      (card.group == BriefingGroup::NeedsYou || card.group == BriefingGroup::YoursToChange));
    }
    Assert::AreEqual(std::size_t{0}, briefing.CountOf(BriefingGroup::NeedsYou));
  }

  // The drill's moment: one raid card for Home, with Halla, Brask and Tuve.
  TEST_METHOD(AtMondayMorningOfTheOneRaidRunHomeHasOneRaidCard)
  {
    HostedRun run = OneRaidRun();
    run.CatchUp(MONDAY_0720);
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    Assert::IsTrue(GroupsInOrder(briefing));

    const BriefingCard& raid = BriefingBench::OnlyRaidOf(briefing, bench.Region("Home").region);
    Assert::IsTrue(raid.group == BriefingGroup::NeedsYou);
    Assert::IsTrue(bench.PlacesOf(raid.situations) == std::set<std::string>{"Halla", "Brask", "Tuve"});
    Assert::IsTrue(bench.PlacesOf(raid.help) == std::set<std::string>{"Brask", "Tuve"});
    Assert::IsTrue(raid.decideBy.has_value() && Held(raid.decideBy) > run.Now() && Held(raid.decideBy) < Held(raid.actBy));

    // Needs you is sorted by decide by, and the next news is the earliest. The governors report act-by
    // from the start (ADR-011), so the convoys the raid threatens are decisions with decide bys of
    // their own: convoy 0's, Tue 09:40, comes before the raid's, and convoy 1's, Fri 15:40, after it.
    Assert::AreEqual(std::size_t{3}, briefing.CountOf(BriefingGroup::NeedsYou));
    Assert::IsTrue(&briefing.cards[1] == &raid);
    for (const std::size_t convoy : {std::size_t{0}, std::size_t{2}})
    {
      const BriefingCard& card = briefing.cards[convoy];
      Assert::IsTrue(card.kind == CardKind::Situation && card.situations.size() == 1);
      Assert::IsTrue(run.View().Situations()[card.situations.front()].report.situation.about.kind ==
                     CommonLogic::SituationKind::ConvoyThreatened);
    }
    Assert::AreEqual(std::string("Tue 09:40"), CommonLogic::FormatClock(Held(briefing.cards[0].decideBy), SimDuration::Hours(7)));
    Assert::AreEqual(std::string("Fri 15:40"), CommonLogic::FormatClock(Held(briefing.cards[2].decideBy), SimDuration::Hours(7)));
    Assert::IsTrue(briefing.nextNews == briefing.cards[0].decideBy);
  }

  // After a standing-order change to the Pale at Thu 07:00, the next news is its confirmation at 17:00.
  TEST_METHOD(AfterAStandingOrderChangeToThePaleTheNextNewsIsFiveOClock)
  {
    HostedRun run = OneRaidRun();
    run.CatchUp(THURSDAY_0700);
    BriefingBench bench(run);
    CommonLogic::OrderRequest change;
    change.kind = CommonLogic::OrderKind::SetStandingAnswer;
    change.recipient = bench.Region("the Pale").region;
    change.response = CommonLogic::Response::Shadow;
    const std::optional<std::uint64_t> sent = run.Submit(change);
    Assert::IsTrue(sent.has_value());

    const CommonLogic::Briefing briefing = bench.Read();
    // As the clock shows it, to the minute: the confirmation leaves the Pale at noon and lands here at 17:00.
    Assert::IsTrue(briefing.nextNews.has_value());
    Assert::AreEqual(std::string("Thu 17:00"), CommonLogic::FormatClock(Held(briefing.nextNews), SimDuration::Hours(7)));
    Assert::AreEqual(std::size_t{0}, briefing.CountOf(BriefingGroup::NeedsYou));
    Assert::AreEqual(std::size_t{1}, briefing.CountOf(BriefingGroup::InMotion));
    const auto inMotion = std::ranges::find(briefing.cards, BriefingGroup::InMotion, &BriefingCard::group);
    Assert::IsTrue(inMotion->kind == CardKind::Order && inMotion->order == Held(sent));
  }

  // UIDesignSystem.md 6.2: a raid that is over is one "Handled for you" card, with its assault and its help.
  TEST_METHOD(ARaidThatIsOverIsOneCard)
  {
    HostedRun run = OneRaidRun();
    run.CatchUp(THURSDAY_0700);
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    Assert::IsTrue(GroupsInOrder(briefing));

    const CommonLogic::PlaceId home = bench.Region("Home").region;
    const BriefingCard* over = nullptr;
    for (const BriefingCard& card : briefing.cards)
    {
      Assert::IsFalse(card.kind == CardKind::Raid, L"nothing of the raid is open");
      if (card.kind == CardKind::RaidOver)
      {
        Assert::IsTrue(over == nullptr, L"one card for the one raid");
        over = &card;
      }
    }
    Assert::IsTrue(over != nullptr && over->group == BriefingGroup::HandledForYou && over->region == home);
    Assert::IsTrue(over->contact.has_value() && Held(over->contact).index == 7);
    Assert::IsTrue(bench.PlacesOf(over->situations) == std::set<std::string>{"Halla", "Brask", "Tuve"});

    // It holds the siege of Tuve and the help sent for it, and ends when its last situation did.
    bool assault = false;
    SimTime last;
    for (const std::size_t reading : over->situations)
    {
      const CommonLogic::Situation& situation = run.View().Situations()[reading].report.situation;
      assault = assault || situation.about.kind == CommonLogic::SituationKind::SettlementUnderAssault;
      Assert::IsTrue(situation.ended.has_value() && situation.about.kind != CommonLogic::SituationKind::ConvoyThreatened);
      last = std::max(last, Held(situation.ended));
    }
    Assert::IsTrue(assault);
    Assert::IsTrue(over->ended == last);

    // No situation of the raid is left over as a card of its own.
    for (const BriefingCard& card : briefing.cards)
    {
      if (card.kind != CardKind::Situation)
      {
        continue;
      }
      const CommonLogic::Situation& situation = run.View().Situations()[card.situations.front()].report.situation;
      Assert::IsTrue(situation.about.kind == CommonLogic::SituationKind::ConvoyThreatened);
    }
  }

  // D60: at Wed 06:00 of the one-raid run the raiders could have reached Tuve from 04:57 there, and no
  // siege has been heard. The help for Brask and for Tuve, which waits on a siege, is watched with no
  // siege heard: handled for you, not a decision and not "too late".
  TEST_METHOD(AThreatWithNoSiegeHeardIsHandledForYou)
  {
    HostedRun run = OneRaidRun();
    run.CatchUp(WEDNESDAY_0600);
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    Assert::IsTrue(GroupsInOrder(briefing));

    std::vector<std::size_t> watched;
    for (const BriefingCard& card : briefing.cards)
    {
      if (card.report == CommonLogic::RegionReportKind::NoSiegeHeard)
      {
        Assert::IsTrue(card.group == BriefingGroup::HandledForYou && card.kind == CardKind::Situation);
        Assert::IsFalse(card.decideBy.has_value());
        Assert::IsTrue(run.View().Situations()[card.situations.front()].report.situation.about.kind ==
                       CommonLogic::SituationKind::SettlementThreatened);
        watched.push_back(card.situations.front());
      }
    }
    Assert::IsTrue(bench.PlacesOf(watched) == std::set<std::string>{"Brask", "Tuve"});
  }

  // D163: a raid is one story. When the day-5 scout reaches an undefended Cradle and lays siege, the
  // inbound card gives way to the siege's, which names the raid's contact; "Raid on Cradle: over"
  // comes only when the siege ends, and holds the siege.
  TEST_METHOD(ARaidIsOverOnlyWhenItsSiegeEnds)
  {
    HostedRun run;
    Assert::IsTrue(run.BeginFirstWeek(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    const auto openSiege = [&run]() -> std::optional<std::size_t>
    {
      const auto readings = run.View().Situations();
      for (std::size_t index = 0; index < readings.size(); ++index)
      {
        const CommonLogic::Situation& situation = readings[index].report.situation;
        if (situation.about.kind == CommonLogic::SituationKind::SettlementUnderAssault && !situation.ended.has_value())
        {
          return index;
        }
      }
      return std::nullopt;
    };
    const auto raidOver = [](const CommonLogic::Briefing& _briefing)
    { return std::ranges::find(_briefing.cards, CardKind::RaidOver, &BriefingCard::kind); };

    // The scout reaches Cradle on day 5 at about 10:40; the siege is heard at once there.
    SimTime now = GameLogic::FirstWeekTime(5, 9);
    std::optional<std::size_t> siege;
    while (!siege.has_value() && now < GameLogic::FirstWeekTime(6, 0))
    {
      now = now + SimDuration::Minutes(5);
      run.CatchUp(now);
      siege = openSiege();
    }
    Assert::IsTrue(siege.has_value(), L"the scout lays siege to an undefended Cradle");
    {
      BriefingBench bench(run);
      const CommonLogic::Briefing briefing = bench.Read();
      Assert::IsTrue(GroupsInOrder(briefing));
      Assert::IsTrue(raidOver(briefing) == briefing.cards.end(), L"the raid is not over while its siege stands");
      const auto story = std::ranges::find_if(briefing.cards, [&](const BriefingCard& _card)
                                              { return std::ranges::find(_card.situations, Held(siege)) != _card.situations.end(); });
      Assert::IsTrue(story != briefing.cards.end() && story->kind == CardKind::Situation && story->contact.has_value());
      // The scout's arrival is not news of its own: the inbound card has become the siege's.
      for (const BriefingCard& card : briefing.cards)
      {
        if (card.kind == CardKind::Situation)
        {
          Assert::IsFalse(run.View().Situations()[card.situations.front()].report.situation.about.kind ==
                          CommonLogic::SituationKind::UnknownContactInbound);
        }
      }
    }

    // A home is never taken (D163's sacked ends a siege elsewhere): the raiders stay until beaten off
    // or paid off. Paid off here, the siege ends, and with it the raid, as one card of news.
    CommonLogic::OrderRequest payOff;
    payOff.kind = CommonLogic::OrderKind::Answer;
    payOff.recipient = run.View().Situations()[Held(siege)].report.region;
    payOff.premise = run.View().Situations()[Held(siege)].report.situation.about;
    payOff.response = CommonLogic::Response::BuyThemOff;
    Assert::IsTrue(run.Submit(payOff).has_value());
    const SimTime giveUp = now + SimDuration::Days(1);
    while (!run.View().Situations()[Held(siege)].report.situation.ended.has_value() && now < giveUp)
    {
      now = now + SimDuration::Minutes(10);
      run.CatchUp(now);
      {
        BriefingBench during(run);
        const CommonLogic::Briefing briefing = during.Read();
        if (!run.View().Situations()[Held(siege)].report.situation.ended.has_value())
        {
          Assert::IsTrue(raidOver(briefing) == briefing.cards.end(), L"never over while the siege stands");
        }
      }
    }
    const std::optional<SimTime> ended = run.View().Situations()[Held(siege)].report.situation.ended;
    Assert::IsTrue(ended.has_value(), L"paid off, the siege ends");
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    const auto over = raidOver(briefing);
    Assert::IsTrue(over != briefing.cards.end() && over->group == BriefingGroup::HandledForYou);
    Assert::IsTrue(std::ranges::find(over->situations, Held(siege)) != over->situations.end());
    Assert::IsTrue(Held(over->ended) >= Held(ended));
    Assert::IsFalse(std::ranges::any_of(briefing.cards, [](const BriefingCard& _card) { return _card.kind == CardKind::Raid; }));
  }

  // A-15: a guard ship at Cradle, dug in behind Defences 1, turns the scout home without a siege
  // (D122). The seat's situation for the unknown ships ends because they arrived, and the raid is
  // over only on Cradle's word from after the arrival, which says no raider stayed and no fight was
  // fought: one card, over, that knows when that word was sent.
  TEST_METHOD(ARaidTurnedHomeAtCradleIsOverOnCradlesWord)
  {
    GameLogic::FirstWeek week = GameLogic::MakeFirstWeek(GameLogic::HOSTED_RUN_SEED, 1);
    Assert::AreEqual(1, week.universe.OrderBuild(week.start.outpost, CommonLogic::ModuleKind::Defenses).value_or(0));
    static_cast<void>(week.universe.AddForce(GameLogic::PLAYER_EMPIRE, 1, week.cradle));
    const CommonLogic::ForceId scout = week.raiders.raids[GameLogic::FIRST_WEEK_SCOUT];
    const std::optional<CommonLogic::Flight>& flight = week.universe.Truth().ForceAt(scout).flight;
    Assert::IsTrue(flight.has_value());
    const SimTime arrival = flight.has_value() ? flight->arrival : SimTime{};

    const CommonLogic::SeatBrief brief = GameLogic::BriefOf(week);
    std::vector<CommonLogic::DeskRegion> regions;
    regions.reserve(brief.regions.size());
    for (const CommonLogic::BriefRegion& region : brief.regions)
    {
      regions.push_back({region.region, region.governor});
    }
    const auto read = [&]()
    {
      CommonLogic::DeskInputs inputs;
      inputs.now = week.universe.Now();
      inputs.seat = {week.cradle, std::nullopt};
      inputs.regions = regions;
      return CommonLogic::ReadBriefing(week.universe.View(week.seat), week.universe.Truth().System(), inputs);
    };
    const auto raidOver = [](const CommonLogic::Briefing& _briefing)
    { return std::ranges::count(_briefing.cards, CardKind::RaidOver, &BriefingCard::kind); };

    static_cast<void>(week.universe.AdvanceTo(arrival - SimDuration::Minutes(5)));
    Assert::AreEqual(std::ptrdiff_t{0}, raidOver(read()), L"the scout is still coming");

    static_cast<void>(week.universe.AdvanceTo(arrival + SimDuration::Hours(6)));
    const CommonLogic::PlaceView& view = week.universe.View(week.seat);
    const auto inbound =
      std::ranges::find_if(view.Situations(),
                           [&](const CommonLogic::SituationReading& _reading)
                           {
                             return _reading.report.situation.about.kind == CommonLogic::SituationKind::UnknownContactInbound &&
                                    _reading.report.situation.contact == scout;
                           });
    Assert::IsTrue(inbound != view.Situations().end() && inbound->report.situation.ended.has_value());
    Assert::IsTrue(inbound != view.Situations().end() && inbound->report.situation.endedBecause == CommonLogic::SituationEnd::Arrived);
    const CommonLogic::SettlementReading* word = view.FindSettlement(week.cradle);
    Assert::IsTrue(word != nullptr && !word->report.siegeSince.has_value() && word->report.contacts.empty() && !word->report.fought);

    const CommonLogic::Briefing briefing = read();
    Assert::IsTrue(GroupsInOrder(briefing));
    Assert::AreEqual(std::ptrdiff_t{1}, raidOver(briefing));
    const auto over = std::ranges::find(briefing.cards, CardKind::RaidOver, &BriefingCard::kind);
    Assert::IsTrue(over != briefing.cards.end() && over->group == BriefingGroup::HandledForYou);
    Assert::IsTrue(over != briefing.cards.end() && over->endedBecause == CommonLogic::SituationEnd::Arrived && !over->fought);
    Assert::IsTrue(over != briefing.cards.end() && word != nullptr && over->placeWord == word->report.at);
    Assert::IsTrue(over != briefing.cards.end() && over->lastInbound.has_value() &&
                   &view.Situations()[Held(over->lastInbound)] == &*inbound);
    Assert::IsFalse(std::ranges::any_of(briefing.cards, [](const BriefingCard& _card) { return _card.kind == CardKind::Raid; }));
  }

  // D167: left unanswered, the siege of Cradle ends with one sack, the raiders gone with what they took.
  // The raid is then over, one card of news that tells the sack; the sack is not a card of its own.
  TEST_METHOD(ARaidEndsWithASackAtHome)
  {
    HostedRun run;
    Assert::IsTrue(run.BeginFirstWeek(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS));
    SimTime now = GameLogic::FirstWeekTime(5, 9);
    const auto plundered = [&run]()
    {
      return std::ranges::count_if(run.View().LastTransmissions(),
                                   [](const CommonLogic::LastTransmissionReading& _reading) { return _reading.transmission.plundered; });
    };
    while (plundered() == 0 && now < GameLogic::FirstWeekTime(13, 0))
    {
      now = now + SimDuration::Minutes(10);
      run.CatchUp(now);
    }
    Assert::AreEqual(std::ptrdiff_t{1}, plundered(), L"the siege ends in a sack");
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    // The scout's raid and the week-2 raid that joined its siege on day 11 end together with the sack:
    // one story, one card, holding the siege.
    Assert::AreEqual(std::ptrdiff_t{1}, std::ranges::count(briefing.cards, CardKind::RaidOver, &BriefingCard::kind));
    const auto over = std::ranges::find(briefing.cards, CardKind::RaidOver, &BriefingCard::kind);
    Assert::IsTrue(over != briefing.cards.end() && over->sacked && over->group == BriefingGroup::HandledForYou);
    Assert::IsTrue(over != briefing.cards.end() && run.View().LastTransmissions()[over->lastTransmission].transmission.plundered);
    Assert::IsTrue(over != briefing.cards.end() &&
                   std::ranges::any_of(over->situations,
                                       [&run](std::size_t _index) {
                                         return run.View().Situations()[_index].report.situation.about.kind ==
                                                CommonLogic::SituationKind::SettlementUnderAssault;
                                       }));
    Assert::IsFalse(
      std::ranges::any_of(briefing.cards, [](const BriefingCard& _card) { return _card.kind == CardKind::LastTransmission; }));
    Assert::IsFalse(std::ranges::any_of(briefing.cards, [](const BriefingCard& _card) { return _card.kind == CardKind::Raid; }));

    // No second plunder follows: the raiders have gone.
    run.CatchUp(GameLogic::FirstWeekTime(14, 0));
    Assert::AreEqual(std::ptrdiff_t{1}, plundered());
  }

  // The owner's answer of 14 December 2026: a raid whose siege ends with an outpost fallen, or scuttled,
  // is over in one card that tells the loss, as D167's sack is, and the loss is not a card of its own.
  TEST_METHOD(ARaidEndsWithAnOutpostFallenOrScuttled)
  {
    for (const bool scuttle : {false, true})
    {
      const HostedRun run = FarpointRaid(5, scuttle ? CommonLogic::Response::EvacuateAndScuttle : CommonLogic::Response::Hold);
      const auto lost = std::ranges::find_if(run.View().LastTransmissions(), [](const CommonLogic::LastTransmissionReading& _reading)
                                             { return !_reading.transmission.plundered; });
      Assert::IsTrue(lost != run.View().LastTransmissions().end(), L"Farpoint is lost");
      Assert::AreEqual(scuttle, lost->transmission.scuttled, L"Farpoint is lost as its standing order has it");

      BriefingBench bench(run);
      const CommonLogic::Briefing briefing = bench.Read();
      Assert::AreEqual(std::ptrdiff_t{1}, std::ranges::count(briefing.cards, CardKind::RaidOver, &BriefingCard::kind));
      const auto over = std::ranges::find(briefing.cards, CardKind::RaidOver, &BriefingCard::kind);
      Assert::IsTrue(over != briefing.cards.end() && over->lost && !over->sacked && over->group == BriefingGroup::HandledForYou,
                     L"the raid is over, with Farpoint lost");
      Assert::IsTrue(over != briefing.cards.end() && &run.View().LastTransmissions()[over->lastTransmission] == &*lost,
                     L"the card tells Farpoint's loss");
      Assert::IsTrue(over != briefing.cards.end() &&
                       std::ranges::any_of(over->situations,
                                           [&run](std::size_t _index)
                                           {
                                             const CommonLogic::Situation& situation = run.View().Situations()[_index].report.situation;
                                             return situation.about.kind == CommonLogic::SituationKind::SettlementUnderAssault &&
                                                    situation.ended.has_value();
                                           }),
                     L"the card holds the siege");
      Assert::IsFalse(
        std::ranges::any_of(briefing.cards, [](const BriefingCard& _card) { return _card.kind == CardKind::LastTransmission; }),
        L"the loss is not a card of its own");
    }
  }

  // While its places are still threatened, a raid is not over.
  TEST_METHOD(ARaidThatIsUnderWayIsNotFolded)
  {
    HostedRun run;
    run.CatchUp(MONDAY_0703);
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    Assert::IsFalse(std::ranges::any_of(briefing.cards, [](const BriefingCard& _card) { return _card.kind == CardKind::RaidOver; }));
  }

  // UIDesignSystem.md 6.7's "Now it would stay in": a guard of 3 against 8 to 10 refuses at up to 3 to 2 against.
  TEST_METHOD(AGuardOfThreeAgainstEightToTenRefusesAtThreeToTwo)
  {
    CommonLogic::CompareInputs inputs;
    inputs.situation = CommonLogic::SituationKind::UnknownContactInbound;
    inputs.limit = CommonLogic::AcceptedOdds::ThreeToTwo;
    inputs.guardPoints = 3;
    inputs.reservePoints = 3;
    inputs.enemyLowPoints = 8;
    inputs.enemyHighPoints = 10;
    const auto answers = CommonLogic::CompareAnswers(inputs);
    Assert::IsTrue(answers[0].response == CommonLogic::Response::StandTo && answers[0].outputPercent == 75);
    Assert::IsTrue(answers[1].response == CommonLogic::Response::Shadow && answers[1].leavingPoints == 1);
    const CommonLogic::AnswerComparison& meet = answers[2];
    Assert::IsTrue(meet.response == CommonLogic::Response::CoverTheApproach);
    Assert::IsTrue(meet.ownPoints == 3 && !meet.dugIn);
    Assert::IsTrue(meet.wouldFight.has_value() && !*meet.wouldFight);

    // At any odds it would fight; against a contact whose band is not known, nothing is said.
    inputs.limit = CommonLogic::AcceptedOdds::Any;
    Assert::IsTrue(CommonLogic::CompareAnswers(inputs)[2].wouldFight == true);
    inputs.enemyLowPoints.reset();
    inputs.enemyHighPoints.reset();
    Assert::IsFalse(CommonLogic::CompareAnswers(inputs)[2].wouldFight.has_value());

    // The other catalogue's figures.
    inputs.situation = CommonLogic::SituationKind::SupplyLow;
    const auto supply = CommonLogic::CompareAnswers(inputs);
    Assert::IsTrue(supply[0].outputPercent == 50 && supply[1].deliveredUnits == 20);
    Assert::IsTrue(supply[2].deliveredUnits == 30 && supply[2].priceMaterials == 120);

    // Buying raiders off costs the price the governor last reported, in whole materials rounded up,
    // and nothing is said where it reported none (D63, D75).
    inputs.situation = CommonLogic::SituationKind::SettlementUnderAssault;
    Assert::IsFalse(CommonLogic::CompareAnswers(inputs)[2].priceMaterials.has_value());
    inputs.buyOffPriceTenths = 545;
    Assert::IsTrue(CommonLogic::CompareAnswers(inputs)[2].priceMaterials == 55);
  }

  // The same, read from the seat's view at the owner's moment: the Vesper Guard against contact 8.
  TEST_METHOD(AtTheOwnersMomentMeetingThemOutsideWouldStayIn)
  {
    HostedRun run;
    run.CatchUp(MONDAY_0703);
    BriefingBench bench(run);
    const CommonLogic::Briefing briefing = bench.Read();
    const CommonLogic::BriefRegion& vesper = bench.Region("Vesper");
    const BriefingCard& raid = BriefingBench::OnlyRaidOf(briefing, vesper.region);
    const CommonLogic::Situation& works = run.View().Situations()[raid.situations.front()].report.situation;

    const CommonLogic::CompareInputs inputs = CommonLogic::CompareInputsFor(run.View(), works, vesper.governor, vesper.odds);
    Assert::IsTrue(inputs.guardPoints == 3 && inputs.enemyLowPoints == 8 && inputs.enemyHighPoints == 10);
    Assert::IsTrue(CommonLogic::CompareAnswers(inputs)[2].wouldFight == false);
  }
};

} // namespace GameLogicTests
