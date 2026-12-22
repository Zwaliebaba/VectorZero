#include "pch.h"

#include "Arden.h"
#include "Catalogue.h"
#include "Doctrine.h"
#include "Fight.h"
#include "GovernorRequest.h"
#include "GuardOrders.h"
#include "Message.h"
#include "OperationPlan.h"
#include "OpportunityOffer.h"
#include "Order.h"
#include "PlaceView.h"
#include "Report.h"
#include "ResearchReport.h"
#include "ResearchTree.h"
#include "SaveArchive.h"
#include "SimTime.h"
#include "Situation.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ForceId;
using CommonLogic::SensorId;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

[[nodiscard]] CommonLogic::TrackReport Report(std::uint16_t _contact, std::uint16_t _sensor, bool _inView, std::int64_t _seenMinutes)
{
  CommonLogic::TrackReport report;
  report.contact = ForceId{_contact};
  report.sensor = SensorId{_sensor};
  report.inView = _inView;
  report.lightLeft = SimTime::Start() + SimDuration::Minutes(_seenMinutes);
  report.positionMeters = {static_cast<double>(_contact) * 1e9, static_cast<double>(_seenMinutes) * 1e6};
  return report;
}

/// _value written, read back and written again: the same bytes, with nothing left over.
template <typename T> [[nodiscard]] bool SurvivesASave(T& _value)
{
  auto written = NeuronCore::SaveArchive::ForWriting();
  _value.Serialize(written);
  auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
  T loaded{};
  loaded.Serialize(reader);
  if (!reader.IsGood() || !reader.AtEnd())
  {
    return false;
  }
  auto again = NeuronCore::SaveArchive::ForWriting();
  loaded.Serialize(again);
  return written.Bytes() == again.Bytes();
}

/// A situation with every optional part filled in.
[[nodiscard]] CommonLogic::Situation FullSituation()
{
  CommonLogic::Situation situation;
  situation.id = 7;
  situation.about = {CommonLogic::SituationKind::UnknownContactInbound, 3};
  situation.contact = ForceId{12};
  situation.opened = SimTime::Start() + SimDuration::Hours(2);
  situation.actBy = SimTime::Start() + SimDuration::Hours(5);
  situation.applied = CommonLogic::Response::CoverTheApproach;
  situation.byOrder = true;
  situation.ended = SimTime::Start() + SimDuration::Hours(9);
  situation.convoy = CommonLogic::ConvoyPassage{CommonLogic::BodyId{4}, CommonLogic::BodyId{1}, SimTime::Start() + SimDuration::Hours(1)};
  situation.buyOffPriceTenths = 1'040;
  return situation;
}

/// A message from region 2 to place 0 carrying _payload.
[[nodiscard]] CommonLogic::Message MessageOf(CommonLogic::MessagePayload _payload)
{
  CommonLogic::Message message;
  message.id = 41;
  message.sender = CommonLogic::PlaceId{2};
  message.recipient = CommonLogic::PlaceId{0};
  message.emitted = SimTime::Start() + SimDuration::Hours(3);
  message.emittedMeters = {1e11, -2e10};
  message.arrival = SimTime::Start() + SimDuration::Hours(8);
  message.payload = std::move(_payload);
  return message;
}

} // namespace

