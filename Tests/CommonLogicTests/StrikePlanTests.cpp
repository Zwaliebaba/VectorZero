#include "pch.h"

#include "Fight.h"
#include "Flight.h"
#include "Ids.h"
#include "OperationPlan.h"
#include "Order.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "StrikePlan.h"
#include "Tuning.h"
#include "Valen.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::Aim;
using CommonLogic::EndCondition;
using CommonLogic::OperationPlan;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

[[nodiscard]] CommonLogic::BodyId Find(const CommonLogic::StarSystem& _system, std::string_view _name)
{
  const std::optional<CommonLogic::BodyId> body = _system.FindBody(_name);
  if (!body.has_value())
  {
    throw std::logic_error("Valen has no such body.");
  }
  return *body;
}

/// A strike of one force as every build before the ships wrote it.
[[nodiscard]] OperationPlan StrikeOfOneForce()
{
  OperationPlan plan;
  plan.aim = Aim::Strike;
  plan.target = CommonLogic::BodyId{5};
  plan.thrustMilliG = 300;
  plan.end = EndCondition::ReturnByDate;
  plan.returnBy = SimTime::Start() + SimDuration::Days(9);
  plan.odds = CommonLogic::AcceptedOdds::TwoToOne;
  return plan;
}

/// The bytes of a plan as the format has held it since operations were saved: the aim, the target,
/// the thrust, the end condition, the date, the odds if it has its own, and the convoy. _aimFlags is
/// set in the aim's byte.
[[nodiscard]] std::vector<std::byte> BytesBeforeShips(OperationPlan _plan, std::uint8_t _aimFlags = 0)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
  auto aim = static_cast<std::uint8_t>(static_cast<std::uint8_t>(_plan.aim) | _aimFlags);
  archive.Value(aim);
  archive.Value(_plan.target.index);
  archive.Value(_plan.thrustMilliG);
  archive.Value(_plan.end);
  _plan.returnBy.Serialize(archive);
  bool hasOdds = _plan.odds.has_value();
  archive.Value(hasOdds);
  if (_plan.odds.has_value())
  {
    archive.Value(*_plan.odds);
  }
  archive.Value(_plan.convoy);
  return archive.Bytes();
}

[[nodiscard]] std::vector<std::byte> BytesOf(OperationPlan _plan)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
  _plan.Serialize(archive);
  if (!archive.IsGood())
  {
    throw std::logic_error("The plan could not be written.");
  }
  return archive.Bytes();
}

/// The plan _bytes hold, or nothing when they are refused or not used up.
[[nodiscard]] std::optional<OperationPlan> PlanIn(std::vector<std::byte> _bytes)
{
  NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  OperationPlan plan;
  plan.ships = {7}; // what a plan without ships must not keep
  plan.Serialize(archive);
  if (!archive.IsGood() || !archive.AtEnd())
  {
    return std::nullopt;
  }
  return plan;
}

/// A strike of _ships, written as it is saved.
[[nodiscard]] std::vector<std::byte> StrikeBytes(const std::vector<std::uint32_t>& _ships)
{
  std::vector<std::byte> bytes = BytesBeforeShips(StrikeOfOneForce(), CommonLogic::PLAN_SHIPS_FLAG);
  NeuronCore::SaveArchive tail = NeuronCore::SaveArchive::ForWriting();
  auto count = static_cast<std::uint8_t>(_ships.size());
  tail.Value(count);
  for (std::uint32_t ship : _ships)
  {
    tail.Value(ship);
  }
  bytes.insert(bytes.end(), tail.Bytes().begin(), tail.Bytes().end());
  return bytes;
}

} // namespace

