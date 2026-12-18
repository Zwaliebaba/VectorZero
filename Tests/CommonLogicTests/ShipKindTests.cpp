#include "pch.h"

#include "Fight.h"
#include "Message.h"
#include "Module.h"
#include "PlaceView.h"
#include "SaveArchive.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "Tuning.h"

#include <cstdint>
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ModuleCost;
using CommonLogic::ShipKind;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;

namespace CommonLogicTests
{

// The rules of the ships of stage A (SA.3, ADR-032), against the provisional tables of Game/Outpost-Modules.md
// 3.1. When a value there is retuned, the line here that names it changes with it.
TEST_CLASS(ShipKindTests)
{
public:
  // 3.1's ships: the Shipyard level, cost, build time, strength and thrust of each.
  TEST_METHOD(ShipsAreTheTables)
  {
    Assert::AreEqual(1, CommonLogic::ShipyardLevelFor(ShipKind::Survey));
    Assert::AreEqual(2, CommonLogic::ShipyardLevelFor(ShipKind::Settler));
    Assert::AreEqual(2, CommonLogic::ShipyardLevelFor(ShipKind::Guard));
    Assert::IsTrue(CommonLogic::ShipCost(ShipKind::Survey) == ModuleCost{40, 10});
    Assert::IsTrue(CommonLogic::ShipCost(ShipKind::Settler) == ModuleCost{400, 100});
    Assert::IsTrue(CommonLogic::ShipCost(ShipKind::Guard) == ModuleCost{300, 0});
    Assert::IsTrue(CommonLogic::ShipBuildDuration(ShipKind::Survey) == SimDuration::Minutes(20));
    Assert::IsTrue(CommonLogic::ShipBuildDuration(ShipKind::Settler) == SimDuration::Hours(6));
    Assert::IsTrue(CommonLogic::ShipBuildDuration(ShipKind::Guard) == SimDuration::Hours(12));
    Assert::AreEqual(0, CommonLogic::ShipStrengthPoints(ShipKind::Survey));
    Assert::AreEqual(0, CommonLogic::ShipStrengthPoints(ShipKind::Settler));
    Assert::AreEqual(1, CommonLogic::ShipStrengthPoints(ShipKind::Guard));
    Assert::AreEqual(1'000, CommonLogic::ShipThrustMilliG(ShipKind::Survey));
    Assert::AreEqual(300, CommonLogic::ShipThrustMilliG(ShipKind::Settler));
    Assert::AreEqual(1'000, CommonLogic::ShipThrustMilliG(ShipKind::Guard));

    // The trader's ship calls from outside: no Shipyard builds it, and it costs nothing to build.
    Assert::IsFalse(CommonLogic::IsBuiltAtShipyard(ShipKind::Trader));
    Assert::AreEqual(0, CommonLogic::ShipyardLevelFor(ShipKind::Trader));
    Assert::IsTrue(CommonLogic::ShipCost(ShipKind::Trader) == ModuleCost{});
    Assert::AreEqual(CommonLogic::TRADER_SHIP_THRUST_MILLI_G, CommonLogic::ShipThrustMilliG(ShipKind::Trader));
  }

  // D126 for ships: a waiting order gives back all of its cost, one under way half, rounded down to
  // the tenth.
  TEST_METHOD(ACanceledShipGivesBackAllOrHalf)
  {
    Assert::IsTrue(CommonLogic::ShipCancelRefund(ShipKind::Survey, false) == ModuleCost{40, 10});
    Assert::IsTrue(CommonLogic::ShipCancelRefund(ShipKind::Survey, true) == ModuleCost{20, 5});
    Assert::IsTrue(CommonLogic::ShipCancelRefund(ShipKind::Guard, true) == ModuleCost{150, 0});
  }

  // D97: Command's two berths, and the Dock's beyond them; Defences' dug-in points.
  TEST_METHOD(BerthsAndDugInPointsAreTheTables)
  {
    Assert::AreEqual(0, CommonLogic::Berths(0, 0));
    Assert::AreEqual(2, CommonLogic::Berths(1, 0));
    Assert::AreEqual(4, CommonLogic::Berths(2, 1));
    Assert::AreEqual(12, CommonLogic::Berths(5, 5));
    Assert::AreEqual(0, CommonLogic::DefensesDugInPoints(0));
    Assert::AreEqual(1, CommonLogic::DefensesDugInPoints(1));
    Assert::AreEqual(CommonLogic::DUG_IN_POINTS, CommonLogic::DefensesDugInPoints(1));
    Assert::AreEqual(5, CommonLogic::DefensesDugInPoints(5));

    // Dug-in points count only while the side has strength.
    Assert::AreEqual(4, CommonLogic::EffectivePoints(1, true, 3));
    Assert::AreEqual(0, CommonLogic::EffectivePoints(0, true, 3));
    Assert::AreEqual(1, CommonLogic::EffectivePoints(1, true, 0));
  }

  // A survey's report reaches a view as a message, and the view keeps the latest for each body.
  TEST_METHOD(AViewKeepsTheLatestSurveyOfEachBody)
  {
    CommonLogic::SurveyReport first;
    first.body = CommonLogic::BodyId{3};
    first.surveyed = SimTime::Start() + SimDuration::Hours(1);
    CommonLogic::SurveyReport later = first;
    later.surveyed = SimTime::Start() + SimDuration::Hours(5);
    later.settledBy = CommonLogic::EmpireId{2};
    CommonLogic::SurveyReport other = first;
    other.body = CommonLogic::BodyId{1};

    CommonLogic::PlaceView view;
    CommonLogic::Message message;
    message.payload = later;
    view.Receive(message, SimTime::Start() + SimDuration::Hours(6));
    message.payload = first;
    view.Receive(message, SimTime::Start() + SimDuration::Hours(7));
    message.payload = other;
    view.Receive(message, SimTime::Start() + SimDuration::Hours(8));

    Assert::AreEqual(std::size_t{2}, view.Surveys().size());
    Assert::IsTrue(view.Surveys()[0].report.body == CommonLogic::BodyId{1});
    const CommonLogic::SurveyReading* reading = view.FindSurvey(CommonLogic::BodyId{3});
    Assert::IsTrue(reading != nullptr && reading->report == later);
    Assert::IsTrue(view.FindSurvey(CommonLogic::BodyId{2}) == nullptr);

    // Saved and read back, the view holds the same; a message carries the report as its own kind.
    auto writer = NeuronCore::SaveArchive::ForWriting();
    view.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    CommonLogic::PlaceView loaded;
    loaded.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());
    Assert::AreEqual(std::size_t{2}, loaded.Surveys().size());
    Assert::IsTrue(loaded.FindSurvey(CommonLogic::BodyId{3})->report == later);
    Assert::IsTrue(message.Kind() == CommonLogic::MessageKind::SurveyReport);
  }
};

} // namespace CommonLogicTests
