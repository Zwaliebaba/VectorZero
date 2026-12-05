#include "pch.h"

#include "Client.h"
#include "DevControls.h"
#include "HostedRun.h"
#include "Order.h"
#include "RunHost.h"
#include "RunLog.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "VisitsFile.h"

#include <filesystem>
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
  client.SetRunHost(std::move(host));

  // Visits.csv, in the run folder the client read from its command line (MvpPlan 3.8).
  client.SetVisitLog([&client](const CommonLogic::VisitRecord& _record)
                     { static_cast<void>(GameApp::AppendVisit(client.Options().runFolder, _record)); });

  return client.Run(_instance, _showCommand);
}