TEST_CLASS(StrikePlanTests)
{
public:
  // A plan without ships is saved in the bytes it always had, and those bytes read as they did: an
  // order saved before a strike could name ships still reads, in a plan and in a whole order.
  TEST_METHOD(APlanWithoutShipsKeepsItsBytes)
  {
    const OperationPlan plan = StrikeOfOneForce();
    const std::vector<std::byte> before = BytesBeforeShips(plan);
    Assert::IsTrue(BytesOf(plan) == before);

    const std::optional<OperationPlan> read = PlanIn(before);
    if (!read.has_value())
    {
      Assert::Fail(L"A plan saved before ships was refused.");
      return;
    }
    Assert::IsTrue(read->aim == Aim::Strike && read->target == plan.target && read->thrustMilliG == plan.thrustMilliG &&
                   read->end == plan.end && read->returnBy == plan.returnBy && read->odds == plan.odds && read->convoy == 0);
    Assert::IsTrue(read->ships.empty());

    // The whole order: with ships it is longer by one byte and four for each ship, and nothing else moves.
    CommonLogic::Order order;
    order.kind = CommonLogic::OrderKind::Operation;
    order.operation = plan;
    NeuronCore::SaveArchive without = NeuronCore::SaveArchive::ForWriting();
    order.Serialize(without);
    order.operation.ships = {1, 4, 6};
    order.outpost = 2;
    NeuronCore::SaveArchive with = NeuronCore::SaveArchive::ForWriting();
    order.Serialize(with);
    Assert::IsTrue(without.IsGood() && with.IsGood());
    Assert::AreEqual(without.Bytes().size() + 1 + 3 * sizeof(std::uint32_t), with.Bytes().size());

    NeuronCore::SaveArchive reader = NeuronCore::SaveArchive::ForReading(with.Bytes());
    CommonLogic::Order loaded;
    loaded.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(loaded.operation.ships == std::vector<std::uint32_t>{1, 4, 6} && loaded.operation.aim == Aim::Strike &&
                   loaded.outpost == 2);
    NeuronCore::SaveArchive old = NeuronCore::SaveArchive::ForReading(without.Bytes());
    loaded.Serialize(old);
    Assert::IsTrue(old.IsGood() && old.AtEnd() && loaded.operation.ships.empty());
  }

  // Ships are marked in the top bit of the aim and follow the convoy: a count, then each ship.
  // What is malformed is refused: no ships, too many, out of order, one named twice, a count the
  // bytes do not hold, and ships on a plan that is not a strike.
  TEST_METHOD(AMarksAndAReportsBattleIsSavedByAFlagAndOneWithoutKeepsItsBytes)
  {
    // D420: the byte that says a moment failed, 0 or 1 before, says too that its ships were lost and that
    // a battle follows it.
    CommonLogic::Expectation mark{CommonLogic::OperationMoment::Acts, SimTime::Start(), SimTime::Start()};
    const auto bytesOf = [](auto _value)
    {
      NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
      _value.Serialize(archive);
      return archive.Bytes();
    };
    const auto markIn = [](std::vector<std::byte> _bytes)
    {
      NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
      CommonLogic::Expectation read;
      read.battle.emplace(); // what a mark without one must not keep
      read.Serialize(archive);
      return archive.IsGood() && archive.AtEnd() ? std::optional{read} : std::nullopt;
    };
    constexpr std::size_t MARK_BYTES = 1 + 8 + 8 + 1 + 1;
    std::vector<std::byte> bytes = bytesOf(mark);
    Assert::AreEqual(MARK_BYTES, bytes.size());
    Assert::IsTrue(bytes.back() == std::byte{0});
    std::optional<CommonLogic::Expectation> read = markIn(bytes);
    Assert::IsTrue(read.has_value() && !read->failed && !read->lost && !read->battle.has_value());
    bytes.back() = std::byte{1};
    read = markIn(bytes);
    Assert::IsTrue(read.has_value() && read->failed && !read->lost && !read->battle.has_value());
    bytes.back() = std::byte{2}; // lost, and not failed
    Assert::IsFalse(markIn(bytes).has_value());
    bytes.back() = std::byte{8};
    Assert::IsFalse(markIn(bytes).has_value());

    mark.battle = CommonLogic::BattleReport{4, 3, 3, 0, true, true};
    read = markIn(bytesOf(mark));
    Assert::IsTrue(read.has_value() && read->battle == mark.battle && !read->failed);
    mark.battle->propellantTenths = 62;
    read = markIn(bytesOf(mark));
    Assert::IsTrue(read.has_value() && read->battle == mark.battle);
    mark.battle->ownLeft = 5; // more than there were
    Assert::IsFalse(markIn(bytesOf(mark)).has_value());

    CommonLogic::OperationReport report;
    report.moment = CommonLogic::OperationMoment::Arrives;
    report.failed = true;
    report.lost = true;
    report.battle = CommonLogic::BattleReport{2, 0, 6, 6, true, false};
    report.seen = {{CommonLogic::ForceId{3}, CommonLogic::EmpireId{1}, 6, SimTime::Start()}};
    NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForReading(bytesOf(report));
    CommonLogic::OperationReport back;
    back.Serialize(archive);
    Assert::IsTrue(archive.IsGood() && archive.AtEnd());
    Assert::IsTrue(back.lost && back.failed && back.battle == report.battle && back.seen.size() == 1);
  }

  TEST_METHOD(APlansShipsAreSavedAfterItAndMalformedOnesRefused)
  {
    OperationPlan plan = StrikeOfOneForce();
    plan.ships = {0, 3, 4};
    Assert::IsTrue(BytesOf(plan) == StrikeBytes({0, 3, 4}));
    const std::optional<OperationPlan> read = PlanIn(StrikeBytes({0, 3, 4}));
    Assert::IsTrue(read.has_value() && read->ships == plan.ships && read->aim == Aim::Strike);

    std::vector<std::uint32_t> most;
    most.reserve(CommonLogic::STRIKE_MOST_SHIPS + 1);
    for (std::uint32_t ship = 0; ship < CommonLogic::STRIKE_MOST_SHIPS; ++ship)
    {
      most.push_back(ship * 2);
    }
    Assert::IsTrue(PlanIn(StrikeBytes(most)).has_value());
    most.push_back(100);
    Assert::IsFalse(PlanIn(StrikeBytes(most)).has_value());
    Assert::IsFalse(PlanIn(StrikeBytes({})).has_value());
    Assert::IsFalse(PlanIn(StrikeBytes({3, 2})).has_value());
    Assert::IsFalse(PlanIn(StrikeBytes({2, 2})).has_value());

    std::vector<std::byte> cut = StrikeBytes({1, 2, 3});
    cut.resize(cut.size() - sizeof(std::uint32_t));
    Assert::IsFalse(PlanIn(cut).has_value());

    std::vector<std::byte> notAStrike = StrikeBytes({1, 2});
    notAStrike.front() = static_cast<std::byte>(static_cast<std::uint8_t>(Aim::Reinforce) | CommonLogic::PLAN_SHIPS_FLAG);
    Assert::IsFalse(PlanIn(notAStrike).has_value());

    // A list that cannot be flown is not written either.
    OperationPlan unordered = StrikeOfOneForce();
    unordered.ships = {4, 1};
    NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
    unordered.Serialize(archive);
    Assert::IsFalse(archive.IsGood());
    Assert::IsFalse(unordered.HasValidShips());
    Assert::IsTrue(plan.HasValidShips() && plan.FliesTogether() && !StrikeOfOneForce().FliesTogether());
  }

  // D434: that a strike runs dark is one more bit of the aim's byte, for a base's ships at 1 g alone.
  TEST_METHOD(APlanThatRunsDarkIsABitAndOnlyForABasesShips)
  {
    OperationPlan plan = StrikeOfOneForce();
    plan.thrustMilliG = CommonLogic::MILLI_G_PER_G;
    plan.ships = {1, 2};
    const std::vector<std::byte> lit = BytesOf(plan);
    plan.runsDark = true;
    std::vector<std::byte> dark = BytesOf(plan);
    Assert::IsTrue(dark.front() == (lit.front() | static_cast<std::byte>(CommonLogic::PLAN_DARK_FLAG)));
    const std::optional<OperationPlan> read = PlanIn(dark);
    Assert::IsTrue(read.has_value() && read->runsDark && read->aim == Aim::Strike && read->ships == plan.ships);
    Assert::IsTrue(plan.Profile().burnEachEnd == SimDuration::Hours(CommonLogic::DARK_BURN_EACH_END_HOURS));
    dark.front() = lit.front();
    Assert::IsTrue(dark == lit);

    const auto refused = [](OperationPlan _plan)
    {
      NeuronCore::SaveArchive archive = NeuronCore::SaveArchive::ForWriting();
      _plan.Serialize(archive);
      return !archive.IsGood();
    };
    OperationPlan slow = plan;
    slow.thrustMilliG = 300;
    OperationPlan oneForce = plan;
    oneForce.ships.clear();
    Assert::IsTrue(refused(slow) && refused(oneForce));
  }

  // The shared preview: the moments of the flight in order, word of the fight due after it lands,
  // home only for a strike that comes back, by its date or straight after the fight, and both legs
  // paid for one that comes back.
  TEST_METHOD(TheStrikePreviewGivesTheFlightTheWordAndTheWayHome)
  {
    const CommonLogic::StarSystem valen = CommonLogic::MakeValen();
    const CommonLogic::BodyId cradle = Find(valen, "Cradle");
    const CommonLogic::BodyId marrow = Find(valen, "Marrow");
    const SimTime leaves = SimTime::Start() + SimDuration::Days(13);
    const auto preview = [&](EndCondition _end, SimTime _returnBy, std::int32_t _points = 3)
    {
      return CommonLogic::PreviewStrike(valen, cradle, marrow, cradle, _points, {CommonLogic::MILLI_G_PER_G, std::nullopt}, _end, _returnBy,
                                        leaves);
    };

    const std::optional<CommonLogic::StrikePreview> stay = preview(EndCondition::Stay, SimTime{});
    const std::optional<CommonLogic::StrikePreview> after = preview(EndCondition::ReturnAfterEngagement, SimTime{});
    const std::optional<CommonLogic::StrikePreview> byDate = preview(EndCondition::ReturnByDate, leaves + SimDuration::Days(30));
    const std::optional<CommonLogic::StrikePreview> late = preview(EndCondition::ReturnByDate, leaves);
    if (!stay.has_value() || !after.has_value() || !byDate.has_value() || !late.has_value())
    {
      Assert::Fail(L"A strike from Cradle to Marrow could not be previewed.");
      return;
    }
    Assert::IsTrue(stay->leaves == leaves && stay->leaves < stay->turnsRound && stay->turnsRound < stay->arrives &&
                   stay->arrives < stay->wordDue);
    Assert::IsFalse(stay->home.has_value());

    const std::optional<CommonLogic::Flight> out = CommonLogic::PlanFlight(valen, cradle, marrow, leaves, {CommonLogic::MILLI_G_PER_G, {}});
    if (!out.has_value())
    {
      Assert::Fail(L"The flight could not be planned.");
      return;
    }
    Assert::IsTrue(stay->arrives == out->arrival && stay->turnsRound == CommonLogic::TurnsRoundAt(*out));
    Assert::AreEqual(CommonLogic::PropellantChargeTenths(*out, 3), stay->propellantTenths);
    Assert::AreEqual(2 * stay->propellantTenths, after->propellantTenths);
    Assert::AreEqual(2 * stay->propellantTenths, byDate->propellantTenths);

    // Straight home after the fight; by its date, as late as is still home by it; too late a date, at once.
    const std::optional<CommonLogic::Flight> back =
      CommonLogic::PlanFlight(valen, marrow, cradle, out->arrival, {CommonLogic::MILLI_G_PER_G, {}});
    Assert::IsTrue(back.has_value() && after->home == back->arrival);
    Assert::IsTrue(byDate->home.has_value() && *byDate->home <= leaves + SimDuration::Days(30) &&
                   *byDate->home > leaves + SimDuration::Days(30) - SimDuration::Seconds(1));
    Assert::IsTrue(late->home == after->home);

    // Nothing for a strike of no strength, at a thrust that is no choice, or at where it is.
    Assert::IsFalse(preview(EndCondition::Stay, SimTime{}, 0).has_value());
    Assert::IsFalse(
      CommonLogic::PreviewStrike(valen, cradle, marrow, cradle, 3, {700, std::nullopt}, EndCondition::Stay, SimTime{}, leaves).has_value());
    Assert::IsFalse(CommonLogic::PreviewStrike(valen, cradle, cradle, cradle, 3, {CommonLogic::MILLI_G_PER_G, std::nullopt},
                                               EndCondition::Stay, SimTime{}, leaves)
                      .has_value());
  }
};

} // namespace CommonLogicTests
