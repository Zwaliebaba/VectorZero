#include "pch.h"

#include "Arden.h"
#include "Drill.h"
#include "DrillFlow.h"
#include "DrillSession.h"
#include "DrawList.h"
#include "PlaceView.h"
#include "RunHost.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"
#include "WallClock.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::ClockAnchor;
using GameApp::DrillFlow;
using GameApp::DrillShown;
using GameApp::DrillState;
using GameApp::RunHost;

namespace GameAppTests
{

namespace
{

constexpr std::int64_t WALL_MILLISECONDS = 1'800'000'000'000;
constexpr std::int64_t TEN_MINUTES_MILLISECONDS = 10 * CommonLogic::MILLISECONDS_PER_MINUTE;

[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// A drill run that is not a run: a seat at Halla with one region, Home, that nothing reaches.
class FakeDrillRun
{
public:
  FakeDrillRun()
    : m_arden(CommonLogic::MakeArden())
  {
    const std::optional<CommonLogic::BodyId> halla = m_arden.FindBody("Halla");
    if (!halla.has_value())
    {
      throw std::logic_error("Arden has no Halla.");
    }
    CommonLogic::BriefRegion home;
    home.region = CommonLogic::PlaceId{0};
    home.name = "Home";
    home.governor = *halla;
    m_brief.regions.push_back(home);
    m_seat = {*halla, std::nullopt};
  }

  /// The real run's host, which can begin a drill on this fake.
  [[nodiscard]] RunHost RealHost()
  {
    RunHost host;
    host.catchUp = [](SimTime) {};
    host.seat = [this]() { return Feed(); };
    host.beginDrill = [this](RunHost& _drill)
    {
      _drill.catchUp = [](SimTime) {};
      _drill.seat = [this]() { return Feed(); };
      return true;
    };
    return host;
  }

  [[nodiscard]] const CommonLogic::StarSystem& Arden() const noexcept
  {
    return m_arden;
  }

private:
  [[nodiscard]] GameApp::SeatFeed Feed()
  {
    GameApp::SeatFeed feed;
    feed.view = &m_view;
    feed.brief = &m_brief;
    feed.location = m_seat;
    return feed;
  }

  CommonLogic::StarSystem m_arden;
  CommonLogic::PlaceView m_view;
  CommonLogic::SeatBrief m_brief;
  CommonLogic::SeatLocation m_seat;
};

/// A run folder of the test's own, emptied.
[[nodiscard]] std::filesystem::path FolderFor(const wchar_t* _test)
{
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / _test;
  std::filesystem::remove_all(folder);
  std::filesystem::create_directories(folder);
  return folder;
}

[[nodiscard]] std::int64_t SimMilliseconds(const ClockAnchor& _anchor, std::int64_t _wallMilliseconds)
{
  return _anchor.SimAt(_wallMilliseconds).InMilliseconds();
}

/// Whether the frame drew _text.
[[nodiscard]] bool Drew(const NeuronClient::DrawList& _draw, std::wstring_view _text)
{
  return std::ranges::any_of(_draw.Texts(), [&](const NeuronClient::TextItem& _item) { return _item.text == _text; });
}

} // namespace

// ADR-023 and Interface.md 11.1: the drill as the client runs it, from its offer to its end.
TEST_CLASS(DrillFlowTests)
{
public:
  TEST_METHOD(APauseResumesTheRealClockAtTheTimeItHad)
  {
    ClockAnchor anchor(WALL_MILLISECONDS, SimTime::Milliseconds(5'000), 60);
    GameApp::DrillPause pause;
    pause.End(anchor, WALL_MILLISECONDS);
    Assert::AreEqual(std::int64_t{5'000}, SimMilliseconds(anchor, WALL_MILLISECONDS), L"nothing held, nothing changed");

    pause.Begin(anchor, WALL_MILLISECONDS);
    const std::int64_t paused = SimMilliseconds(anchor, WALL_MILLISECONDS);
    pause.Begin(anchor, WALL_MILLISECONDS + TEN_MINUTES_MILLISECONDS);
    Assert::IsTrue(pause.Held());

    // Ten minutes of wall time in the drill: the real run had none of them.
    const std::int64_t back = WALL_MILLISECONDS + 2 * TEN_MINUTES_MILLISECONDS;
    pause.End(anchor, back);
    Assert::IsFalse(pause.Held());
    Assert::AreEqual(paused, SimMilliseconds(anchor, back));
    Assert::AreEqual(std::int64_t{60}, anchor.SpeedFactor(), L"at the speed it had");
    Assert::AreEqual(paused + 60 * CommonLogic::MILLISECONDS_PER_MINUTE,
                     SimMilliseconds(anchor, back + CommonLogic::MILLISECONDS_PER_MINUTE));
  }

  TEST_METHOD(AFirstLaunchOffersTheDrillAndASkipIsWritten)
  {
    const std::filesystem::path folder = FolderFor(L"VectorZeroDrillFlowSkip");
    DrillFlow flow;
    flow.Start(true, folder);
    Assert::IsTrue(flow.Shown() == DrillShown::Offer);
    Assert::IsTrue(GameApp::ReadDrillState(folder) == DrillState::Offered);
    flow.Skip();
    Assert::IsTrue(flow.Shown() == DrillShown::None);
    Assert::IsTrue(GameApp::ReadDrillState(folder) == DrillState::Skipped);

    DrillFlow again;
    again.Start(true, folder);
    Assert::IsTrue(again.Shown() == DrillShown::None, L"skipped stays skipped");
    std::filesystem::remove_all(folder);
  }

  TEST_METHOD(ADrillPausesTheRealRunUntilItIsLeft)
  {
    FakeDrillRun run;
    const RunHost real = run.RealHost();
    ClockAnchor anchor(WALL_MILLISECONDS, SimTime::Start(), 1);
    DrillFlow flow;
    flow.Start(false, std::filesystem::path());
    Assert::IsTrue(flow.Shown() == DrillShown::None, L"a resumed run is not offered the drill");

    Assert::IsTrue(flow.Begin(real, anchor, WALL_MILLISECONDS));
    Assert::IsTrue(flow.Shown() == DrillShown::Running && flow.RealRunPaused());
    CommonLogic::DrillEvents next;
    next.next = true;
    Assert::IsTrue(flow.Update(next));
    Assert::IsFalse(static_cast<bool>(flow.Session().Host().save));

    const std::int64_t back = WALL_MILLISECONDS + TEN_MINUTES_MILLISECONDS;
    flow.Leave(anchor, back);
    Assert::IsTrue(flow.Shown() == DrillShown::None && !flow.RealRunPaused());
    Assert::AreEqual(std::int64_t{0}, SimMilliseconds(anchor, back), L"the real run had none of the drill's ten minutes");
  }

  TEST_METHOD(ADrillThatCannotBeginLeavesTheRealRunGoing)
  {
    ClockAnchor anchor(WALL_MILLISECONDS, SimTime::Start(), 1);
    DrillFlow flow;
    flow.Start(true, std::filesystem::path());
    Assert::IsFalse(flow.Begin(RunHost{}, anchor, WALL_MILLISECONDS));
    Assert::IsFalse(flow.RealRunPaused());
    Assert::IsTrue(flow.Shown() == DrillShown::Offer, L"still offered");
    Assert::AreEqual(TEN_MINUTES_MILLISECONDS, SimMilliseconds(anchor, WALL_MILLISECONDS + TEN_MINUTES_MILLISECONDS));
  }

  // Interface.md 11.1: on a step the player acts on, a touch inside its target means they have
  // begun; the coach mark goes until the next step, so that its card covers nothing they need.
  TEST_METHOD(ATouchInsideAnActionStepsTargetPutsItsCoachAway)
  {
    FakeDrillRun run;
    const RunHost real = run.RealHost();
    ClockAnchor anchor(WALL_MILLISECONDS, SimTime::Start(), 1);
    DrillFlow flow;
    flow.Start(false, std::filesystem::path());
    Assert::IsTrue(flow.Begin(real, anchor, WALL_MILLISECONDS));
    const NeuronClient::Rect target = {100.0f, 100.0f, 300.0f, 200.0f};
    flow.Aim(target);
    flow.Touched({50.0f, 50.0f});
    Assert::IsFalse(flow.Acting(), L"a touch outside the target");
    flow.Touched({200.0f, 150.0f});
    Assert::IsTrue(flow.Acting());

    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    CommonLogic::DrillEvents next;
    next.next = true;
    Assert::IsTrue(flow.Update(next));
    Assert::IsFalse(flow.Acting(), L"the next step starts with its coach mark");
    ui.Begin({{2'750.0f, 1'830.0f}, {10.0, true}, {}}, draw);
    static_cast<void>(GameApp::ShowDrillCoach(ui, flow, run.Arden(), std::nullopt, target));
    ui.End();
    Assert::IsTrue(Drew(draw, L"Step 2 of 9"), L"a step moved on by Next points at the band when it has no target");
  }

  TEST_METHOD(TheCardsTheCoachAndTheBandAreDrawn)
  {
    FakeDrillRun run;
    const RunHost real = run.RealHost();
    ClockAnchor anchor(WALL_MILLISECONDS, SimTime::Start(), 1);
    DrillFlow flow;
    flow.Start(true, std::filesystem::path());

    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    ui.Begin({{2'750.0f, 1'830.0f}, {10.0, true}, {}}, draw);
    Assert::IsTrue(GameApp::ShowDrillOffer(ui, ui.Bounds()) == GameApp::DrillChoice::None);
    ui.End();
    Assert::IsTrue(Drew(draw, GameApp::DRILL_BEGIN) && Drew(draw, GameApp::DRILL_SKIP) && Drew(draw, GameApp::DRILL_TITLE));

    Assert::IsTrue(flow.Begin(real, anchor, WALL_MILLISECONDS));
    draw.Clear();
    ui.Begin({{2'750.0f, 1'830.0f}, {10.0, true}, {}}, draw);
    const NeuronClient::Rect band = {0.0f, 0.0f, 2'750.0f, GameApp::DrillBandHeight(ui)};
    const CommonLogic::DrillEvents events = GameApp::ShowDrillCoach(ui, flow, run.Arden(), std::nullopt, band);
    Assert::IsFalse(GameApp::ShowDrillBandWithLeave(ui, band));
    ui.End();
    Assert::IsFalse(events.next, L"nothing was tapped");
    Assert::IsTrue(Drew(draw, L"This is your Briefing.") && Drew(draw, L"Step 1 of 9") && Drew(draw, L"Leave the drill"));
    Assert::IsTrue(Drew(draw, GameApp::DrillBandText(false)));
    Assert::IsTrue(flow.Step() == CommonLogic::DrillStep::Briefing);
  }
};

} // namespace GameAppTests