// MvpPlan 3.5: a view holds one track for each contact, changed only by the reports that reach it.
TEST_CLASS(PlaceViewTests)
{
public:
  TEST_METHOD(TracksAreKeptInTheOrderOfTheirContacts)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(5, 0, true, 10), now);
    view.Receive(Report(2, 0, true, 10), now);
    view.Receive(Report(9, 0, true, 10), now);

    Assert::AreEqual(std::size_t{3}, view.Tracks().size());
    Assert::IsTrue(view.Tracks()[0].contact == ForceId{2});
    Assert::IsTrue(view.Tracks()[2].contact == ForceId{9});
    Assert::IsTrue(view.Find(ForceId{5}) != nullptr);
    Assert::IsTrue(view.Find(ForceId{4}) == nullptr);
  }

  // A report that took a longer path can arrive after a later one from the same sensor.
  TEST_METHOD(AnOlderReportDoesNotReplaceANewerOne)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(1, 0, false, 30), now);
    view.Receive(Report(1, 0, true, 20), now + SimDuration::Minutes(1));

    const CommonLogic::Track* track = view.Find(ForceId{1});
    Assert::IsTrue(track != nullptr && track->readings.size() == 1);
    Assert::IsFalse(track->Current().report.inView);
    Assert::IsTrue(track->Current().received == now);
  }

  // One sensor losing a contact another still sees does not lose the track.
  TEST_METHOD(ASensorThatStillSeesAContactHoldsIt)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(1, 3, true, 10), now);  // seen once, when it came into view, and still seen
    view.Receive(Report(1, 1, false, 40), now); // lost by another sensor later

    const CommonLogic::Track* track = view.Find(ForceId{1});
    Assert::IsTrue(track != nullptr && track->readings.size() == 2);
    Assert::IsTrue(track->readings[0].report.sensor == SensorId{1});
    Assert::IsTrue(track->Current().report.inView);
    Assert::IsTrue(track->Current().report.sensor == SensorId{3});

    view.Receive(Report(1, 3, false, 50), now + SimDuration::Minutes(10));
    Assert::IsTrue(view.Find(ForceId{1})->Current().report.sensor == SensorId{3});
    Assert::IsFalse(view.Find(ForceId{1})->Current().report.inView);
  }

  TEST_METHOD(AViewSurvivesASave)
  {
    CommonLogic::PlaceView view;
    view.SetCover({{CommonLogic::BodyId{0}, {1.0, 2.0, 3.0}}, {CommonLogic::BodyId{7}, {0.0, 0.0, 4.0}}});
    const SimTime now = SimTime::Start() + SimDuration::Hours(1);
    view.Receive(Report(4, 0, true, 10), now);
    view.Receive(Report(4, 2, false, 12), now);
    view.Receive(Report(6, 1, true, 11), now);

    auto written = NeuronCore::SaveArchive::ForWriting();
    view.Serialize(written);
    auto reader = NeuronCore::SaveArchive::ForReading(written.Bytes());
    CommonLogic::PlaceView loaded;
    loaded.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());

    auto again = NeuronCore::SaveArchive::ForWriting();
    loaded.Serialize(again);
    Assert::IsTrue(written.Bytes() == again.Bytes());
    Assert::AreEqual(std::size_t{2}, loaded.Cover().size());
    Assert::AreEqual(std::size_t{2}, loaded.Find(ForceId{4})->readings.size());
  }

  // A-15: why a situation ended is kept in the byte that said whether it had, as one more than its
  // reason. Each reason survives a save; the byte a save from before the reason was kept holds, 1,
  // reads as ended for a reason not recorded and writes back the same; a byte past the last reason
  // is refused.
  TEST_METHOD(WhyASituationEndedSurvivesASave)
  {
    const auto bytesOf = [](CommonLogic::Situation _situation)
    {
      auto written = NeuronCore::SaveArchive::ForWriting();
      _situation.Serialize(written);
      return written.Bytes();
    };
    const auto read = [](const std::vector<std::byte>& _bytes, CommonLogic::Situation& _situation)
    {
      auto reader = NeuronCore::SaveArchive::ForReading(_bytes);
      _situation.Serialize(reader);
      return reader.IsGood() && reader.AtEnd();
    };

    CommonLogic::Situation situation;
    situation.id = 3;
    situation.about = {CommonLogic::SituationKind::UnknownContactInbound, 2};
    situation.contact = ForceId{1};
    situation.opened = SimTime::Start() + SimDuration::Hours(2);
    situation.applied = CommonLogic::Response::StandTo;
    situation.byOrder = true;
    situation.ended = SimTime::Start() + SimDuration::Hours(50);
    for (std::uint8_t because = 0; because < CommonLogic::SITUATION_END_COUNT; ++because)
    {
      situation.endedBecause = static_cast<CommonLogic::SituationEnd>(because);
      const std::vector<std::byte> bytes = bytesOf(situation);
      CommonLogic::Situation loaded;
      Assert::IsTrue(read(bytes, loaded));
      Assert::IsTrue(loaded.ended == situation.ended && loaded.endedBecause == situation.endedBecause);
      Assert::IsTrue(bytesOf(loaded) == bytes);
    }

    // The two encodings differ in one byte, which is where the reason is kept.
    situation.endedBecause = CommonLogic::SituationEnd::Unrecorded;
    const std::vector<std::byte> unrecorded = bytesOf(situation);
    situation.endedBecause = CommonLogic::SituationEnd::Arrived;
    const std::vector<std::byte> arrived = bytesOf(situation);
    Assert::AreEqual(unrecorded.size(), arrived.size());
    std::vector<std::size_t> differ;
    for (std::size_t index = 0; index < arrived.size(); ++index)
    {
      if (unrecorded[index] != arrived[index])
      {
        differ.push_back(index);
      }
    }
    Assert::AreEqual(std::size_t{1}, differ.size());
    Assert::IsTrue(unrecorded[differ.front()] == std::byte{1} && arrived[differ.front()] == std::byte{2});

    std::vector<std::byte> beyond = arrived;
    beyond[differ.front()] = std::byte{CommonLogic::SITUATION_END_COUNT + 1};
    CommonLogic::Situation refused;
    Assert::IsFalse(read(beyond, refused));

    // An open situation keeps 0 there, as it always did.
    situation.ended.reset();
    situation.endedBecause = CommonLogic::SituationEnd::Unrecorded;
    const std::vector<std::byte> open = bytesOf(situation);
    Assert::AreEqual(arrived.size() - sizeof(std::int64_t), open.size());
    Assert::IsTrue(open[differ.front()] == std::byte{0});
  }

  // Stage 4's records, each written, read and written again to the same bytes: a doctrine with a
  // standing answer, a situation, an order with its premise, and each new message.
  TEST_METHOD(StageFoursRecordsSurviveASave)
  {
    CommonLogic::Doctrine doctrine;
    doctrine.Stand(CommonLogic::Response::Shadow);
    doctrine.Stand(CommonLogic::Response::BuyThemOff);
    Assert::IsTrue(SurvivesASave(doctrine));

    CommonLogic::Situation situation = FullSituation();
    Assert::IsTrue(SurvivesASave(situation));

    // A buy-off price under nothing is damage (universe format 11).
    situation.buyOffPriceTenths = -10;
    Assert::IsFalse(SurvivesASave(situation));
    situation.buyOffPriceTenths = 1'040;

    CommonLogic::Order order;
    order.id = 9;
    order.kind = CommonLogic::OrderKind::Answer;
    order.seat = CommonLogic::SeatId{0};
    order.recipient = CommonLogic::PlaceId{2};
    order.sent = SimTime::Start() + SimDuration::Hours(1);
    order.response = CommonLogic::Response::TurnBack;
    order.odds = CommonLogic::AcceptedOdds::TwoToOne;
    order.premise = {CommonLogic::SituationKind::ConvoyThreatened, 1};
    CommonLogic::Message ordered = MessageOf(order);
    Assert::IsTrue(SurvivesASave(ordered));

    CommonLogic::Message reported = MessageOf(CommonLogic::SituationReport{CommonLogic::PlaceId{2}, FullSituation()});
    Assert::IsTrue(SurvivesASave(reported));

    CommonLogic::Message identified = MessageOf(CommonLogic::Identification{ForceId{12}, CommonLogic::EmpireId{1}, 4, SimTime::Start()});
    Assert::IsTrue(SurvivesASave(identified));

    CommonLogic::Summary summary;
    summary.asOf = SimTime::Start() + SimDuration::Days(1);
    summary.tracks = {Report(4, 0, true, 10), Report(6, 1, false, 11)};
    summary.pools = {{4, 300, -60}, {5, 1'000, 20}};
    CommonLogic::Message summarized = MessageOf(summary);
    Assert::IsTrue(SurvivesASave(summarized));
  }

  // A view that has heard a situation, an identification and a summary keeps them through a save.
  TEST_METHOD(AViewOfSituationsAndStoresSurvivesASave)
  {
    CommonLogic::PlaceView view;
    const SimTime now = SimTime::Start() + SimDuration::Days(1);
    CommonLogic::Summary summary;
    summary.asOf = now - SimDuration::Hours(5);
    summary.tracks = {Report(4, 0, true, 10)};
    summary.pools = {{4, 300, -60}, {5, 1'000, 20}};
    view.Receive(MessageOf(summary), now);
    view.Receive(MessageOf(CommonLogic::SituationReport{CommonLogic::PlaceId{2}, FullSituation()}), now);
    view.Receive(MessageOf(CommonLogic::Identification{ForceId{4}, CommonLogic::EmpireId{1}, 4, SimTime::Start()}), now);
    Assert::AreEqual(std::size_t{2}, view.Pools().size());
    Assert::AreEqual(std::size_t{1}, view.Situations().size());
    Assert::IsTrue(view.Find(ForceId{4}) != nullptr && view.FindIdentification(ForceId{4}) != nullptr);
    Assert::IsTrue(SurvivesASave(view));
  }

  // D40: each word of an operation fills its mark as it arrives, and a mark whose word has not come
  // by its time is overdue, with the last word heard of the order.
  TEST_METHOD(AnOperationsMarkPastItsTimeIsOverdue)
  {
    using CommonLogic::OperationMoment;
    const SimTime sent = SimTime::Start() + SimDuration::Hours(1);
    const auto at = [&](std::int64_t _minutes) { return sent + SimDuration::Minutes(_minutes); };
    CommonLogic::Order order;
    order.id = 3;
    order.kind = CommonLogic::OrderKind::Operation;
    order.sent = sent;
    order.operation.aim = CommonLogic::Aim::Strike;
    order.operation.target = CommonLogic::BodyId{5};
    order.operation.odds = CommonLogic::AcceptedOdds::Any;

    CommonLogic::PlaceView view;
    view.Record(order, CommonLogic::OrderMoments{at(10), at(20), at(10), at(20), false, std::nullopt},
                {{OperationMoment::Leaves, at(10), at(20), std::nullopt, false},
                 {OperationMoment::TurnsRound, at(70), at(80), std::nullopt, false},
                 {OperationMoment::Arrives, at(130), at(140), std::nullopt, false},
                 {OperationMoment::Acts, at(130), at(140), std::nullopt, false}});
    const auto record = [&] { return *view.FindOrder(3); };
    Assert::IsTrue(record().NextExpected()->moment == OperationMoment::Leaves);

    const auto report = [&](OperationMoment _moment, std::int64_t _atMinutes, bool _failed)
    {
      CommonLogic::OperationReport word;
      word.order = 3;
      word.moment = _moment;
      word.at = at(_atMinutes);
      word.body = CommonLogic::BodyId{5};
      word.failed = _failed;
      return MessageOf(word);
    };
    view.Receive(report(OperationMoment::Leaves, 10, false), at(20));
    view.Receive(report(OperationMoment::TurnsRound, 70, false), at(80));
    Assert::IsTrue(record().expected[1].heard == at(80));
    Assert::IsTrue(record().NextExpected()->moment == OperationMoment::Arrives);

    // Not at its time, but just after it, and nothing heard since the turn.
    Assert::IsFalse(record().OverdueAt(at(140)).has_value());
    const std::optional<CommonLogic::Overdue> overdue = record().OverdueAt(at(140) + SimDuration::Milliseconds(1));
    Assert::IsTrue(overdue.has_value() && overdue->moment == OperationMoment::Arrives && overdue->due == at(140));
    Assert::IsTrue(overdue.has_value() && overdue->noWordSince == at(80));

    // A late word fills it; word that the act failed leaves nothing open and nothing overdue; and an
    // unexpected return is added in its place.
    view.Receive(report(OperationMoment::Arrives, 150, false), at(160));
    Assert::IsTrue(record().OverdueAt(at(200)).value_or(CommonLogic::Overdue{}).moment == OperationMoment::Acts);
    view.Receive(report(OperationMoment::Acts, 150, true), at(160));
    view.Receive(report(OperationMoment::Returns, 300, false), at(310));
    Assert::AreEqual(std::size_t{5}, record().expected.size());
    Assert::IsTrue(record().expected[3].failed && record().expected[4].moment == OperationMoment::Returns);
    Assert::IsTrue(record().NextExpected() == nullptr && !record().OverdueAt(at(1'000)).has_value());
    Assert::IsTrue(record().LastWord() == at(310));

    CommonLogic::Message reported = report(OperationMoment::Acts, 150, true);
    std::get<CommonLogic::OperationReport>(reported.payload).seen = {{ForceId{12}, CommonLogic::EmpireId{1}, 4, at(150)}};
    Assert::IsTrue(SurvivesASave(reported));
    Assert::IsTrue(SurvivesASave(view));
  }

  // ADR-033: of an opportunity's reports, the view keeps the one that says the most, whatever order
  // they arrive in: offered, then answered or expired, then carried out, then traded (D140). A report
  // that says less, arriving after, changes nothing.
  TEST_METHOD(AViewKeepsTheOpportunityReportThatSaysTheMost)
  {
    using CommonLogic::OpportunityState;
    CommonLogic::OpportunityReport open;
    open.opportunity = 4;
    open.region = CommonLogic::PlaceId{1};
    open.offer.kind = CommonLogic::OpportunityKind::TraderOffersPropellant;
    open.offer.state = OpportunityState::Open;
    open.offer.offered = SimTime::Start() + SimDuration::Hours(2);
    open.offer.expires = open.offer.offered + SimDuration::Hours(14);
    CommonLogic::OpportunityReport taking = open;
    taking.offer.state = OpportunityState::Taking;
    taking.offer.answered = SimTime::Start() + SimDuration::Hours(3);
    CommonLogic::OpportunityReport taken = taking;
    taken.offer.state = OpportunityState::Taken;
    taken.offer.trader = 0;
    CommonLogic::OpportunityReport traded = taken;
    traded.trade = CommonLogic::TradeOutcome{SimTime::Start() + SimDuration::Hours(7), true, 0, 40, 60, 0};

    // Every order of arrival ends on the trade; any prefix of the story ends on the most it says.
    const std::vector<CommonLogic::OpportunityReport> story = {open, taking, taken, traded};
    std::vector<std::size_t> order = {0, 1, 2, 3};
    do
    {
      CommonLogic::PlaceView view;
      SimTime received = SimTime::Start() + SimDuration::Hours(8);
      std::size_t most = 0;
      for (const std::size_t index : order)
      {
        CommonLogic::Message message;
        message.payload = story[index];
        view.Receive(message, received);
        received = received + SimDuration::Minutes(1);
        most = std::max(most, index);
        const CommonLogic::OpportunityReading* reading = view.FindOpportunity(4);
        Assert::IsTrue(reading != nullptr && reading->report == story[most]);
      }
      Assert::AreEqual(std::size_t{1}, view.Opportunities().size());
    } while (std::ranges::next_permutation(order).found);

    // Declined and expired say as much as taking: neither gives way to an open report heard late.
    CommonLogic::PlaceView view;
    CommonLogic::OpportunityReport declined = open;
    declined.opportunity = 2;
    declined.offer.state = OpportunityState::Declined;
    CommonLogic::OpportunityReport stillOpen = open;
    stillOpen.opportunity = 2;
    CommonLogic::OpportunityReport expired = open;
    expired.opportunity = 6;
    expired.offer.state = OpportunityState::Expired;
    CommonLogic::OpportunityReport openSix = open;
    openSix.opportunity = 6;
    for (const CommonLogic::OpportunityReport& report : {declined, stillOpen, expired, openSix, traded})
    {
      CommonLogic::Message message;
      message.payload = report;
      view.Receive(message, SimTime::Start() + SimDuration::Hours(9));
    }
    Assert::AreEqual(std::size_t{3}, view.Opportunities().size());
    Assert::AreEqual(std::uint32_t{2}, view.Opportunities()[0].report.opportunity);
    Assert::IsTrue(view.FindOpportunity(2)->report.offer.state == OpportunityState::Declined);
    Assert::IsTrue(view.FindOpportunity(6)->report.offer.state == OpportunityState::Expired);
    Assert::IsTrue(view.FindOpportunity(5) == nullptr);

    // Saved and read back, the view holds the same; a message carries the report as its own kind.
    Assert::IsTrue(SurvivesASave(view));
    auto writer = NeuronCore::SaveArchive::ForWriting();
    view.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::PlaceView loaded;
    loaded.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(loaded.FindOpportunity(4) != nullptr && loaded.FindOpportunity(4)->report == traded);
    CommonLogic::Message message;
    message.payload = traded;
    Assert::IsTrue(message.Kind() == CommonLogic::MessageKind::OpportunityReport);
  }

  // Guard orders (D433, ADR-006) take the places of a pool and a ship, so an order is as long as it was,
  // and numbers no sheet offers are refused.
  TEST_METHOD(GuardOrdersTakePlacesThatWereThere)
  {
    CommonLogic::Order plain;
    plain.kind = CommonLogic::OrderKind::TakeOpportunity;
    auto plainWriter = NeuronCore::SaveArchive::ForWriting();
    plain.Serialize(plainWriter);
    for (const CommonLogic::GuardOrders guards : {CommonLogic::GuardOrders{}, CommonLogic::GuardOrders{0, 1},
                                                  CommonLogic::GuardOrders{CommonLogic::RELIEF_MOST_KEPT, CommonLogic::ESCORT_MOST_GUARDS}})
    {
      CommonLogic::Order order;
      order.kind = CommonLogic::OrderKind::SetGuardOrders;
      order.guards = guards;
      auto writer = NeuronCore::SaveArchive::ForWriting();
      order.Serialize(writer);
      Assert::IsTrue(writer.IsGood());
      Assert::AreEqual(plainWriter.Bytes().size(), writer.Bytes().size());
      auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
      CommonLogic::Order restored;
      restored.Serialize(reader);
      Assert::IsTrue(reader.IsGood() && reader.AtEnd() && restored.guards == guards && restored.pool == 0);
    }
    CommonLogic::Order past;
    past.kind = CommonLogic::OrderKind::SetGuardOrders;
    past.guards.escorts = CommonLogic::ESCORT_MOST_GUARDS + 1;
    auto refused = NeuronCore::SaveArchive::ForWriting();
    past.Serialize(refused);
    Assert::IsFalse(refused.IsGood());

    // A request home relieved is told with the guards sent; one that says it sent none is refused.
    CommonLogic::RequestReport report;
    report.about.kind = CommonLogic::RequestKind::Reinforcements;
    report.about.state = CommonLogic::RequestState::Closed;
    report.about.answer = CommonLogic::RequestAnswer::Relieved;
    report.about.raidPoints = 2;
    report.relief = 2;
    auto told = NeuronCore::SaveArchive::ForWriting();
    report.Serialize(told);
    Assert::IsTrue(told.IsGood());
    auto toldReader = NeuronCore::SaveArchive::ForReading(told.Bytes());
    CommonLogic::RequestReport heard;
    heard.Serialize(toldReader);
    Assert::IsTrue(toldReader.IsGood() && toldReader.AtEnd() && heard == report);
    report.relief = 0;
    auto none = NeuronCore::SaveArchive::ForWriting();
    report.Serialize(none);
    Assert::IsFalse(none.IsGood());
  }

  // Research orders (ADR-031, ADR-006): a research order's item takes the opportunity's place, and a
  // refused start the build refusal's byte, so the bytes of every earlier order and refusal are as
  // they were.
  TEST_METHOD(AResearchOrderAndItsRefusalTakePlacesThatWereThere)
  {
    CommonLogic::Order build;
    build.kind = CommonLogic::OrderKind::TakeOpportunity;
    build.opportunity = 7;
    CommonLogic::Order start = build;
    start.kind = CommonLogic::OrderKind::StartResearch;
    start.opportunity = 0;
    start.research = CommonLogic::ResearchItem::DugInDefenses;
    auto buildWriter = NeuronCore::SaveArchive::ForWriting();
    build.Serialize(buildWriter);
    auto startWriter = NeuronCore::SaveArchive::ForWriting();
    start.Serialize(startWriter);
    Assert::AreEqual(buildWriter.Bytes().size(), startWriter.Bytes().size());
    auto reader = NeuronCore::SaveArchive::ForReading(startWriter.Bytes());
    CommonLogic::Order restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored.kind == CommonLogic::OrderKind::StartResearch && restored.research == CommonLogic::ResearchItem::DugInDefenses);
    Assert::AreEqual(std::uint32_t{0}, restored.opportunity);
    // An item that is not one is refused.
    std::vector<std::byte> notAnItem = startWriter.Bytes();
    notAnItem[notAnItem.size() - 4] = std::byte{CommonLogic::RESEARCH_ITEM_COUNT};
    auto refused = NeuronCore::SaveArchive::ForReading(notAnItem);
    CommonLogic::Order bad;
    bad.Serialize(refused);
    Assert::IsFalse(refused.IsGood());

    // A build's refusal reads as before, and a research refusal beside it in the same two bytes.
    CommonLogic::OrderResult built{3, true, CommonLogic::BuildRefusal::GoodsShort};
    CommonLogic::OrderResult researched{4, true};
    researched.researchRefusal = CommonLogic::ResearchRefusal::QueueFull;
    auto builtWriter = NeuronCore::SaveArchive::ForWriting();
    built.Serialize(builtWriter);
    auto researchedWriter = NeuronCore::SaveArchive::ForWriting();
    researched.Serialize(researchedWriter);
    Assert::AreEqual(builtWriter.Bytes().size(), researchedWriter.Bytes().size());
    // After the order and the lapse: the presence byte, then the reason.
    Assert::IsTrue(researchedWriter.Bytes()[8 + 1 + 1] ==
                   std::byte{static_cast<std::uint8_t>(CommonLogic::RESEARCH_REFUSAL_BASE +
                                                       static_cast<std::uint8_t>(CommonLogic::ResearchRefusal::QueueFull))});
    for (const auto& [writer, expected] : {std::pair{&builtWriter, built}, std::pair{&researchedWriter, researched}})
    {
      auto resultReader = NeuronCore::SaveArchive::ForReading(writer->Bytes());
      CommonLogic::OrderResult back;
      back.Serialize(resultReader);
      Assert::IsTrue(resultReader.IsGood() && resultReader.AtEnd());
      Assert::IsTrue(back.refusal == expected.refusal && back.researchRefusal == expected.researchRefusal);
    }
    // One past GoodsShort in the research range is refused.
    std::vector<std::byte> pastLast = researchedWriter.Bytes();
    pastLast[8 + 1 + 1] = std::byte{static_cast<std::uint8_t>(CommonLogic::RESEARCH_REFUSAL_BASE +
                                                              static_cast<std::uint8_t>(CommonLogic::ResearchRefusal::GoodsShort) + 1)};
    auto pastReader = NeuronCore::SaveArchive::ForReading(pastLast);
    CommonLogic::OrderResult past;
    past.Serialize(pastReader);
    Assert::IsFalse(pastReader.IsGood());
  }

  // The seat's view keeps the latest research report, and saves it apart from the rest of the view,
  // so the view's own bytes are as they were (ADR-031).
  TEST_METHOD(AViewKeepsTheLatestResearchReportAndSavesItApart)
  {
    const auto minute = [](std::int64_t _minutes) { return CommonLogic::SimTime::Start() + CommonLogic::SimDuration::Minutes(_minutes); };
    CommonLogic::ResearchReport report;
    report.outpost = 2;
    report.asOf = minute(10);
    report.researched[static_cast<std::size_t>(CommonLogic::ResearchItem::SettlerShip)] = true;
    CommonLogic::QueuedResearchReport underWay;
    underWay.item = CommonLogic::ResearchItem::Freighter;
    underWay.done = minute(10) + CommonLogic::ResearchDuration(CommonLogic::ResearchItem::Freighter);
    underWay.finishes = *underWay.done;
    underWay.refund = CommonLogic::ResearchRefund(CommonLogic::ResearchItem::Freighter, true);
    report.queue.push_back(underWay);

    CommonLogic::PlaceView view;
    const auto viewBytes = [](CommonLogic::PlaceView& _view)
    {
      auto writer = NeuronCore::SaveArchive::ForWriting();
      _view.Serialize(writer);
      return writer.Bytes();
    };
    const std::vector<std::byte> before = viewBytes(view);
    Assert::IsNull(view.Research());
    CommonLogic::Message message;
    message.payload = report;
    view.Receive(message, minute(11));
    Assert::IsTrue(message.Kind() == CommonLogic::MessageKind::ResearchReport);
    Assert::IsNotNull(view.Research());
    Assert::IsTrue(viewBytes(view) == before, L"The reading is not in the view's own bytes");

    // An older report arriving later changes nothing.
    CommonLogic::ResearchReport older = report;
    older.asOf = minute(5);
    older.queue.clear();
    message.payload = older;
    view.Receive(message, minute(12));
    Assert::IsTrue(view.Research() != nullptr && view.Research()->report == report);

    // Saved apart and read back, in a message too.
    auto writer = NeuronCore::SaveArchive::ForWriting();
    view.SerializeResearch(writer);
    message.payload = report;
    message.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::PlaceView restored;
    restored.SerializeResearch(reader);
    CommonLogic::Message restoredMessage;
    restoredMessage.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::IsTrue(restored.Research() != nullptr && restored.Research()->report == report && restored.Research()->received == minute(11));
    Assert::IsTrue(restoredMessage.Kind() == CommonLogic::MessageKind::ResearchReport);

    // A queue longer than the Lab's two slots is refused.
    CommonLogic::ResearchReport crowded = report;
    crowded.queue.resize(3);
    auto crowdedWriter = NeuronCore::SaveArchive::ForWriting();
    crowded.Serialize(crowdedWriter);
    auto crowdedReader = NeuronCore::SaveArchive::ForReading(crowdedWriter.Bytes());
    CommonLogic::ResearchReport crowdedBack;
    crowdedBack.Serialize(crowdedReader);
    Assert::IsFalse(crowdedReader.IsGood());
  }

  // ADR-090: a survey's guard rides on its settled byte, so a survey without one keeps its 12 bytes, and
  // a byte this build never wrote is refused.
  TEST_METHOD(ASurveysGuardAddsNoBytesToASurveyWithoutOne)
  {
    const auto bytesOf = [](CommonLogic::SurveyReport _report)
    {
      auto writer = NeuronCore::SaveArchive::ForWriting();
      _report.Serialize(writer);
      return std::vector<std::byte>(writer.Bytes().begin(), writer.Bytes().end());
    };
    CommonLogic::SurveyReport report;
    report.settledBy = CommonLogic::EmpireId{2};
    Assert::AreEqual(std::size_t{12}, bytesOf(report).size());
    report.guardPoints = 3;
    std::vector<std::byte> guarded = bytesOf(report);
    Assert::AreEqual(std::size_t{16}, guarded.size());
    const auto read = [](const std::vector<std::byte>& _bytes)
    {
      auto reader = NeuronCore::SaveArchive::ForReading(_bytes);
      CommonLogic::SurveyReport back;
      back.Serialize(reader);
      return reader.IsGood() && reader.AtEnd() ? std::optional<CommonLogic::SurveyReport>{back} : std::nullopt;
    };
    Assert::IsTrue(read(guarded) == std::optional<CommonLogic::SurveyReport>{report});
    // A drone's and a buoy's say so on the same byte (D432), and one made by both is refused.
    for (const CommonLogic::Surveyor by : {CommonLogic::Surveyor::Drone, CommonLogic::Surveyor::Buoy})
    {
      report.by = by;
      Assert::AreEqual(guarded.size(), bytesOf(report).size());
      Assert::IsTrue(read(bytesOf(report)) == std::optional<CommonLogic::SurveyReport>{report});
    }
    for (const unsigned flags : {2U + 4U + 8U, 2U + 16U})
    {
      guarded[10] = std::byte{static_cast<std::uint8_t>(flags)};
      Assert::IsFalse(read(guarded).has_value());
    }
  }
};

} // namespace CommonLogicTests
