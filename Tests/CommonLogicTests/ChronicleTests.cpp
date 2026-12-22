#include "pch.h"

#include "Chronicle.h"
#include "Ids.h"
#include "Message.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResearchReport.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Situation.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::ChronicleEntry;
using CommonLogic::ChronicleFall;
using CommonLogic::ChronicleKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr BodyId HOME{3};
constexpr BodyId FAR_BODY{7};
constexpr SimDuration LIGHT = SimDuration::Minutes(5);

/// Hours into the run.
[[nodiscard]] SimTime At(std::int64_t _hours)
{
  return SimTime::Start() + SimDuration::Hours(_hours);
}

/// _payload reaches _view at _received, as a message does.
template <typename T> void Hear(CommonLogic::PlaceView& _view, const T& _payload, SimTime _received)
{
  CommonLogic::Message message;
  message.payload = _payload;
  _view.Receive(message, _received);
}

[[nodiscard]] CommonLogic::PlaceView Keeping()
{
  CommonLogic::PlaceView view;
  Assert::IsTrue(view.KeepChronicle() && !view.KeepChronicle(), L"Once");
  return view;
}

/// What _view's chronicle holds.
[[nodiscard]] std::vector<ChronicleEntry> EntriesOf(const CommonLogic::PlaceView& _view)
{
  const CommonLogic::Chronicle* const chronicle = _view.Chronicled();
  if (chronicle == nullptr)
  {
    return {};
  }
  const std::span<const ChronicleEntry> entries = chronicle->Entries();
  return {entries.begin(), entries.end()};
}

void AssertHolds(const std::vector<ChronicleEntry>& _expected, const CommonLogic::PlaceView& _view)
{
  const std::vector<ChronicleEntry> held = EntriesOf(_view);
  Assert::AreEqual(_expected.size(), held.size());
  Assert::IsTrue(_expected == held);
}

[[nodiscard]] CommonLogic::OutpostReport Outpost(std::uint32_t _outpost, BodyId _body, SimTime _asOf)
{
  CommonLogic::OutpostReport report;
  report.outpost = _outpost;
  report.body = _body;
  report.asOf = _asOf;
  return report;
}

[[nodiscard]] std::vector<std::byte> BytesOf(CommonLogic::Chronicle _chronicle)
{
  auto written = NeuronCore::SaveArchive::ForWriting();
  _chronicle.Serialize(written);
  return written.Bytes();
}

/// Whether _bytes read as a chronicle, whole.
[[nodiscard]] bool Reads(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  CommonLogic::Chronicle read;
  read.Serialize(reader);
  return reader.IsGood() && reader.AtEnd();
}

} // namespace

