#include "pch.h"

#include "BaseModel.h"
#include "DrawList.h"
#include "OutpostCues.h"
#include "SimTime.h"
#include "TopBar.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::ModuleKind;

/// A job on _site, under way or waiting.
[[nodiscard]] GameApp::BaseQueueEntry Job(std::uint32_t _site, ModuleKind _kind, bool _underWay)
{
  GameApp::BaseQueueEntry entry;
  entry.site = _site;
  entry.kind = _kind;
  entry.level = 1;
  entry.duration = SimDuration::Minutes(30);
  if (_underWay)
  {
    entry.done = SimTime::Start() + entry.duration;
  }
  entry.finishes = SimTime::Start() + entry.duration;
  return entry;
}

/// Text half an em wide a character, as the other screens' tests measure it.
[[nodiscard]] NeuronClient::Size HalfEmMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = _style.singleLine ? 1.0f : std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// The system screen's top bar drawn alone in a _width by _height view, with the stores at _materials
/// and _propellant (in tenths, of limits of 150 and 60), and what it drew.
struct TopBarBench
{
  NeuronClient::DrawList draw;
  NeuronClient::Ui ui{HalfEmMeasure};
  GameApp::TopBar bar;

  TopBarBench(float _width, float _height, std::int64_t _materials, std::int64_t _propellant,
              std::optional<GameApp::TopBarPersonnel> _personnel = std::nullopt)
  {
    GameApp::TopBarFacts facts;
    facts.pool.materials = {_materials, 1'500, 0, 0};
    facts.pool.propellant = {_propellant, 600, 0, 0};
    facts.startSinceMonday = SimDuration::Hours(19);
    facts.personnel = _personnel;
    ui.Begin({{_width, _height}, {10.0, true}, {}}, draw);
    const bool twoRows = _height > _width;
    static_cast<void>(bar.Show(ui, {0.0f, 0.0f, _width, GameApp::TopBar::Height(ui, twoRows)}, facts));
    ui.End();
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
  }
};

} // namespace

