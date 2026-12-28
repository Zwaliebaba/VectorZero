#include "pch.h"

#include "Discovery.h"
#include "Ids.h"
#include "Message.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "Report.h"
#include "SaveArchive.h"
#include "ShipKind.h"
#include "SimTime.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::BodyId;
using CommonLogic::DiscoveryRecord;
using CommonLogic::DiscoveryReport;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

namespace
{

constexpr BodyId HOME{3};
constexpr BodyId NEAR_MOON{4};
constexpr BodyId FAR_BODY{7};

/// _report reaches _view at _received, as a message does.
void Hear(CommonLogic::PlaceView& _view, const DiscoveryReport& _report, SimTime _received)
{
  CommonLogic::Message message;
  message.payload = _report;
  _view.Receive(message, _received);
}

template <typename T> [[nodiscard]] std::vector<std::byte> BytesOf(T& _value)
{
  auto written = NeuronCore::SaveArchive::ForWriting();
  _value.Serialize(written);
  return written.Bytes();
}

/// Whether _bytes read as a T, whole.
template <typename T> [[nodiscard]] bool Reads(std::vector<std::byte> _bytes)
{
  auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
  T read;
  read.Serialize(reader);
  return reader.IsGood() && reader.AtEnd();
}

[[nodiscard]] std::vector<std::byte> With(std::vector<std::byte> _bytes, std::size_t _at, std::uint8_t _value)
{
  _bytes.at(_at) = std::byte{_value};
  return _bytes;
}

[[nodiscard]] CommonLogic::ShipReport SurveyShipAt(BodyId _body)
{
  CommonLogic::ShipReport ship;
  ship.ship = 2;
  ship.kind = CommonLogic::ShipKind::Survey;
  ship.body = _body;
  return ship;
}

} // namespace

