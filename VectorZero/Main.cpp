#include "pch.h"

#include "Client.h"
#include "DevControls.h"
#include "HostedRun.h"
#include "Order.h"
#include "RunFile.h"
#include "RunHost.h"
#include "RunMarks.h"
#include "RunLog.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Tuning.h"
#include "VisitsFile.h"
#include "WallClock.h"

#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <utility>

// VectorZero.exe runs the client and the server in one process (ADR-001). The server is the run
// the client's run host reaches (ADR-016): the seat's view and brief, its orders, a new run and
// the reveal of the truth. The client never sees the run itself.
int WINAPI wWinMain(_In_ HINSTANCE _instance, _In_opt_ HINSTANCE /*_previousInstance*/, _In_ LPWSTR /*_commandLine*/, _In_ int _showCommand)
{
  GameLogic::HostedRun run;
  GameApp::Client client;

  GameApp::RunHost host;
  host.newRun = [&run](const GameApp::NewRunRequest& _request)
  {
    // The first week, which a launch runs unless --desk asks for the desk (D138, ADR-035).
    if (_request.firstWeek)
    {
      return run.BeginFirstWeek(_request.delayScaleHundredths);
    }
    // Without a seed, the run is S4.8's test scenario of one raid.
    if (_request.raidSeed.has_value())
    {
      return run.Begin(_request.delayScaleHundredths, *_request.raidSeed, GameLogic::HostedRun::Raids::Fortnight);
    }
    return run.Begin(_request.delayScaleHundredths, GameLogic::HOSTED_RUN_SEED, GameLogic::HostedRun::Raids::OneRaid);
  };
  host.revealTruth = [&run](const std::filesystem::path& _runFolder) { return run.RevealTruth(_runFolder); };
  host.catchUp = [&run](CommonLogic::SimTime _now) { run.CatchUp(_now); };
  host.seat = [&run]()
  {
    GameApp::SeatFeed feed;
    feed.view = &run.View();
    feed.brief = &run.Brief();
    feed.location = run.SeatNow();
    feed.delayScaleHundredths = run.DelayScaleHundredths();
    return feed;
  };
  host.orders.draft = [&run](const CommonLogic::OrderRequest& _request) { return run.Draft(_request); };
  host.orders.preview = [&run](const CommonLogic::OrderRequest& _request) { return run.Preview(_request); };
  host.orders.submit = [&run](const CommonLogic::OrderRequest& _request) { return run.Submit(_request); };
  // Run.sav (MvpPlan 3.7, ADR-006 run-file frame 1): the universe's save, carried with the client's anchor
  // and marks. A file whose two delay scales differ is refused, and the run the server began with
  // goes on.
  // A Run.sav of the other scenario is kept as it is (ADR-035): its star system says which it is.
  host.keptRun = [&run](const std::filesystem::path& _runFolder)
  {
    std::optional<GameApp::RunFile> file = GameApp::RunFile::ReadFrom(GameApp::RunFile::PathIn(_runFolder));
    if (!file.has_value())
    {
      return std::wstring();
    }
    const std::optional<CommonLogic::SystemKind> saved = GameLogic::SavedSystem(std::move(file->universe));
    const bool firstWeek = run.Hosting() == GameLogic::HostedRun::Scenario::FirstWeek;
    if (!saved.has_value() || (*saved == CommonLogic::SystemKind::Valen) == firstWeek)
    {
      return std::wstring();
    }
    return std::format(L"The run saved in {} is a run of {}, and is kept as it is. This run of {} starts new and is not saved; "
                       L"give it a folder of its own with --run <folder>.",
                       _runFolder.wstring(), firstWeek ? L"the Ruler's Desk" : L"the first week",
                       firstWeek ? L"the first week" : L"the Ruler's Desk");
  };
  host.load = [&run](const std::filesystem::path& _runFolder) -> std::optional<GameApp::RunResume>
  {
    std::optional<GameApp::RunFile> file = GameApp::RunFile::ReadFrom(GameApp::RunFile::PathIn(_runFolder));
    if (!file.has_value())
    {
      return std::nullopt;
    }
    const GameApp::RunResume resumed{file->anchor, file->marks};
    if (!run.Restore(std::move(file->universe), resumed.marks.delayScaleHundredths))
    {
      return std::nullopt;
    }
    return resumed;
  };
  host.save = [&run](const std::filesystem::path& _runFolder, const GameApp::ClockAnchor& _anchor, const GameApp::RunMarks& _marks)
  {
    // Choices.csv, Events.log and Beliefs.log are brought up to date with every save (ADR-019).
    const bool logs = run.WriteLogs(_runFolder);
    return GameApp::RunFile{run.SaveBytes(), _anchor, _marks}.WriteTo(GameApp::RunFile::PathIn(_runFolder)) && logs;
  };
  // The drill (Interface.md 11, ADR-023): a run of its own, the one-raid run, held in memory beside
  // the real run and never saved, loaded, revealed or logged. The real run is not touched.
  auto drillRun = std::make_shared<std::unique_ptr<GameLogic::HostedRun>>();
  host.beginDrill = [drillRun](GameApp::RunHost& _drill)
  {
    auto fresh = std::make_unique<GameLogic::HostedRun>();
    if (!fresh->Begin(CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS, GameLogic::HOSTED_RUN_SEED, GameLogic::HostedRun::Raids::Drill))
    {
      return false;
    }
    *drillRun = std::move(fresh);
    GameLogic::HostedRun& drill = **drillRun;
    _drill = {};
    _drill.catchUp = [&drill](CommonLogic::SimTime _now) { drill.CatchUp(_now); };
    _drill.seat = [&drill]()
    {
      GameApp::SeatFeed feed;
      feed.view = &drill.View();
      feed.brief = &drill.Brief();
      feed.location = drill.SeatNow();
      feed.now = drill.Now();
      feed.delayScaleHundredths = drill.DelayScaleHundredths();
      return feed;
    };
    _drill.orders.draft = [&drill](const CommonLogic::OrderRequest& _request) { return drill.Draft(_request); };
    _drill.orders.preview = [&drill](const CommonLogic::OrderRequest& _request) { return drill.Preview(_request); };
    _drill.orders.submit = [&drill](const CommonLogic::OrderRequest& _request) { return drill.Submit(_request); };
    return true;
  };
  client.SetRunHost(std::move(host));

  // Visits.csv, in the run folder the client read from its command line (MvpPlan 3.8).
  client.SetVisitLog([&client](const CommonLogic::VisitRecord& _record)
                     { static_cast<void>(GameApp::AppendVisit(client.Options().runFolder, _record)); });

  return client.Run(_instance, _showCommand);
}
