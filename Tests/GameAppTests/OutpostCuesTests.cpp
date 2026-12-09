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
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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
              std::optional<GameApp::StaffReading> _staff = std::nullopt, std::int64_t _materialsRate = 0)
  {
    facts.pool.materials = {_materials, 1'500, 0, _materialsRate};
    facts.pool.propellant = {_propellant, 600, 0, 0};
    facts.staff = _staff;
    facts.startSinceMonday = SimDuration::Hours(19);
    width = _width;
    height = _height;
    Frame({});
  }

  /// Draws the bar again, with _input.
  void Frame(const std::vector<NeuronClient::InputEvent>& _input)
  {
    draw.Clear();
    ui.Begin({{width, height}, {10.0, true}, _input}, draw);
    const bool twoRows = height > width;
    static_cast<void>(bar.Show(ui, {0.0f, 0.0f, width, GameApp::TopBar::Height(ui, twoRows)}, facts));
    ui.End();
  }

  GameApp::TopBarFacts facts;
  float width = 0.0f;
  float height = 0.0f;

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
      Assert::IsTrue(bench.Shows(L"103.3"), L"The materials stay on the bar");
      Assert::IsTrue(bench.Shows(L"40.5"), L"The propellant stays on the bar");
    }
    const TopBarBench tablet(1'600.0f, 1'000.0f, 1'033, 405);
    // The tablet has room for everything, the rate beside each word included (ADR-047).
    Assert::IsTrue(tablet.bar.Layout().storeDetail == GameApp::StoreDetail::Rated);
    Assert::IsTrue(tablet.Shows(L"MATERIALS") && tablet.Shows(L" / 150"));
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

// ADR-047: the resource bar says what each store holds against its limit, how fast it changes, and when
// it nears a limit, from the rules' figures alone.
TEST_CLASS(ResourceBarTests)
{
public:
  TEST_METHOD(AStoresStateFollowsItsRateAndItsLimit)
  {
    Assert::IsTrue(GameApp::StoreStateOf({500, 1'500, 0, 0}) == GameApp::StoreState::Steady);
    Assert::IsTrue(GameApp::StoreStateOf({500, 1'500, 0, 60}) == GameApp::StoreState::Filling);
    Assert::IsTrue(GameApp::StoreStateOf({1'350, 1'500, 0, 60}) == GameApp::StoreState::NearFull, L"90% and filling");
    Assert::IsTrue(GameApp::StoreStateOf({1'349, 1'500, 0, 60}) == GameApp::StoreState::Filling);
    Assert::IsTrue(GameApp::StoreStateOf({1'500, 1'500, 0, 60}) == GameApp::StoreState::Losing, L"D127: what passes is lost");
    Assert::IsTrue(GameApp::StoreStateOf({1'500, 1'500, 0, 0}) == GameApp::StoreState::Steady, L"Full but not filling loses nothing");
    Assert::IsTrue(GameApp::StoreStateOf({500, 1'500, 0, -15}) == GameApp::StoreState::Draining);
  }

  TEST_METHOD(TheRateIsWrittenPerDayAndAFullStoreSaysSo)
  {
    Assert::AreEqual(std::wstring(L"+6/day"), GameApp::StoreRateText({500, 1'500, 0, 60}));
    Assert::AreEqual(std::wstring(L"-1.5/day"), GameApp::StoreRateText({500, 1'500, 0, -15}));
    Assert::AreEqual(std::wstring(L"Steady"), GameApp::StoreRateText({500, 1'500, 0, 0}));
    Assert::AreEqual(std::wstring(L"Full"), GameApp::StoreRateText({1'500, 1'500, 0, 60}));
  }

  TEST_METHOD(TheTimeToALimitIsTheRateCarriedForward)
  {
    // 100 of 150, gaining 6 a day: 50 more is 8 days and 8 hours.
    const std::optional<SimDuration> full = GameApp::TimeToLimit({1'000, 1'500, 0, 60});
    Assert::IsTrue(full.has_value());
    Assert::IsTrue(full == SimDuration::Hours(200));
    const std::optional<SimDuration> empty = GameApp::TimeToLimit({300, 1'500, 0, -60});
    Assert::IsTrue(empty == SimDuration::Days(5), L"30 at 6 a day");
    Assert::IsFalse(GameApp::TimeToLimit({300, 1'500, 0, 0}).has_value());
    Assert::IsFalse(GameApp::TimeToLimit({1'500, 1'500, 0, 60}).has_value(), L"Already full");
  }

  TEST_METHOD(AStoresDetailSaysWhatItHoldsHowItChangesAndWhatAFullStoreDoes)
  {
    const std::vector<std::wstring> filling = GameApp::StoreDetailLines(L"materials", {1'000, 1'500, 200, 60});
    Assert::AreEqual(std::size_t{4}, filling.size());
    Assert::AreEqual(std::wstring(L"100 of 150 materials held."), filling[0]);
    Assert::AreEqual(std::wstring(L"Gains 6 a day, made less used."), filling[1]);
    Assert::IsTrue(filling[2].starts_with(L"Full in ") && filling[2].ends_with(L" at this rate."));
    Assert::AreEqual(std::wstring(L"20 is kept in reserve, and no build spends it."), filling[3]);
    const std::vector<std::wstring> losing = GameApp::StoreDetailLines(L"materials", {1'500, 1'500, 0, 60});
    Assert::AreEqual(std::wstring(L"Full: what passes 150 is lost. Spend it, or build a Depot."), losing[2]);
  }

  TEST_METHOD(TheStaffSaysHowManyAreFree)
  {
    Assert::AreEqual(std::wstring(L"4 free"), GameApp::StaffFreeText({2, 6}));
    Assert::AreEqual(std::wstring(L"None free"), GameApp::StaffFreeText({6, 6}));
    Assert::AreEqual(std::wstring(L"2 short"), GameApp::StaffFreeText({8, 6}));
  }

  TEST_METHOD(TheRateIsTheFirstThingToGoAndOnlyWhereThereIsOne)
  {
    std::array<GameApp::StoreWidths, 2> stores = {GameApp::StoreWidths{90.0f, 60.0f, 40.0f, 20.0f, 30.0f},
                                                  GameApp::StoreWidths{100.0f, 50.0f, 30.0f, 20.0f, 0.0f}};
    // Rated: 20 + max(120, 100) and 20 + max(100, 80), and a gap of 10, is 270.
    Assert::IsTrue(GameApp::FitStores(270.0f, stores, 10.0f) == GameApp::StoreDetail::Rated);
    Assert::IsTrue(GameApp::FitStores(269.0f, stores, 10.0f) == GameApp::StoreDetail::Full);
    stores[0].rate = 0.0f;
    Assert::IsTrue(GameApp::FitStores(1'000.0f, stores, 10.0f) == GameApp::StoreDetail::Full, L"No rate, no Rated");
  }

  TEST_METHOD(TheDesktopBarShowsTheRateTheStaffAndAMeterForEach)
  {
    const TopBarBench bench(2'560.0f, 1'440.0f, 1'000, 405, GameApp::StaffReading{2, 6}, 60);
    Assert::IsTrue(bench.Shows(L"+6/day"));
    Assert::IsTrue(bench.Shows(L"STAFF") && bench.Shows(L"4 free") && bench.Shows(L" / 6"));
    Assert::AreEqual(std::size_t{2}, bench.bar.Layout().stores.size());
    Assert::IsTrue(bench.bar.Layout().staff.has_value());
    // The materials stand left of the propellant, and the staff right of both, by the clock.
    Assert::IsTrue(bench.bar.Layout().stores[0].right <= bench.bar.Layout().stores[1].left);
    Assert::IsTrue(bench.bar.Layout().stores[1].right <= bench.bar.Layout().staff.value_or(NeuronClient::Rect{}).left);
  }

  TEST_METHOD(OnAPhoneTheStaffGivesWayBeforeAStoreLosesItsWord)
  {
    const TopBarBench phone(360.0f, 1'600.0f, 1'033, 405, GameApp::StaffReading{2, 6}, 60);
    Assert::IsTrue(phone.Shows(L"103.3") && phone.Shows(L"40.5"), L"Both stores stay (D201)");
    Assert::IsFalse(phone.bar.Layout().staff.has_value());
  }

  TEST_METHOD(ATapOnAStoreOpensWhatIsBehindItsFigures)
  {
    TopBarBench bench(2'560.0f, 1'440.0f, 1'000, 405, GameApp::StaffReading{2, 6}, 60);
    const NeuronClient::Rect materials = bench.bar.Layout().stores[0];
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = materials.Center();
    bench.Frame({tap});
    bench.Frame({});
    Assert::IsTrue(bench.Shows(L"100 of 150 materials held."));
  }
};

// ADR-047: a site's mark takes its shape from its module's family and its look from its state, and the
// two never stand in for each other.
TEST_CLASS(FacilityMarkTests)
{
public:
  TEST_METHOD(EachModuleHasTheFamilyTheOwnerChose)
  {
    using GameApp::FacilityFamily;
    Assert::IsTrue(GameApp::FamilyOf(ModuleKind::Command) == FacilityFamily::Command);
    Assert::IsTrue(GameApp::FamilyOf(ModuleKind::Mine) == FacilityFamily::Production);
    Assert::IsTrue(GameApp::FamilyOf(ModuleKind::IceWorks) == FacilityFamily::Production);
    Assert::IsTrue(GameApp::FamilyOf(ModuleKind::Depot) == FacilityFamily::Storage);
    Assert::IsTrue(GameApp::FamilyOf(ModuleKind::Dock) == FacilityFamily::Storage);
    Assert::IsTrue(GameApp::FamilyOf(ModuleKind::Defenses) == FacilityFamily::Shield);
    for (const ModuleKind kind : {ModuleKind::Habitat, ModuleKind::Lab, ModuleKind::Array, ModuleKind::Shipyard})
    {
      Assert::IsTrue(GameApp::FamilyOf(kind) == FacilityFamily::Support);
    }
  }

  TEST_METHOD(EachFamilyHasItsOwnNumberOfCorners)
  {
    using GameApp::FacilityFamily;
    const NeuronClient::Point at = {100.0f, 100.0f};
    Assert::AreEqual(std::size_t{6}, GameApp::FacilityOutline(FacilityFamily::Command, at, 10.0f).size());
    Assert::AreEqual(std::size_t{4}, GameApp::FacilityOutline(FacilityFamily::Production, at, 10.0f).size());
    Assert::AreEqual(std::size_t{4}, GameApp::FacilityOutline(FacilityFamily::Storage, at, 10.0f).size());
    const std::vector<NeuronClient::Point> diamond = GameApp::FacilityOutline(FacilityFamily::Production, at, 10.0f);
    const std::vector<NeuronClient::Point> square = GameApp::FacilityOutline(FacilityFamily::Storage, at, 10.0f);
    // The diamond stands on a point, the square on a side.
    Assert::AreEqual(100.0f, diamond[0].x, 0.01f);
    Assert::AreEqual(square[0].x, square[1].x, 0.01f);
    // The dome's base is flat and below its middle; its top above it.
    const std::vector<NeuronClient::Point> dome = GameApp::FacilityOutline(FacilityFamily::Shield, at, 10.0f);
    Assert::AreEqual(dome.front().y, dome.back().y, 0.01f);
    Assert::IsTrue(dome.front().y > at.y);
    float top = at.y;
    for (const NeuronClient::Point& point : dome)
    {
      top = std::min(top, point.y);
    }
    Assert::IsTrue(top < at.y - 5.0f);
    // A free site and a support module share the circle; what tells them apart is the state.
    Assert::AreEqual(GameApp::FacilityOutline(std::nullopt, at, 10.0f).size(),
                     GameApp::FacilityOutline(FacilityFamily::Support, at, 10.0f).size());
  }

  TEST_METHOD(ASitesStateComesFromTheSnapshotAlone)
  {
    using GameApp::FacilityState;
    GameApp::BaseSnapshot base;
    base.sites = {{ModuleKind::Command, 1}, {ModuleKind::Mine, 1}, {std::nullopt, 0}, {std::nullopt, 0}, {std::nullopt, 0}};
    base.queue = {Job(2, ModuleKind::Habitat, true), Job(3, ModuleKind::Lab, false)};
    base.pool.materials = {1000, 1500, 0, 60};
    Assert::IsTrue(GameApp::FacilityStateOf(base, 0) == FacilityState::Operational);
    Assert::IsTrue(GameApp::FacilityStateOf(base, 1) == FacilityState::Operational);
    Assert::IsTrue(GameApp::FacilityStateOf(base, 2) == FacilityState::Building);
    Assert::IsTrue(GameApp::FacilityStateOf(base, 3) == FacilityState::Planned);
    Assert::IsTrue(GameApp::FacilityStateOf(base, 4) == FacilityState::Free);
    Assert::IsTrue(GameApp::FacilityStateOf(base, GameApp::WALLS) == FacilityState::NotBuilt);
    base.walls = 1;
    Assert::IsTrue(GameApp::FacilityStateOf(base, GameApp::WALLS) == FacilityState::Operational);
  }

  TEST_METHOD(ASiteSheetSaysWhatTheSiteIsDoing)
  {
    GameApp::BaseSnapshot base;
    base.sites = {{ModuleKind::Command, 1}, {ModuleKind::Mine, 1}, {std::nullopt, 0}, {std::nullopt, 0}};
    base.queue = {Job(2, ModuleKind::Lab, true)};
    const std::wstring mine = GameApp::FacilitySubtitle(base, 1);
    Assert::IsTrue(mine.starts_with(L"Site 2 · operational · "), mine.c_str());
    Assert::IsTrue(mine.find(L"materials a day") != std::wstring::npos, mine.c_str());
    Assert::AreEqual(std::wstring(L"Site 3 · building"), GameApp::FacilitySubtitle(base, 2));
    Assert::AreEqual(std::wstring(L"Free site"), GameApp::FacilitySubtitle(base, 3));
    Assert::AreEqual(std::wstring(L"Round the base · on no site"), GameApp::FacilitySubtitle(base, GameApp::WALLS));
    base.pool.materials = {1500, 1500, 0, 60};
    Assert::AreEqual(std::wstring(L"Site 2 · store full, output lost"), GameApp::FacilitySubtitle(base, 1));
  }

  TEST_METHOD(TheNightSideIsWhereTheLightDoesNotFall)
  {
    const NeuronClient::Point center = {100.0f, 100.0f};
    const std::array<float, 3> fromTheLeft = {-1.0f, 0.0f, 0.0f};
    Assert::AreEqual(0.0f, GameApp::NightShareAt({20.0f, 100.0f}, center, 100.0f, fromTheLeft), 0.001f);
    Assert::AreEqual(1.0f, GameApp::NightShareAt({180.0f, 100.0f}, center, 100.0f, fromTheLeft), 0.001f);
    const float middle = GameApp::NightShareAt(center, center, 100.0f, fromTheLeft);
    Assert::IsTrue(middle > 0.0f && middle < 1.0f);
  }

  TEST_METHOD(AStandingModulesLightsFollowItsLevelAlone)
  {
    Assert::IsTrue(GameApp::SiteLightOffsets(1, 0).empty());
    Assert::AreEqual(std::size_t{2}, GameApp::SiteLightOffsets(1, 1).size());
    Assert::AreEqual(std::size_t{6}, GameApp::SiteLightOffsets(1, 3).size());
    Assert::AreEqual(GameApp::SITE_LIGHTS_MOST, GameApp::SiteLightOffsets(1, 20).size());
    const std::vector<NeuronClient::Point> once = GameApp::SiteLightOffsets(4, 2);
    const std::vector<NeuronClient::Point> again = GameApp::SiteLightOffsets(4, 2);
    for (std::size_t light = 0; light < once.size(); ++light)
    {
      Assert::AreEqual(once[light].x, again[light].x, 0.0001f);
      Assert::AreEqual(once[light].y, again[light].y, 0.0001f);
      // Outside the mark, so a light is never under it.
      Assert::IsTrue(std::hypot(once[light].x, once[light].y) > 1.2f);
    }
  }

  TEST_METHOD(DockedShipsRideTheirOrbitByTheRunsClock)
  {
    const SimTime start = SimTime::Milliseconds(0);
    const float first = GameApp::DockedShipAngle(0, 3, start);
    const float last = GameApp::DockedShipAngle(2, 3, start);
    Assert::AreEqual(0.5f * std::numbers::pi_v<float>, last - first, 0.001f);
    const auto quarter = static_cast<std::int64_t>(NeuronClient::MOTION_ORBIT_PERIOD_SECONDS * 250.0);
    const float later = GameApp::DockedShipAngle(0, 3, SimTime::Milliseconds(quarter));
    Assert::AreEqual(0.5f * std::numbers::pi_v<float>,
                     std::fmod(later - first + 2.0f * std::numbers::pi_v<float>, 2.0f * std::numbers::pi_v<float>), 0.001f);
    Assert::AreEqual(first, GameApp::DockedShipAngle(0, 3, start), 0.0f);
  }

  TEST_METHOD(AProductionModuleLosesOutputOnlyWhileItsStoreIsFull)
  {
    using GameApp::FacilityState;
    GameApp::BaseSnapshot base;
    base.sites = {{ModuleKind::Command, 1}, {ModuleKind::Mine, 1}, {ModuleKind::IceWorks, 1}, {ModuleKind::Depot, 1}};
    base.pool.materials = {1500, 1500, 0, 60};
    base.pool.propellant = {400, 600, 0, 10};
    Assert::IsTrue(GameApp::FacilityStateOf(base, 1) == FacilityState::OutputLost);
    Assert::IsTrue(GameApp::FacilityStateOf(base, 2) == FacilityState::Operational);
    // A full store is the Mine's to lose, not the Depot's or Command's.
    Assert::IsTrue(GameApp::FacilityStateOf(base, 0) == FacilityState::Operational);
    Assert::IsTrue(GameApp::FacilityStateOf(base, 3) == FacilityState::Operational);
    Assert::AreEqual(std::wstring(L"Store full · output lost"), GameApp::FacilityStatusText(FacilityState::OutputLost));
    Assert::IsTrue(GameApp::FacilityStatusText(FacilityState::Operational).empty());
    base.pool.materials.ratePerDayTenths = 0;
    Assert::IsTrue(GameApp::FacilityStateOf(base, 1) == FacilityState::Operational);
  }
};

} // namespace GameAppTests