TEST_CLASS(DiscoveryTests)
{
public:
  // The values that are saved and sent stay as they are.
  TEST_METHOD(TheSavedValuesAreAppended)
  {
    Assert::AreEqual(6, static_cast<int>(CommonLogic::ShipErrand::Inspect));
    Assert::AreEqual(14, static_cast<int>(CommonLogic::SendRefusal::NoSite));
    Assert::AreEqual(15, static_cast<int>(CommonLogic::SendRefusal::Inspected));
    Assert::AreEqual(3, static_cast<int>(CommonLogic::ShipStatus::Inspecting));
    Assert::AreEqual(17, static_cast<int>(CommonLogic::MessageKind::DiscoveryReport));
    Assert::AreEqual(18, static_cast<int>(CommonLogic::MESSAGE_KIND_COUNT));
    Assert::AreEqual(1, static_cast<int>(DiscoveryRecord::Mount));
    Assert::AreEqual(2, static_cast<int>(DiscoveryRecord::Signal));
    Assert::AreEqual(3, static_cast<int>(DiscoveryRecord::Crate));
    Assert::AreEqual(4, static_cast<int>(DiscoveryRecord::Pad));
    Assert::AreEqual(5, static_cast<int>(DiscoveryRecord::Hull));
    Assert::AreEqual(6, static_cast<int>(DiscoveryRecord::Tally));
    Assert::AreEqual(7, static_cast<int>(DiscoveryRecord::Door));
    Assert::AreEqual(8, static_cast<int>(DiscoveryRecord::Threshold));
    Assert::AreEqual(9, static_cast<int>(DiscoveryRecord::Minute));
    Assert::AreEqual(10, static_cast<int>(DiscoveryRecord::Drill));
    Assert::AreEqual(11, static_cast<int>(DiscoveryRecord::Half));
    Assert::AreEqual(12, static_cast<int>(DiscoveryRecord::Shelter));
    Assert::AreEqual(13, static_cast<int>(DiscoveryRecord::Notebook));
  }

  // The rule the client asks: the mount at home until it is heard; the crate at the body the signal named,
  // once the signal is heard and until the crate is; nothing else.
  TEST_METHOD(TheSiteToInspectFollowsWhatTheSeatHasHeard)
  {
    CommonLogic::PlaceView view;
    const SimTime at = SimTime::Start() + SimDuration::Hours(3);
    Assert::IsTrue(CommonLogic::SiteToInspect(view, HOME, HOME) == DiscoveryRecord::Mount);
    Assert::IsFalse(CommonLogic::SiteToInspect(view, NEAR_MOON, HOME).has_value());
    Assert::IsFalse(CommonLogic::SiteToInspect(view, FAR_BODY, HOME).has_value());

    Hear(view, {DiscoveryRecord::Signal, NEAR_MOON, at}, at + SimDuration::Seconds(2));
    Assert::IsTrue(CommonLogic::SiteToInspect(view, HOME, HOME) == DiscoveryRecord::Mount);
    Assert::IsTrue(CommonLogic::SiteToInspect(view, NEAR_MOON, HOME) == DiscoveryRecord::Crate);
    Assert::IsFalse(CommonLogic::SiteToInspect(view, FAR_BODY, HOME).has_value());

    Hear(view, {DiscoveryRecord::Mount, HOME, at}, at);
    Assert::IsFalse(CommonLogic::SiteToInspect(view, HOME, HOME).has_value());
    Assert::IsTrue(CommonLogic::SiteToInspect(view, NEAR_MOON, HOME) == DiscoveryRecord::Crate);

    Hear(view, {DiscoveryRecord::Crate, NEAR_MOON, at}, at + SimDuration::Seconds(2));
    Assert::IsFalse(CommonLogic::SiteToInspect(view, NEAR_MOON, HOME).has_value());
    Assert::IsFalse(CommonLogic::SiteToInspect(view, HOME, HOME).has_value());

    // The far body's pad, and the hull beside it, the same way.
    Hear(view, {DiscoveryRecord::Pad, FAR_BODY, at}, at + SimDuration::Minutes(5));
    Assert::IsTrue(CommonLogic::SiteToInspect(view, FAR_BODY, HOME) == DiscoveryRecord::Hull);
    Assert::IsFalse(CommonLogic::SiteToInspect(view, NEAR_MOON, HOME).has_value());
    Hear(view, {DiscoveryRecord::Hull, FAR_BODY, at}, at + SimDuration::Minutes(6));
    Assert::IsFalse(CommonLogic::SiteToInspect(view, FAR_BODY, HOME).has_value());

    // The tallies open nothing by themselves; the door, seen, can be looked at, once.
    constexpr CommonLogic::BodyId FARTHEST{static_cast<std::uint16_t>(FAR_BODY.index + 1)};
    Hear(view, {DiscoveryRecord::Tally, FARTHEST, at}, at + SimDuration::Hours(1));
    Assert::IsFalse(CommonLogic::SiteToInspect(view, FARTHEST, HOME).has_value());
    Hear(view, {DiscoveryRecord::Door, FARTHEST, at}, at + SimDuration::Hours(5));
    Assert::IsTrue(CommonLogic::SiteToInspect(view, FARTHEST, HOME) == DiscoveryRecord::Threshold);
    Hear(view, {DiscoveryRecord::Threshold, FARTHEST, at}, at + SimDuration::Hours(6));
    Assert::IsFalse(CommonLogic::SiteToInspect(view, FARTHEST, HOME).has_value());

    // The records of the old war found at home open nothing; the shelter, seen, can be looked into, once.
    constexpr CommonLogic::BodyId BESIDE{static_cast<std::uint16_t>(FARTHEST.index + 1)};
    for (const DiscoveryRecord record : {DiscoveryRecord::Minute, DiscoveryRecord::Drill, DiscoveryRecord::Half})
    {
      Hear(view, {record, HOME, at}, at);
      Assert::IsFalse(CommonLogic::SiteToInspect(view, HOME, HOME).has_value());
    }
    Hear(view, {DiscoveryRecord::Shelter, BESIDE, at}, at + SimDuration::Minutes(5));
    Assert::IsTrue(CommonLogic::SiteToInspect(view, BESIDE, HOME) == DiscoveryRecord::Notebook);
    Hear(view, {DiscoveryRecord::Notebook, BESIDE, at}, at + SimDuration::Minutes(6));
    Assert::IsFalse(CommonLogic::SiteToInspect(view, BESIDE, HOME).has_value());

    // The crate heard with no signal, as no run tells it, offers nothing at the near moon.
    CommonLogic::PlaceView odd;
    Hear(odd, {DiscoveryRecord::Crate, NEAR_MOON, at}, at);
    Assert::IsFalse(CommonLogic::SiteToInspect(odd, NEAR_MOON, HOME).has_value());
  }

  // A survey ship docked at the body can be sent to inspect there; no other ship, and none that is busy.
  TEST_METHOD(OnlyASurveyShipDockedThereCanInspect)
  {
    CommonLogic::ShipReport ship = SurveyShipAt(HOME);
    Assert::IsTrue(CommonLogic::CanInspectFrom(ship, HOME));
    Assert::IsFalse(CommonLogic::CanInspectFrom(ship, NEAR_MOON));
    for (const CommonLogic::ShipStatus status :
         {CommonLogic::ShipStatus::Flying, CommonLogic::ShipStatus::Founding, CommonLogic::ShipStatus::Inspecting})
    {
      ship.status = status;
      Assert::IsFalse(CommonLogic::CanInspectFrom(ship, HOME));
    }
    for (const CommonLogic::ShipKind kind :
         {CommonLogic::ShipKind::Settler, CommonLogic::ShipKind::Guard, CommonLogic::ShipKind::Freighter})
    {
      ship = SurveyShipAt(HOME);
      ship.kind = kind;
      Assert::IsFalse(CommonLogic::CanInspectFrom(ship, HOME));
    }
  }

  // The seat keeps each record as it first heard it, in the order of the records, for good.
  TEST_METHOD(TheFirstReportOfARecordIsKept)
  {
    CommonLogic::PlaceView view;
    const SimTime at = SimTime::Start() + SimDuration::Days(1);
    Hear(view, {DiscoveryRecord::Crate, NEAR_MOON, at}, at + SimDuration::Seconds(3));
    Hear(view, {DiscoveryRecord::Mount, HOME, at + SimDuration::Hours(1)}, at + SimDuration::Hours(1));
    Hear(view, {DiscoveryRecord::Signal, NEAR_MOON, at - SimDuration::Hours(1)}, at + SimDuration::Hours(2));
    // A later report of one, earlier or later found, changes nothing.
    Hear(view, {DiscoveryRecord::Crate, FAR_BODY, at - SimDuration::Hours(5)}, at + SimDuration::Hours(3));
    Hear(view, {DiscoveryRecord::Mount, FAR_BODY, at + SimDuration::Hours(5)}, at + SimDuration::Hours(6));

    const std::span<const CommonLogic::DiscoveryReading> held = view.Discoveries();
    Assert::AreEqual(std::size_t{3}, held.size());
    Assert::IsTrue(held[0].report == DiscoveryReport{DiscoveryRecord::Mount, HOME, at + SimDuration::Hours(1)});
    Assert::IsTrue(held[1].report == DiscoveryReport{DiscoveryRecord::Signal, NEAR_MOON, at - SimDuration::Hours(1)});
    Assert::IsTrue(held[2].report == DiscoveryReport{DiscoveryRecord::Crate, NEAR_MOON, at});
    Assert::IsTrue(held[2].received == at + SimDuration::Seconds(3) && held[0].received == at + SimDuration::Hours(1));
    Assert::IsTrue(view.FindDiscovery(DiscoveryRecord::Signal) == &held[1]);
    Assert::IsTrue(CommonLogic::PlaceView{}.FindDiscovery(DiscoveryRecord::Signal) == nullptr);

    // Nothing else the seat hears drops them: they are no part of the rest of the view, and stay beside it.
    const std::vector<std::byte> rest = BytesOf(view);
    CommonLogic::PlaceView empty;
    Assert::IsTrue(rest == BytesOf(empty), L"The view's own bytes are as they were");
  }

  // A report on the wire and in a save: its record, its body and when it was found, eleven bytes.
  TEST_METHOD(AReportIsElevenBytesAndARecordItDoesNotKnowIsRefused)
  {
    DiscoveryReport report{DiscoveryRecord::Signal, NEAR_MOON, SimTime::Milliseconds(0x0102030405)};
    const std::vector<std::byte> bytes = BytesOf(report);
    const std::vector<std::byte> expected = {std::byte{2},    std::byte{4},    std::byte{0},    std::byte{0x05},
                                             std::byte{0x04}, std::byte{0x03}, std::byte{0x02}, std::byte{0x01},
                                             std::byte{0},    std::byte{0},    std::byte{0}};
    Assert::IsTrue(bytes == expected);
    auto reader = NeuronCore::SaveArchive::ForReading(bytes);
    DiscoveryReport read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd() && read == report);
    Assert::IsTrue(Reads<DiscoveryReport>(With(bytes, 0, 1)) && Reads<DiscoveryReport>(With(bytes, 0, 13)));
    Assert::IsFalse(Reads<DiscoveryReport>(With(bytes, 0, 0)));
    Assert::IsFalse(Reads<DiscoveryReport>(With(bytes, 0, 14)));
    Assert::IsFalse(Reads<DiscoveryReport>(std::vector<std::byte>(bytes.begin(), bytes.end() - 1)));
  }

  // A message carries it as kind 17, after the kinds it had; a kind past it is refused.
  TEST_METHOD(AMessageCarriesItAsKindSeventeen)
  {
    CommonLogic::Message message;
    message.id = 9;
    message.recipient = CommonLogic::PlaceId{1};
    message.payload = DiscoveryReport{DiscoveryRecord::Crate, NEAR_MOON, SimTime::Start() + SimDuration::Hours(4)};
    Assert::IsTrue(message.Kind() == CommonLogic::MessageKind::DiscoveryReport);
    const std::vector<std::byte> bytes = BytesOf(message);
    // The id, no sender, the recipient, when and where it left and when it arrives, the kind, the report.
    const std::size_t kind = 8 + 1 + 2 + 8 + 2 * 8 + 8;
    Assert::AreEqual(kind + 1 + 11, bytes.size());
    Assert::IsTrue(bytes[kind] == std::byte{17} && bytes[kind + 1] == std::byte{3});

    auto reader = NeuronCore::SaveArchive::ForReading(bytes);
    CommonLogic::Message read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    const auto* carried = std::get_if<DiscoveryReport>(&read.payload);
    Assert::IsTrue(carried != nullptr && *carried == std::get<DiscoveryReport>(message.payload));
    Assert::IsFalse(Reads<CommonLogic::Message>(With(bytes, kind, 18)));
    Assert::IsFalse(Reads<CommonLogic::Message>(With(bytes, kind + 1, 0)));
  }

  // The view's readings, saved apart from the rest of it: a count, then nineteen bytes a reading, in the
  // order of the records. A record twice, or out of order, is refused.
  TEST_METHOD(TheReadingsAreSavedInTheOrderOfTheRecords)
  {
    const auto bytesOf = [](CommonLogic::PlaceView& _view)
    {
      auto written = NeuronCore::SaveArchive::ForWriting();
      _view.SerializeDiscoveries(written);
      return written.Bytes();
    };
    const auto reads = [](std::vector<std::byte> _bytes, CommonLogic::PlaceView& _into)
    {
      auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
      _into.SerializeDiscoveries(reader);
      return reader.IsGood() && reader.AtEnd();
    };
    CommonLogic::PlaceView view;
    Assert::AreEqual(std::size_t{8}, bytesOf(view).size());
    const SimTime at = SimTime::Start() + SimDuration::Hours(30);
    Hear(view, {DiscoveryRecord::Crate, NEAR_MOON, at}, at + SimDuration::Seconds(2));
    Hear(view, {DiscoveryRecord::Mount, HOME, at}, at);
    const std::vector<std::byte> bytes = bytesOf(view);
    Assert::AreEqual(std::size_t{8 + 2 * 19}, bytes.size());
    Assert::IsTrue(bytes[0] == std::byte{2} && bytes[8] == std::byte{1} && bytes[8 + 19] == std::byte{3});

    CommonLogic::PlaceView loaded;
    Assert::IsTrue(reads(bytes, loaded));
    Assert::IsTrue(bytesOf(loaded) == bytes && loaded.Discoveries().size() == 2);
    Assert::IsTrue(loaded.Discoveries()[1].report == DiscoveryReport{DiscoveryRecord::Crate, NEAR_MOON, at} &&
                   loaded.Discoveries()[1].received == at + SimDuration::Seconds(2));
    CommonLogic::PlaceView refused;
    Assert::IsFalse(reads(With(bytes, 8, 3), refused), L"The crate twice");
    Assert::IsFalse(reads(With(With(bytes, 8, 3), 8 + 19, 1), refused), L"Out of order");
    Assert::IsFalse(reads(With(bytes, 8 + 19, 14), refused), L"No such record");
    Assert::IsFalse(reads(With(bytes, 0, 3), refused), L"More than there are bytes for");
  }

  // A ship's report may say it inspects, and an order's result why an inspection was refused; a value
  // past the last is refused as it always was.
  TEST_METHOD(TheReportAndTheResultCarryTheNewValues)
  {
    CommonLogic::ShipReport ship = SurveyShipAt(HOME);
    ship.status = CommonLogic::ShipStatus::Inspecting;
    ship.errand = CommonLogic::ShipErrand::Inspect;
    ship.ends = SimTime::Start() + SimDuration::Minutes(40);
    const std::vector<std::byte> bytes = BytesOf(ship);
    auto reader = NeuronCore::SaveArchive::ForReading(bytes);
    CommonLogic::ShipReport read;
    read.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd() && read == ship);
    // The ship, its kind, its status, its two bodies, the end and its presence, and the errand.
    const std::size_t status = 4 + 1;
    const std::size_t errand = status + 1 + 2 + 2 + 1 + 8;
    Assert::AreEqual(errand + 1, bytes.size());
    Assert::IsTrue(bytes[status] == std::byte{3} && bytes[errand] == std::byte{6});
    Assert::IsFalse(Reads<CommonLogic::ShipReport>(With(bytes, status, 5)));
    Assert::IsFalse(Reads<CommonLogic::ShipReport>(With(bytes, errand, 7)));

    for (const CommonLogic::SendRefusal refusal : {CommonLogic::SendRefusal::NoSite, CommonLogic::SendRefusal::Inspected,
                                                   CommonLogic::SendRefusal::DriveNeeded, CommonLogic::SendRefusal::HostilesThere})
    {
      CommonLogic::OrderResult result;
      result.order = 5;
      result.lapsed = true;
      result.sendRefusal = refusal;
      const std::vector<std::byte> sent = BytesOf(result);
      auto resultReader = NeuronCore::SaveArchive::ForReading(sent);
      CommonLogic::OrderResult heard;
      heard.Serialize(resultReader);
      Assert::IsTrue(resultReader.IsGood() && resultReader.AtEnd() && heard.sendRefusal == refusal);
      Assert::IsTrue(sent.back() == std::byte{static_cast<std::uint8_t>(refusal)});
      Assert::IsFalse(Reads<CommonLogic::OrderResult>(With(sent, sent.size() - 1, 18)));
    }

    // An order to inspect is a SendShip with the errand, in the bytes an order always had.
    CommonLogic::Order order;
    order.kind = CommonLogic::OrderKind::SendShip;
    order.site = HOME;
    order.ship = 2;
    CommonLogic::Order inspect = order;
    inspect.errand = CommonLogic::ShipErrand::Inspect;
    const std::vector<std::byte> moved = BytesOf(order);
    const std::vector<std::byte> inspected = BytesOf(inspect);
    Assert::AreEqual(moved.size(), inspected.size());
    std::size_t differing = 0;
    std::size_t where = 0;
    for (std::size_t index = 0; index < moved.size(); ++index)
    {
      if (moved[index] != inspected[index])
      {
        ++differing;
        where = index;
      }
    }
    Assert::IsTrue(differing == 1 && inspected[where] == std::byte{6});
    Assert::IsTrue(Reads<CommonLogic::Order>(inspected));
    Assert::IsFalse(Reads<CommonLogic::Order>(With(inspected, where, 7)));
  }

  // D425: a send order's thrust takes the place its pool had, which it always wrote as 0. So an order saved before
  // the drives reads as a flight at the ship's own thrust, and no other byte moves.
  TEST_METHOD(ASendOrdersThrustTakesThePoolsPlace)
  {
    CommonLogic::Order order;
    order.kind = CommonLogic::OrderKind::SendShip;
    order.site = HOME;
    order.ship = 2;
    const std::vector<std::byte> own = BytesOf(order);
    CommonLogic::Order slow = order;
    slow.thrustMilliG = 300;
    const std::vector<std::byte> named = BytesOf(slow);
    Assert::AreEqual(own.size(), named.size());

    std::size_t where = 0;
    while (where < own.size() && own[where] == named[where])
    {
      ++where;
    }
    Assert::IsTrue(where + 4 <= named.size() && named[where] == std::byte{0x2C} && named[where + 1] == std::byte{0x01}, L"300");
    for (std::size_t index = where + 2; index < own.size(); ++index)
    {
      Assert::IsTrue(own[index] == named[index]);
    }

    for (const std::int32_t thrust : {CommonLogic::OWN_THRUST, 1'000, 300, 100})
    {
      CommonLogic::Order sent = order;
      sent.thrustMilliG = thrust;
      const std::vector<std::byte> bytes = BytesOf(sent);
      auto reader = NeuronCore::SaveArchive::ForReading(bytes);
      CommonLogic::Order heard;
      heard.Serialize(reader);
      Assert::IsTrue(reader.IsGood() && reader.AtEnd());
      Assert::AreEqual(thrust, heard.thrustMilliG);
      Assert::AreEqual(0u, heard.pool);
    }
    Assert::IsFalse(Reads<CommonLogic::Order>(With(named, where, 0x2D)), L"301 is no thrust a ship is sent at");
    Assert::IsFalse(Reads<CommonLogic::Order>(With(named, where + 3, 0x80)));
  }

  // D22, D108, D425: slower than its kind needs the one drive, faster the other, and its own neither.
  TEST_METHOD(AThrustNeedsTheDriveOnItsSide)
  {
    using CommonLogic::DriveNeededFor;
    using CommonLogic::ResearchItem;
    using CommonLogic::ShipKind;
    Assert::IsFalse(DriveNeededFor(ShipKind::Survey, CommonLogic::OWN_THRUST).has_value());
    Assert::IsFalse(DriveNeededFor(ShipKind::Survey, 1'000).has_value());
    Assert::IsTrue(DriveNeededFor(ShipKind::Survey, 300) == ResearchItem::LowThrustDrive);
    Assert::IsTrue(DriveNeededFor(ShipKind::Guard, 100) == ResearchItem::LowThrustDrive);
    Assert::IsFalse(DriveNeededFor(ShipKind::Settler, 300).has_value());
    Assert::IsTrue(DriveNeededFor(ShipKind::Settler, 100) == ResearchItem::LowThrustDrive);
    Assert::IsTrue(DriveNeededFor(ShipKind::Settler, 1'000) == ResearchItem::HardBurnDrive);
    Assert::IsTrue(DriveNeededFor(ShipKind::Freighter, 1'000) == ResearchItem::HardBurnDrive);
    Assert::IsTrue(CommonLogic::IsSendThrust(CommonLogic::OWN_THRUST) && CommonLogic::IsSendThrust(100));
    Assert::IsFalse(CommonLogic::IsSendThrust(500) || CommonLogic::IsSendThrust(-1));
  }
};

} // namespace CommonLogicTests