// D201: the outpost screen's cues, as pure functions of the time and the snapshot (ADR-041).
TEST_CLASS(OutpostCuesTests)
{
public:
  TEST_METHOD(ThePulseEasesBetweenItsLowAndFullOnceEveryTwoSeconds)
  {
    Assert::AreEqual(2.0, GameApp::PULSE_PERIOD_SECONDS);
    Assert::AreEqual(0.35, static_cast<double>(GameApp::PulseOpacity(0.0)), 1e-6);
    Assert::AreEqual(1.0, static_cast<double>(GameApp::PulseOpacity(1.0)), 1e-6);
    Assert::AreEqual(0.675, static_cast<double>(GameApp::PulseOpacity(0.5)), 1e-6);
    Assert::AreEqual(0.35, static_cast<double>(GameApp::PulseOpacity(2.0)), 1e-6);
    // The same time gives the same value, a period later too.
    Assert::AreEqual(static_cast<double>(GameApp::PulseOpacity(0.3)), static_cast<double>(GameApp::PulseOpacity(4.3)), 1e-5);
    for (int step = 0; step < 80; ++step)
    {
      const float opacity = GameApp::PulseOpacity(static_cast<double>(step) * 0.05);
      Assert::IsTrue(opacity >= 0.35f - 1e-6f && opacity <= 1.0f + 1e-6f);
    }
    // At rest, with no clock, it does not dim.
    Assert::AreEqual(1.0f, GameApp::PulseOpacity(std::nullopt));
  }

  TEST_METHOD(AModuleIsNotBuiltAtLevelZeroAndBuiltFromLevelOne)
  {
    Assert::IsTrue(GameApp::MarkStateOf(0) == GameApp::ModuleMarkState::NotBuilt);
    Assert::IsTrue(GameApp::MarkStateOf(1) == GameApp::ModuleMarkState::Built);
    Assert::IsTrue(GameApp::MarkStateOf(4) == GameApp::ModuleMarkState::Built);
    Assert::AreEqual(std::wstring(L"Shield · not built"), GameApp::NotBuiltText(ModuleKind::Defenses));
  }

  TEST_METHOD(OnlyTheActiveJobHasARingAndTheOthersTheirPlace)
  {
    GameApp::BaseSnapshot base;
    base.queue = {Job(GameApp::WALLS, ModuleKind::Defenses, true), Job(3, ModuleKind::Shipyard, false), Job(4, ModuleKind::Lab, false)};
    const GameApp::QueueMark shield = GameApp::QueueMarkOn(base, GameApp::WALLS);
    Assert::IsTrue(shield.ring);
    Assert::IsFalse(shield.place.has_value());
    const GameApp::QueueMark shipyard = GameApp::QueueMarkOn(base, 3);
    Assert::IsFalse(shipyard.ring);
    Assert::AreEqual(std::size_t{2}, shipyard.place.value_or(0));
    Assert::AreEqual(std::size_t{3}, GameApp::QueueMarkOn(base, 4).place.value_or(0));
    const GameApp::QueueMark free = GameApp::QueueMarkOn(base, 5);
    Assert::IsFalse(free.ring);
    Assert::IsFalse(free.place.has_value());
  }

  TEST_METHOD(ProgressUsesReportedTimeAndClampsWithoutAdvancingTheQueue)
  {
    const GameApp::BaseQueueEntry active = Job(3, ModuleKind::Shipyard, true);
    Assert::AreEqual(0.0f, GameApp::ProgressOf(active, SimTime::Start()));
    Assert::AreEqual(0.5f, GameApp::ProgressOf(active, SimTime::Start() + SimDuration::Minutes(15)), 0.0001f);
    Assert::AreEqual(1.0f, GameApp::ProgressOf(active, SimTime::Start() + SimDuration::Hours(1)));
    const GameApp::BaseQueueEntry waiting = Job(4, ModuleKind::Lab, false);
    Assert::AreEqual(0.0f, GameApp::ProgressOf(waiting, SimTime::Start() + SimDuration::Hours(1)));
    GameApp::BaseResearchEntry research;
    research.item = CommonLogic::ResearchItem::SettlerShip;
    research.duration = SimDuration::Hours(12);
    research.done = SimTime::Start() + research.duration;
    research.finishes = *research.done;
    Assert::AreEqual(0.25f, GameApp::ProgressOf(research, SimTime::Start() + SimDuration::Hours(3)), 0.0001f);
    research.done.reset();
    Assert::AreEqual(0.0f, GameApp::ProgressOf(research, SimTime::Start() + SimDuration::Hours(13)));
  }

  TEST_METHOD(APlaceInTheQueueReadsAsAnOrdinal)
  {
    Assert::AreEqual(std::wstring(L"1st"), GameApp::QueuePlaceText(1));
    Assert::AreEqual(std::wstring(L"2nd"), GameApp::QueuePlaceText(2));
    Assert::AreEqual(std::wstring(L"3rd"), GameApp::QueuePlaceText(3));
    Assert::AreEqual(std::wstring(L"4th"), GameApp::QueuePlaceText(4));
    Assert::AreEqual(std::wstring(L"11th"), GameApp::QueuePlaceText(11));
    Assert::AreEqual(std::wstring(L"22nd"), GameApp::QueuePlaceText(22));
  }

  TEST_METHOD(AStoreLosesItsLimitOrItsWordThenBothThenItsSignButNeverItsAmount)
  {
    const std::array<GameApp::StoreWidths, 2> stores = {GameApp::StoreWidths{90.0f, 60.0f, 40.0f, 20.0f},
                                                        GameApp::StoreWidths{100.0f, 50.0f, 30.0f, 20.0f}};
    // Full: 20 + max(90, 100) and 20 + max(100, 80), and a gap of 10 between them, is 250.
    Assert::IsTrue(GameApp::FitStores(250.0f, stores, 10.0f) == GameApp::StoreDetail::Full);
    // Without the limits: 20 + max(90, 60) and 20 + max(100, 50), and the gap, is 240.
    Assert::IsTrue(GameApp::FitStores(249.0f, stores, 10.0f) == GameApp::StoreDetail::NoLimit);
    // Without the words, the limits kept: 20 + 60 + 40 and 20 + 50 + 30, and the gap, is 230.
    Assert::IsTrue(GameApp::FitStores(239.0f, stores, 10.0f) == GameApp::StoreDetail::NoName);
    // Without either: 20 + 60 and 20 + 50, and the gap, is 160.
    Assert::IsTrue(GameApp::FitStores(229.0f, stores, 10.0f) == GameApp::StoreDetail::Bare);
    Assert::IsTrue(GameApp::FitStores(159.0f, stores, 10.0f) == GameApp::StoreDetail::ValueOnly);
    Assert::IsTrue(GameApp::FitStores(0.0f, stores, 10.0f) == GameApp::StoreDetail::ValueOnly, L"The amounts stay whatever the room");
    Assert::AreEqual(60.0, static_cast<double>(GameApp::StoreWidth(stores[0], GameApp::StoreDetail::ValueOnly)));
  }

  TEST_METHOD(BothStoresStayOnThePhonesTopBar)
  {
    // 103.3 of 150 materials and 40.5 of 60 propellant: neither leaves the bar on a phone (D201).
    for (const float width : {700.0f, 780.0f, 360.0f})
    {
      const TopBarBench bench(width, 1'600.0f, 1'033, 405);
      Assert::IsTrue(bench.Shows(L"103.3"), (L"The materials stay on the bar at width " + std::to_wstring(width)).c_str());
      Assert::IsTrue(bench.Shows(L"40.5"), L"The propellant stays on the bar");
    }
    const TopBarBench tablet(1'600.0f, 1'000.0f, 1'033, 405);
    Assert::IsTrue(tablet.bar.Layout().storeDetail == GameApp::StoreDetail::Full);
    Assert::IsTrue(tablet.Shows(L"MATERIALS") && tablet.Shows(L" / 150"));
  }

  TEST_METHOD(PhoneResourceIdentitySurvivesConstructionPersonnelCommitments)
  {
    const TopBarBench bench(780.0f, 1688.0f, 960, 400, GameApp::TopBarPersonnel{4, 6});
    const auto& layout = bench.bar.Layout();
    Assert::IsTrue(layout.storeDetail != GameApp::StoreDetail::ValueOnly);
    Assert::IsTrue(bench.Shows(L"96") && bench.Shows(L"40"));
    Assert::IsTrue(layout.stores[0].right <= layout.stores[1].left);
    if (layout.personnel.has_value())
    {
      Assert::IsTrue(layout.stores[1].right <= layout.personnel->left);
    }
    else
    {
      Assert::Fail(L"Personnel must retain a visible indicator");
    }
  }

  TEST_METHOD(TheQueueHeadingSaysHowManyJobsItLeavesOut)
  {
    // D205: unchanged when every job is listed, and the count of the rest when some are not.
    Assert::AreEqual(std::wstring(L"BUILD QUEUE · 2 OF 2 SLOTS"), GameApp::QueueHeadingText(2, 2, 0));
    Assert::AreEqual(std::wstring(L"BUILD QUEUE · 2 OF 2 SLOTS · 1 MORE"), GameApp::QueueHeadingText(2, 2, 1));
    Assert::AreEqual(std::wstring(L"BUILD QUEUE · 3 OF 3 SLOTS · 2 MORE"), GameApp::QueueHeadingText(3, 3, 2));
    // Narrow, the name gives way and the count of the rest stays.
    Assert::AreEqual(std::wstring(L"QUEUE · 2 OF 2 SLOTS · 1 MORE"), GameApp::QueueHeadingText(2, 2, 1, GameApp::HeadingLength::Short));
    Assert::AreEqual(std::wstring(L"2 OF 2 SLOTS · 1 MORE"), GameApp::QueueHeadingText(2, 2, 1, GameApp::HeadingLength::Bare));
    Assert::AreEqual(std::wstring(), GameApp::HiddenJobsText(0));
    Assert::AreEqual(std::wstring(L" · 2 MORE"), GameApp::HiddenJobsText(2));
  }

  TEST_METHOD(TheTimeLeftIsTheLineUnderTheActiveJob)
  {
    const SimDuration left = SimDuration::Hours(1) + SimDuration::Minutes(7);
    Assert::AreEqual(std::wstring(L"Shipyard 2 · 1 h 7 min left"), GameApp::TimeLeftText(std::wstring(L"Shipyard 2"), left));
    Assert::AreEqual(std::wstring(L"1 h 7 min left"), GameApp::TimeLeftText(std::nullopt, left));
    Assert::AreEqual(std::wstring(L"52 min left"), GameApp::TimeLeftText(std::nullopt, SimDuration::Minutes(52)));
  }
};

// Resource decisions use the reported tenths and net per-day rates, including protected reserves.
TEST_CLASS(StorePresentationTests)
{
public:
  TEST_METHOD(ThePresentationKeepsAmountsCapacityRateAndAvailableReserveSeparate)
  {
    const GameApp::StorePresentation store =
      GameApp::PresentStore({.amountTenths = 963, .limitTenths = 1'500, .reserveTenths = 200, .ratePerDayTenths = 60});
    Assert::AreEqual(std::wstring(L"96.3"), store.amount);
    Assert::AreEqual(std::wstring(L"150"), store.capacity);
    Assert::AreEqual(std::wstring(L"+6/day"), store.rate);
    Assert::AreEqual(std::int64_t{763}, store.availableTenths);
    Assert::AreEqual(0.642f, store.utilization, 0.0001f);
    Assert::IsTrue(store.condition == GameApp::StoreStatus::Nominal);
  }

  TEST_METHOD(UtilizationIsClampedWithoutChangingTheReportedQuantity)
  {
    const GameApp::StorePresentation over =
      GameApp::PresentStore({.amountTenths = 1'600, .limitTenths = 1'500, .reserveTenths = 0, .ratePerDayTenths = 20});
    Assert::AreEqual(1.0f, over.utilization);
    Assert::AreEqual(std::wstring(L"160"), over.amount);
    Assert::IsTrue(over.condition == GameApp::StoreStatus::Full);
    const GameApp::StorePresentation missingCapacity = GameApp::PresentStore({400, 0, 0, 0});
    Assert::AreEqual(0.0f, missingCapacity.utilization);
    Assert::IsTrue(std::isfinite(missingCapacity.utilization));
    const GameApp::StorePresentation belowZero = GameApp::PresentStore({-1, 600, 0, 0});
    Assert::AreEqual(0.0f, belowZero.utilization);
    Assert::AreEqual(std::int64_t{0}, belowZero.availableTenths);
  }

  TEST_METHOD(WarningsDistinguishCapacityReserveAndConsumption)
  {
    Assert::IsTrue(
      GameApp::PresentStore({.amountTenths = 1'350, .limitTenths = 1'500, .reserveTenths = 0, .ratePerDayTenths = 60}).condition ==
      GameApp::StoreStatus::NearCapacity);
    Assert::IsTrue(
      GameApp::PresentStore({.amountTenths = 1'500, .limitTenths = 1'500, .reserveTenths = 0, .ratePerDayTenths = -30}).condition ==
      GameApp::StoreStatus::Depleting);
    const GameApp::StorePresentation reserve =
      GameApp::PresentStore({.amountTenths = 200, .limitTenths = 1'500, .reserveTenths = 200, .ratePerDayTenths = -30});
    Assert::IsTrue(reserve.condition == GameApp::StoreStatus::Reserve);
    Assert::AreEqual(std::int64_t{0}, reserve.availableTenths);
    Assert::IsFalse(reserve.status.empty());
    const GameApp::StorePresentation consumption =
      GameApp::PresentStore({.amountTenths = 400, .limitTenths = 600, .reserveTenths = 0, .ratePerDayTenths = -15});
    Assert::AreEqual(std::wstring(L"-1.5/day"), consumption.rate);
    Assert::IsFalse(consumption.status.empty());
  }
};

} // namespace GameAppTests