TEST_CLASS(ChronicleTests)
{
public:
  TEST_METHOD(AViewWithoutOneKeepsNothing)
  {
    CommonLogic::PlaceView view;
    Hear(view, CommonLogic::SurveyReport{FAR_BODY, At(1)}, At(2));
    Assert::IsTrue(view.Chronicled() == nullptr);
  }

  // Each level finished and each ship built, once, and nothing for what stood when the run began.
  TEST_METHOD(ItKeepsWhatAnOutpostFinished)
  {
    CommonLogic::PlaceView view = Keeping();
    CommonLogic::OutpostReport report = Outpost(0, HOME, At(0));
    const auto mine = static_cast<std::size_t>(CommonLogic::ModuleKind::Mine);
    report.state.levels[mine] = 1;
    Hear(view, report, At(0));
    AssertHolds({}, view);

    report.asOf = At(3);
    report.state.levels[mine] = 2;
    Hear(view, report, At(3));
    report.asOf = At(4);
    report.fleet = {{8, CommonLogic::ShipKind::Survey, CommonLogic::ShipStatus::Docked, HOME, HOME},
                    {9, CommonLogic::ShipKind::Trader, CommonLogic::ShipStatus::Docked, HOME, HOME}};
    Hear(view, report, At(4));
    report.asOf = At(5);
    Hear(view, report, At(5));
    const std::vector<ChronicleEntry> expected = {
      {ChronicleKind::Built, static_cast<std::uint8_t>(CommonLogic::ModuleKind::Mine), 2, HOME, At(3), At(3)},
      {ChronicleKind::ShipBuilt, static_cast<std::uint8_t>(CommonLogic::ShipKind::Survey), 0, HOME, At(4), At(4)}};
    AssertHolds(expected, view);

    // A second outpost was founded; a ship that takes a berth there was not built there.
    CommonLogic::OutpostReport second = Outpost(1, FAR_BODY, At(6));
    Hear(view, second, At(6) + LIGHT);
    second.asOf = At(7);
    second.fleet = {report.fleet.front()};
    Hear(view, second, At(7) + LIGHT);
    Assert::AreEqual(std::size_t{3}, EntriesOf(view).size());
    Assert::IsTrue(EntriesOf(view).back() == ChronicleEntry{ChronicleKind::Founded, 0, 0, FAR_BODY, At(6), At(6) + LIGHT});
  }

  TEST_METHOD(ItKeepsResearchOnceAtTheLab)
  {
    CommonLogic::PlaceView view = Keeping();
    Hear(view, Outpost(0, HOME, At(0)), At(0));
    CommonLogic::ResearchReport report;
    report.asOf = At(1);
    Hear(view, report, At(1));
    report.researched[2] = true;
    report.asOf = At(9);
    Hear(view, report, At(9));
    report.asOf = At(10);
    Hear(view, report, At(10));
    AssertHolds({{ChronicleKind::Researched, 2, 0, HOME, At(9), At(9)}}, view);
  }

  // The first word of a body, of a source of raids and of a record is what is kept.
  TEST_METHOD(ItKeepsTheFirstWordOfAFinding)
  {
    CommonLogic::PlaceView view = Keeping();
    Hear(view, CommonLogic::SurveyReport{FAR_BODY, At(1)}, At(1) + LIGHT);
    Hear(view, CommonLogic::SurveyReport{FAR_BODY, At(5)}, At(5) + LIGHT);
    CommonLogic::RaidSourceReport source;
    source.body = FAR_BODY;
    source.lit = At(6);
    Hear(view, source, At(6) + LIGHT);
    source.lit = At(8);
    Hear(view, source, At(8) + LIGHT);
    Hear(view, CommonLogic::DiscoveryReport{CommonLogic::DiscoveryRecord::Signal, FAR_BODY, At(9)}, At(9) + LIGHT);
    const auto signal = static_cast<std::uint8_t>(CommonLogic::DiscoveryRecord::Signal);
    AssertHolds({{ChronicleKind::Surveyed, 0, 0, FAR_BODY, At(1), At(1) + LIGHT},
                 {ChronicleKind::Traced, 0, 0, FAR_BODY, At(6), At(6) + LIGHT},
                 {ChronicleKind::Found, signal, 0, FAR_BODY, At(9), At(9) + LIGHT}},
                view);
  }

  // A siege opens and ends; one that ends as its settlement falls is told by the fall alone, whichever
  // word comes first.
  TEST_METHOD(ItKeepsASiegeAndHowItEnded)
  {
    for (const bool fallsFirst : {false, true})
    {
      CommonLogic::PlaceView view = Keeping();
      CommonLogic::SituationReport siege;
      siege.situation.about = {CommonLogic::SituationKind::SettlementUnderAssault, HOME.index};
      siege.situation.opened = At(1);
      Hear(view, siege, At(1));
      Hear(view, siege, At(2));
      siege.situation.ended = At(8);
      siege.situation.endedBecause = CommonLogic::SituationEnd::Resolved;
      CommonLogic::LastTransmission last;
      last.settlement = HOME;
      last.fell = At(8);
      last.plundered = true;
      if (fallsFirst)
      {
        Hear(view, last, At(8));
      }
      Hear(view, siege, At(8));
      const ChronicleEntry besieged{ChronicleKind::Besieged, 0, 0, HOME, At(1), At(1)};
      if (!fallsFirst)
      {
        AssertHolds({besieged, {ChronicleKind::SiegeEnded, 0, 0, HOME, At(8), At(8)}}, view);
        Hear(view, last, At(8));
      }
      AssertHolds({besieged, {ChronicleKind::Fell, static_cast<std::uint8_t>(ChronicleFall::Sacked), 0, HOME, At(8), At(8)}}, view);
    }
  }

  // An inbound contact is kept once it is there; one that turned away is not.
  TEST_METHOD(ItKeepsRaidersThatArrived)
  {
    for (const CommonLogic::SituationEnd how : {CommonLogic::SituationEnd::Arrived, CommonLogic::SituationEnd::TurnedAway})
    {
      CommonLogic::PlaceView view = Keeping();
      CommonLogic::SituationReport inbound;
      inbound.situation.about = {CommonLogic::SituationKind::UnknownContactInbound, HOME.index};
      inbound.situation.contact = CommonLogic::ForceId{4};
      inbound.situation.opened = At(1);
      Hear(view, inbound, At(1));
      AssertHolds({}, view);
      inbound.situation.ended = At(5);
      inbound.situation.endedBecause = how;
      Hear(view, inbound, At(5));
      Assert::AreEqual(how == CommonLogic::SituationEnd::Arrived ? std::size_t{1} : std::size_t{0}, EntriesOf(view).size());
    }
  }

  TEST_METHOD(ItKeepsAStrikesFightAndSilence)
  {
    CommonLogic::Chronicle chronicle;
    CommonLogic::OperationReport report;
    report.moment = CommonLogic::OperationMoment::Acts;
    report.at = At(3);
    report.body = FAR_BODY;
    chronicle.Hear(report, At(3) + LIGHT);
    Assert::IsTrue(chronicle.Entries().empty(), L"Nobody was met");
    CommonLogic::BattleReport battle;
    battle.ownPoints = 4;
    battle.ownLeft = 2;
    battle.fought = true;
    battle.held = true;
    report.battle = battle;
    chronicle.Hear(report, At(3) + LIGHT);
    report.battle.reset();
    report.lost = true;
    chronicle.Hear(report, At(4));
    const std::vector<ChronicleEntry> expected = {
      {ChronicleKind::Fought, CommonLogic::FOUGHT_BATTLE | CommonLogic::FOUGHT_HELD, 2, FAR_BODY, At(3), At(3) + LIGHT},
      {ChronicleKind::Fought, CommonLogic::FOUGHT_LOST, 0, FAR_BODY, At(3), At(4)}};
    Assert::IsTrue(expected == std::vector<ChronicleEntry>(chronicle.Entries().begin(), chronicle.Entries().end()));
  }

  // D427: a settlement's report says how the last fight there went; the view keeps it until it hears of another, and the
  // chronicle hears each fight once.
  TEST_METHOD(ItKeepsASettlementsFight)
  {
    CommonLogic::PlaceView view = Keeping();
    CommonLogic::SettlementReport report;
    report.settlement = HOME;
    report.fight = CommonLogic::SettlementFight{.at = At(2),
                                                .guardPoints = 2,
                                                .guardLeft = 1,
                                                .wallPoints = 1,
                                                .wallsLeft = 1,
                                                .raiderPoints = 2,
                                                .raidersLeft = 0,
                                                .fought = true,
                                                .held = true};
    Hear(view, report, At(2));
    const std::vector<ChronicleEntry> expected = {
      {ChronicleKind::Fought, CommonLogic::FOUGHT_BATTLE | CommonLogic::FOUGHT_HELD, 1, HOME, At(2), At(2)}};
    AssertHolds(expected, view);

    const std::optional<CommonLogic::SettlementFight> told = report.fight;
    report.fight.reset();
    Hear(view, report, At(5));
    const CommonLogic::SettlementReading* const kept = view.FindSettlement(HOME);
    Assert::IsTrue(kept != nullptr && kept->report.fight == told, L"Known until it tells of another");
    AssertHolds(expected, view);
  }

  // D427: a report without a fight keeps the bytes it always had, and only the flags there are read.
  TEST_METHOD(ASettlementsReportWithoutAFightKeepsItsBytes)
  {
    const auto bytesOf = [](CommonLogic::SettlementReport _report)
    {
      auto written = NeuronCore::SaveArchive::ForWriting();
      _report.Serialize(written);
      return written.Bytes();
    };
    const auto reads = [](const std::vector<std::byte>& _bytes, const CommonLogic::SettlementReport& _expected)
    {
      auto reader = NeuronCore::SaveArchive::ForReading(_bytes);
      CommonLogic::SettlementReport read;
      read.Serialize(reader);
      return reader.IsGood() && reader.AtEnd() && read.fought == _expected.fought && read.fight == _expected.fight;
    };
    CommonLogic::SettlementReport quiet;
    quiet.settlement = HOME;
    CommonLogic::SettlementReport fought = quiet;
    fought.fought = true;
    const std::vector<std::byte> before = bytesOf(quiet);
    std::vector<std::byte> after = bytesOf(fought);
    Assert::AreEqual(before.size(), after.size());
    std::size_t flag = after.size();
    for (std::size_t index = 0; index < after.size(); ++index)
    {
      if (before[index] != after[index])
      {
        Assert::AreEqual(after.size(), flag, L"One byte tells a fight");
        flag = index;
        Assert::IsTrue(after[index] == std::byte{1});
      }
    }
    Assert::IsTrue(reads(after, fought));

    CommonLogic::SettlementReport told = fought;
    told.fight =
      CommonLogic::SettlementFight{.at = At(2), .wallPoints = 3, .wallsLeft = 1, .raiderPoints = 2, .fought = true, .held = true};
    Assert::IsTrue(reads(bytesOf(told), told));
    Assert::AreEqual(before.size() + 34, bytesOf(told).size());
    told.fight->wallsLeft = 4;
    Assert::IsFalse(reads(bytesOf(told), told), L"A side cannot gain in a fight");
    after[flag] = std::byte{4};
    Assert::IsFalse(reads(after, fought));
  }

  // A view that starts to keep one late begins it with what it still holds the time of, in the order heard.
  TEST_METHOD(OneBegunLateHoldsWhatTheViewRemembers)
  {
    CommonLogic::PlaceView view;
    Hear(view, CommonLogic::DiscoveryReport{CommonLogic::DiscoveryRecord::Mount, HOME, At(1)}, At(1));
    Hear(view, CommonLogic::SurveyReport{FAR_BODY, At(2)}, At(2) + LIGHT);
    CommonLogic::LastTransmission last;
    last.settlement = HOME;
    last.fell = At(3);
    Hear(view, last, At(3));
    Assert::IsTrue(view.KeepChronicle());
    const std::vector<ChronicleEntry> held = EntriesOf(view);
    Assert::AreEqual(std::size_t{3}, held.size());
    Assert::IsTrue(held[0].kind == ChronicleKind::Found && held[1].kind == ChronicleKind::Surveyed && held[2].kind == ChronicleKind::Fell);
  }

  TEST_METHOD(ItsBytesAreItsCountAndTwentyOneForEachEntry)
  {
    CommonLogic::Chronicle chronicle;
    Assert::AreEqual(std::size_t{8}, BytesOf(chronicle).size());
    chronicle.Add({ChronicleKind::Built, 1, 2, HOME, At(1), At(2)});
    chronicle.Add({ChronicleKind::Fell, static_cast<std::uint8_t>(ChronicleFall::Scuttled), 0, FAR_BODY, At(2), At(3)});
    const std::vector<std::byte> bytes = BytesOf(chronicle);
    Assert::AreEqual(std::size_t{21}, CommonLogic::CHRONICLE_ENTRY_BYTES);
    Assert::AreEqual(8 + 2 * CommonLogic::CHRONICLE_ENTRY_BYTES, bytes.size());

    auto reader = NeuronCore::SaveArchive::ForReading(bytes);
    CommonLogic::Chronicle read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(BytesOf(read) == bytes);
  }

  TEST_METHOD(AnEntryThatCannotBeIsRefused)
  {
    const auto kept = [](const ChronicleEntry& _entry)
    {
      CommonLogic::Chronicle chronicle;
      chronicle.Add(_entry);
      return Reads(BytesOf(chronicle));
    };
    Assert::IsTrue(kept({ChronicleKind::Surveyed, 0, 0, HOME, At(1), At(1)}));
    Assert::IsFalse(kept({static_cast<ChronicleKind>(CommonLogic::CHRONICLE_KIND_COUNT), 0, 0, HOME, At(1), At(1)}));
    Assert::IsFalse(kept({ChronicleKind::Surveyed, 1, 0, HOME, At(1), At(1)}));
    Assert::IsFalse(kept({ChronicleKind::ShipBuilt, UINT8_MAX, 0, HOME, At(1), At(1)}));
    Assert::IsFalse(kept({ChronicleKind::Found, 0, 0, HOME, At(1), At(1)}));
    Assert::IsFalse(kept({ChronicleKind::Fell, 3, 0, HOME, At(1), At(1)}));
    Assert::IsFalse(kept({ChronicleKind::Surveyed, 0, 0, HOME, At(2), At(1)}), L"Heard before it happened");

    CommonLogic::Chronicle disordered;
    disordered.Add({ChronicleKind::Surveyed, 0, 0, HOME, At(3), At(3)});
    disordered.Add({ChronicleKind::Surveyed, 0, 0, FAR_BODY, At(1), At(1)});
    Assert::IsFalse(Reads(BytesOf(disordered)));
    disordered.Order();
    Assert::IsTrue(Reads(BytesOf(disordered)));

    std::vector<std::byte> cut = BytesOf(disordered);
    cut.pop_back();
    Assert::IsFalse(Reads(cut));
  }
};

} // namespace CommonLogicTests
