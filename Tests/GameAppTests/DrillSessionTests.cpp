#include "pch.h"

#include "Arden.h"
#include "Drill.h"
#include "DrillSession.h"
#include "DrawList.h"
#include "PlaceView.h"
#include "RunHost.h"
#include "RunMarks.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"
#include "WallClock.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::DrillSession;
using GameApp::RunHost;

namespace GameAppTests
{

namespace
{

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// The value _value holds; the test fails when it holds none.
template <typename T> [[nodiscard]] const T& Held(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("Expected a value.");
  }
  return *_value;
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

  /// A host that reaches everything, the run folder included, as the real run's does.
  [[nodiscard]] RunHost FullHost()
  {
    RunHost host;
    host.catchUp = [this](CommonLogic::SimTime _now) { m_caughtUpTo = _now; };
    host.seat = [this]()
    {
      GameApp::SeatFeed feed;
      feed.view = &m_view;
      feed.brief = &m_brief;
      feed.location = m_seat;
      return feed;
    };
    host.newRun = [](const GameApp::NewRunRequest&) { return true; };
    host.revealTruth = [](const std::filesystem::path&) { return true; };
    host.load = [](const std::filesystem::path&) -> std::optional<GameApp::RunResume> { return std::nullopt; };
    host.save = [this](const std::filesystem::path&, const GameApp::ClockAnchor&, const GameApp::RunMarks&)
    {
      ++m_saves;
      return true;
    };
    return host;
  }

  [[nodiscard]] const CommonLogic::StarSystem& Arden() const noexcept
  {
    return m_arden;
  }
  [[nodiscard]] int Saves() const noexcept
  {
    return m_saves;
  }

private:
  CommonLogic::StarSystem m_arden;
  CommonLogic::PlaceView m_view;
  CommonLogic::SeatBrief m_brief;
  CommonLogic::SeatLocation m_seat;
  CommonLogic::SimTime m_caughtUpTo;
  int m_saves = 0;
};

} // namespace

// MvpPlan S4.18 and ADR-023: the drill as the client runs it.
TEST_CLASS(DrillSessionTests)
{
public:
  TEST_METHOD(TheDrillsHostReachesNothingOnDisk)
  {
    FakeDrillRun drill;
    const RunHost host = GameApp::DrillHostOf(drill.FullHost());
    Assert::IsTrue(static_cast<bool>(host.seat) && static_cast<bool>(host.catchUp));
    Assert::IsFalse(static_cast<bool>(host.save) || static_cast<bool>(host.load) || static_cast<bool>(host.revealTruth) ||
                    static_cast<bool>(host.newRun) || static_cast<bool>(host.beginDrill));
  }

  TEST_METHOD(ADrillBeginsThroughTheRealHostAndNeverSavesIt)
  {
    FakeDrillRun real;
    FakeDrillRun drillRun;
    RunHost host = real.FullHost();
    DrillSession session;
    Assert::IsFalse(session.Begin(RunHost{}), L"no drill without a host that can begin one");
    Assert::IsFalse(session.Active());

    host.beginDrill = [&drillRun](RunHost& _drill)
    {
      _drill = drillRun.FullHost();
      return true;
    };
    Assert::IsTrue(session.Begin(host));
    Assert::IsTrue(session.Active());
    Assert::IsFalse(static_cast<bool>(session.Host().save), L"the drill's own host does not save");

    const std::optional<GameApp::DrillCoach> first = session.Coach(drillRun.Arden());
    Assert::IsTrue(Held(first).next && Held(first).stepOf == L"Step 1 of 9");
    Assert::AreEqual(std::wstring(L"This is your Briefing."), Held(first).title);

    CommonLogic::DrillEvents next;
    next.next = true;
    Assert::IsTrue(session.Update(next));
    const std::optional<GameApp::DrillCoach> second = session.Coach(drillRun.Arden());
    Assert::IsTrue(Held(second).text.find(L"from Home") != std::wstring::npos);

    session.End();
    Assert::IsFalse(session.Active());
    Assert::AreEqual(0, real.Saves());
    Assert::AreEqual(0, drillRun.Saves());
  }

  TEST_METHOD(TheDrillIsOfferedUntilItIsSkippedOrPlayed)
  {
    using GameApp::DrillState;
    GameApp::DrillOffer first(true, DrillState::Unseen);
    Assert::IsTrue(first.Offered() && first.State() == DrillState::Offered);
    first.Skip();
    Assert::IsFalse(first.Offered());
    Assert::IsTrue(first.State() == DrillState::Skipped);

    Assert::IsFalse(GameApp::DrillOffer(false, DrillState::Unseen).Offered(), L"a run from before the drill is not offered it");
    Assert::IsTrue(GameApp::DrillOffer(false, DrillState::Offered).Offered(), L"offered and left: offered again");
    Assert::IsFalse(GameApp::DrillOffer(true, DrillState::Skipped).Offered());

    GameApp::DrillOffer played(false, DrillState::Offered);
    played.Take();
    Assert::IsTrue(played.State() == DrillState::Offered, L"begun is not yet done");
    played.Finish();
    Assert::IsTrue(played.State() == DrillState::Done);
  }

  // ADR-023: the drill's state is a file of its own; nothing else in the run folder is written.
  TEST_METHOD(TheDrillsStateIsKeptInItsOwnFile)
  {
    using GameApp::DrillState;
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / L"VectorZeroDrillStateTests";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    Assert::IsTrue(GameApp::ReadDrillState(folder) == DrillState::Unseen);
    for (const DrillState state : {DrillState::Offered, DrillState::Skipped, DrillState::Done})
    {
      Assert::IsTrue(GameApp::WriteDrillState(folder, state));
      Assert::IsTrue(GameApp::ReadDrillState(folder) == state);
    }
    Assert::AreEqual(std::size_t{1}, static_cast<std::size_t>(
                                       std::distance(std::filesystem::directory_iterator(folder), std::filesystem::directory_iterator())));
    {
      std::ofstream garbage(folder / GameApp::DRILL_FILE_NAME, std::ios::binary | std::ios::trunc);
      garbage << "later";
    }
    Assert::IsTrue(GameApp::ReadDrillState(folder) == DrillState::Unseen);
    std::filesystem::remove_all(folder);
  }

  TEST_METHOD(EveryDrillScreenCarriesTheBand)
  {
    Assert::AreEqual(std::wstring(L"DRILL · nothing here is real · clock paused"), GameApp::DrillBandText(false));
    Assert::AreEqual(std::wstring(L"DRILL · nothing here is real · clock running"), GameApp::DrillBandText(true));

    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    ui.Begin({{2'750.0f, 1'830.0f}, {10.0, true}, {}}, draw);
    GameApp::ShowDrillBand(ui, {0.0f, 0.0f, 2'750.0f, GameApp::DrillBandHeight(ui)}, false);
    ui.End();
    Assert::IsTrue(std::ranges::any_of(draw.Texts(), [](const NeuronClient::TextItem& _item)
                                       { return _item.text == L"DRILL · nothing here is real · clock paused"; }));
    Assert::IsFalse(draw.Shapes().empty());
  }
};

} // namespace GameAppTests
