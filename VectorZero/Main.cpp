#include "pch.h"

#include "Client.h"
#include "DevControls.h"
#include "HostedRun.h"
#include "MapUse.h"
#include "Order.h"
#include "RunFile.h"
#include "RunHost.h"
#include "RunMarks.h"
#include "RunLog.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "StartupTimeline.h"
#include "VisitsFile.h"
#include "WallClock.h"

#include <cstdint>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <utility>

// VectorZero.exe runs the client and the server in one process (ADR-001). The server is the run
// the client's run host reaches (ADR-016): the seat's view and brief, its orders, a new run and
// the reveal of the truth. The client never sees the run itself.
int WINAPI wWinMain(_In_ HINSTANCE _instance, _In_opt_ HINSTANCE /*_previousInstance*/, _In_ LPWSTR /*_commandLine*/, _In_ int _showCommand)
{
  // The launch's timeline begins at the process's creation (ADR-081); this is where its own code begins.
  const double enteredMilliseconds = NeuronClient::StartupTimeline::SinceProcessStart();
  GameLogic::HostedRun run;
  GameApp::Client client;
  client.Startup().MarkAt(L"wWinMain", enteredMilliseconds);
  client.Startup().Mark(L"server and client made");

  GameApp::RunHost host;
  // A new run is a new first week (D138); the Ruler's Desk was retired with its screens (SA.9).
  host.newRun = [&run](const GameApp::NewRunRequest& _request) { return run.BeginFirstWeek(_request.delayScaleHundredths); };
  host.revealTruth = [&run](const std::filesystem::path& _runFolder) { return run.RevealTruth(_runFolder); };
  host.catchUp = [&run, &client, first = true](CommonLogic::SimTime _now) mutable
  {
    if (!first)
    {
      run.CatchUp(_now);
      return;
    }
    // The first catch-up, a resumed run's across the time it was away, before its first frame: in the launch's timeline,
    // with the sim time it covered (ADR-081).
    first = false;
    const CommonLogic::SimTime from = run.Now();
    const std::uint64_t firedBefore = run.EventsFired();
    run.CatchUp(_now);
    client.Startup().Mark(L"first catch-up");
    client.Startup().AddFigure(L"sim time caught up", (run.Now() - from).InHours(), L"h");
    client.Startup().AddFigure(L"events fired", static_cast<double>(run.EventsFired() - firedBefore), L"events");
  };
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
  host.orders.submit = [&run](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin _origin)
  { return run.Submit(_request, _origin); };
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
    if (!saved.has_value() || CommonLogic::IsValen(*saved) == firstWeek)
    {
      return std::wstring();
    }
    return std::format(L"The run saved in {} is a run of {}, and is kept as it is. This run of {} starts new and is not saved; "
                       L"give it a folder of its own with --run <folder>.",
                       _runFolder.wstring(), firstWeek ? L"the Ruler's Desk" : L"the first week",
                       firstWeek ? L"the first week" : L"the Ruler's Desk");
  };
  host.load = [&run, &client](const std::filesystem::path& _runFolder) -> std::optional<GameApp::RunResume>
  {
    std::optional<GameApp::RunFile> file = GameApp::RunFile::ReadFrom(GameApp::RunFile::PathIn(_runFolder));
    client.Startup().Mark(L"Run.sav read");
    if (!file.has_value())
    {
      return std::nullopt;
    }
    GameApp::RunResume resumed{file->anchor, file->marks};
    if (!run.Restore(std::move(file->universe), resumed.marks.delayScaleHundredths))
    {
      return std::nullopt;
    }
    client.Startup().Mark(L"run restored");
    // A stage-A save lifted into B's build resumes where it was saved, not weeks on, and the pause
    // between the builds is logged (D155, SB.2).
    if (run.RestoredFromStageA())
    {
      const std::int64_t wallNow = GameApp::WallClock::WallNow();
      const std::int64_t pausedFrom = resumed.anchor.WallAt(run.Now());
      run.NoteMilestone(GameApp::BuildPause(resumed.anchor, run.Now(), wallNow, GameApp::WallClock::UtcOffsetMinutesAt(pausedFrom),
                                            GameApp::WallClock::UtcOffsetMinutesAt(wallNow)));
      resumed.anchor = GameApp::ResumeWhereSaved(resumed.anchor, run.Now(), wallNow);
    }
    return resumed;
  };
  host.save = [&run](const std::filesystem::path& _runFolder, const GameApp::ClockAnchor& _anchor, const GameApp::RunMarks& _marks)
  {
    // Choices.csv, Events.log and Beliefs.log are brought up to date with every save (ADR-019).
    const bool logs = run.WriteLogs(_runFolder);
    return GameApp::RunFile{run.SaveBytes(), _anchor, _marks}.WriteTo(GameApp::RunFile::PathIn(_runFolder)) && logs;
  };
  client.SetRunHost(std::move(host));

  // Visits.csv, in the run folder the client read from its command line (MvpPlan 3.8).
  // Its clock is the run's, as the top bar reads it (ADR-038).
  client.SetVisitLog(
    [&client, &run](const CommonLogic::VisitRecord& _record) {
      static_cast<void>(GameApp::AppendVisit(client.Options().runFolder, _record, CommonLogic::RunStartSinceMonday(run.Brief().system)));
    });
  // MapUse.csv beside it, a row a visit: the system map's time on screen and the cards opened (D225).
  client.SetMapUseLog(
    [&client, &run](CommonLogic::SimTime _start, const GameApp::MapUse& _use)
    {
      static_cast<void>(
        GameApp::AppendMapUse(client.Options().runFolder, _start, _use, CommonLogic::RunStartSinceMonday(run.Brief().system)));
    });

  return client.Run(_instance, _showCommand);
}
