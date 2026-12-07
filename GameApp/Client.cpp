#include "pch.h"

#include "Client.h"

#include "Arden.h"
#include "Hints.h"
#include "Monitor.h"
#include "OpportunityRail.h"
#include "RaidRail.h"
#include "RunFile.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Tuning.h"

#include <shellapi.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace GameApp
{

namespace
{

constexpr const wchar_t* WINDOW_TITLE = L"Vector:Zero";
constexpr std::uint32_t INITIAL_WIDTH_DIPS = 1280;
constexpr std::uint32_t INITIAL_HEIGHT_DIPS = 800;

constexpr int EXIT_OK = 0;
constexpr int EXIT_STARTUP_FAILED = 1;
constexpr int EXIT_DEVICE_LOST = 2;

/// The key that opens the developer controls, behind --dev.
constexpr std::uint8_t DEVELOPER_KEY_DIGIT = 9;

/// However fast sim time runs, the seat screens are drawn no more often than this.
constexpr double SEAT_FRAME_FLOOR_SECONDS = 0.1;

/// The command line and %LOCALAPPDATA%, read through Windows and handed to ParseLaunchOptions.
[[nodiscard]] LaunchParse ReadLaunchOptions()
{
  std::vector<std::wstring> arguments;
  int count = 0;
  LPWSTR* const argv = CommandLineToArgvW(GetCommandLineW(), &count);
  if (argv == nullptr)
  {
    LaunchParse failed;
    failed.error = L"The command line could not be read.";
    return failed;
  }
  // The first is the program's own name.
  for (int index = 1; index < count; ++index)
  {
    arguments.emplace_back(argv[index]);
  }
  LocalFree(static_cast<HLOCAL>(argv));

  std::wstring localAppData;
  const DWORD needed = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
  if (needed > 1)
  {
    localAppData.resize(needed);
    const DWORD written = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData.data(), needed);
    localAppData.resize(written < needed ? written : 0);
  }
  return ParseLaunchOptions(arguments, localAppData);
}

} // namespace

Client::Client()
  : m_ui([this](std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidthPixels)
         { return m_text.Measure(_text, _style, _maxWidthPixels); }),
    m_arden(CommonLogic::MakeArden()),
    m_system(CommonLogic::MakeArden())
{
}

int Client::Run(HINSTANCE _instance, int _showCommand)
{
  const LaunchParse launch = ReadLaunchOptions();
  if (!launch.options.has_value())
  {
    MessageBoxW(nullptr, launch.error.c_str(), WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }
  m_options = *launch.options;
  m_dev = DevControls(m_options.dev);
  std::error_code folderError;
  std::filesystem::create_directories(m_options.runFolder, folderError);
  if (folderError)
  {
    const std::wstring message = std::format(L"The run folder {} could not be made.", m_options.runFolder.wstring());
    MessageBoxW(nullptr, message.c_str(), WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }

  // The launch runs the first week, not the Ruler's Desk the server began with, unless --desk asks
  // for the desk (D138, ADR-035).
  if (!m_options.desk && m_runHost.newRun)
  {
    NewRunRequest firstWeek;
    firstWeek.firstWeek = true;
    if (!m_runHost.newRun(firstWeek))
    {
      MessageBoxW(nullptr, L"The first week could not be built.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
      return EXIT_STARTUP_FAILED;
    }
  }

  // The run saved in the folder, if the server accepts it; otherwise the run the server began with
  // goes on, from the clock this client started. A run of the other scenario is kept as it is: this
  // run is neither saved over it nor logged beside it, and the player is told so (ADR-035).
  const std::wstring kept = m_runHost.keptRun ? m_runHost.keptRun(m_options.runFolder) : std::wstring();
  bool resumedRun = false;
  if (kept.empty() && m_runHost.load)
  {
    if (const std::optional<RunResume> resumed = m_runHost.load(m_options.runFolder); resumed.has_value())
    {
      m_clock.Anchor() = resumed->anchor;
      m_marks = resumed->marks;
      resumedRun = true;
    }
    else
    {
      // A run this build cannot read is set aside before the new run's first save, never written
      // over (ADR-006): another format, a damaged file, or a delay scale that disagrees.
      static_cast<void>(SetAsideUnreadableRun(m_options.runFolder));
    }
  }
  if (kept.empty())
  {
    m_savePolicy.emplace(WallClock::WallNow());
  }
  else
  {
    MessageBoxW(nullptr, kept.c_str(), WINDOW_TITLE, MB_OK | MB_ICONINFORMATION);
  }
  // The drill is offered at a launch with no saved run, until it is skipped or played (ADR-023). It
  // is the Ruler's Desk's, and only --desk offers it.
  m_drill.Start(!resumedRun && m_options.desk, m_options.runFolder);
  m_seat.SetHints(ReadSeenHints(m_options.runFolder));
  if (!m_options.desk)
  {
    OpenBase();
  }

  // The game opens borderless full screen (ADR-002); F11, Alt+Enter and the workbench's button
  // give a window of this size.
  const NeuronClient::Window::Desc windowDesc = {WINDOW_TITLE, INITIAL_WIDTH_DIPS, INITIAL_HEIGHT_DIPS, true};
  if (!m_window.Create(_instance, windowDesc, _showCommand))
  {
    MessageBoxW(nullptr, L"The window could not be created.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }

  if (!m_device.Create(m_options.software) ||
      !m_swapChain.Create(m_device, m_window.Handle(), m_window.ClientWidthPixels(), m_window.ClientHeightPixels()) ||
      !m_renderer.Create(m_device))
  {
    MessageBoxW(m_window.Handle(), L"No Direct3D 12 device could be created on this machine.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return Finish(EXIT_STARTUP_FAILED);
  }
  if (!m_text.Create())
  {
    MessageBoxW(m_window.Handle(), L"DirectWrite could not be started.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return Finish(EXIT_STARTUP_FAILED);
  }
  RefreshMetrics();

  // Draw only when something changed. A window that is left alone costs the GPU nothing.
  while (m_window.WaitAndDispatch())
  {
    // While a drill runs, the real run is paused: neither caught up, saved nor visited (ADR-023).
    if (m_runHost.catchUp && !m_drill.RealRunPaused())
    {
      m_runHost.catchUp(m_clock.Now());
    }
    ObserveAttention();
    if (m_window.TakeMonitorChange())
    {
      RefreshMetrics();
    }

    std::uint32_t widthPixels = 0;
    std::uint32_t heightPixels = 0;
    if (m_window.TakeResize(widthPixels, heightPixels) && !m_swapChain.Resize(widthPixels, heightPixels) && m_device.IsLost())
    {
      ReportDeviceLost();
      return Finish(EXIT_DEVICE_LOST);
    }

    if (m_window.TakeRedrawRequest() && !Redraw())
    {
      ReportDeviceLost();
      return Finish(EXIT_DEVICE_LOST);
    }

    m_visits.Tick(MomentNow());
    PassOnVisits();
    // A visit has ended when its questions open, not when they are answered (MvpPlan 3.7).
    const bool asking = m_visits.Asking().has_value();
    if (asking && !m_askingSeen && m_savePolicy.has_value())
    {
      m_savePolicy->VisitEnded();
    }
    m_askingSeen = asking;
    SaveIfDue();
    ScheduleWake();
  }

  return Finish(EXIT_OK);
}

bool Client::Redraw()
{
  const std::vector<NeuronClient::InputEvent> input = m_window.TakeInput();
  m_frameDueWallMilliseconds.reset();
  // A tap that answers the questions of a visit that has ended begins no new visit.
  if (!input.empty() && !m_visits.Asking().has_value() && !m_drill.RealRunPaused())
  {
    m_visits.Activity(MomentNow());
  }
  if (m_window.IsMinimized())
  {
    return true;
  }

  // The frame's own cost, for the workbench; this is a measurement, not the game's time.
  const auto started = std::chrono::steady_clock::now();
  const NeuronClient::Size viewport = {static_cast<float>(m_window.ClientWidthPixels()), static_cast<float>(m_window.ClientHeightPixels())};

  m_text.NextFrame();
  m_draw.Clear();
  m_ui.Begin({viewport, m_metrics, input}, m_draw);
  WorkbenchResult result;
  if (m_runHost.seat && m_drill.RealRunPaused())
  {
    // A drill under way comes first: the questions of the real visit it interrupted wait for it.
    ShowDrill(input);
    result.toggleFullScreen = std::exchange(m_toggleFullScreen, false);
  }
  else if (m_visits.Asking().has_value())
  {
    // The end of a visit asks its two questions before anything else is shown (MvpPlan 3.8).
    m_questions.Show(m_ui, m_ui.Bounds(), m_visits, m_doneSheet);
    PassOnVisits();
  }
  else if (m_dev.Enabled() && m_devOpen)
  {
    ShowDeveloperControls();
  }
  else
  {
    if (m_dev.Enabled() && m_ui.NumberPressed() == DEVELOPER_KEY_DIGIT)
    {
      m_devOpen = true;
      m_window.RequestRedraw();
    }
    if (m_baseOpen)
    {
      const double simSeconds = ShowBase();
      result.redrawAfterSeconds = std::max(SEAT_FRAME_FLOOR_SECONDS, simSeconds / static_cast<double>(m_clock.Anchor().SpeedFactor()));
    }
    else if (m_runHost.seat && m_drill.Shown() != DrillShown::None)
    {
      ShowDrill(input);
      result.toggleFullScreen = std::exchange(m_toggleFullScreen, false);
    }
    else if (m_runHost.seat)
    {
      const std::optional<double> mapSimSeconds = ShowSeat();
      result.toggleFullScreen = std::exchange(m_toggleFullScreen, false);
      // The seat's clock reads to the minute: the next frame is due when it turns over, or sooner
      // when something on the map moves half a pixel first.
      const std::int64_t simMilliseconds = m_clock.Now().InMilliseconds();
      const std::int64_t toNextMinute = CommonLogic::MILLISECONDS_PER_MINUTE -
                                        ((simMilliseconds % CommonLogic::MILLISECONDS_PER_MINUTE) + CommonLogic::MILLISECONDS_PER_MINUTE) %
                                          CommonLogic::MILLISECONDS_PER_MINUTE;
      const double simSeconds =
        std::min(static_cast<double>(toNextMinute) / 1000.0, mapSimSeconds.value_or(std::numeric_limits<double>::max()));
      result.redrawAfterSeconds = std::max(SEAT_FRAME_FLOOR_SECONDS, simSeconds / static_cast<double>(m_clock.Anchor().SpeedFactor()));
    }
    else
    {
      result = m_workbench.Show(m_ui, m_stats, m_clock.Now(), m_window.IsFullScreen());
    }
  }
  m_ui.End();

  NeuronClient::FrameTarget frame;
  const NeuronClient::FrameResult begun = m_swapChain.BeginFrame(m_ui.Colors().background, frame);
  if (begun == NeuronClient::FrameResult::DeviceLost)
  {
    return false;
  }
  if (begun == NeuronClient::FrameResult::Presented)
  {
    // A frame whose upload memory could not be had is presented as the clear colour alone.
    static_cast<void>(m_renderer.Record(frame, m_draw, m_text));
    if (m_swapChain.EndFrame() == NeuronClient::FrameResult::DeviceLost)
    {
      return false;
    }
  }

  m_stats.cpuMilliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  m_stats.gpuMilliseconds = m_swapChain.LastGpuMilliseconds();
  m_stats.glyphs = m_renderer.LastGlyphCount();
  const std::wstring line = std::format(
    L"Vector:Zero frame: CPU {:.3f} ms, GPU {} ms, {} glyphs\n", m_stats.cpuMilliseconds,
    m_stats.gpuMilliseconds.has_value() ? std::format(L"{:.3f}", *m_stats.gpuMilliseconds) : std::wstring(L"-"), m_stats.glyphs);
  OutputDebugStringW(line.c_str());

  if (result.toggleFullScreen)
  {
    m_window.ToggleFullScreen();
  }
  if (m_ui.WantsAnotherFrame())
  {
    m_window.RequestRedraw();
  }
  else if (result.redrawAfterSeconds.has_value())
  {
    m_frameDueWallMilliseconds = WallClock::WallNow() + static_cast<std::int64_t>(std::llround(*result.redrawAfterSeconds * 1000.0));
  }
  return true;
}

Moment Client::MomentNow() const noexcept
{
  const std::int64_t wall = WallClock::WallNow();
  return {wall, m_clock.SimAt(wall)};
}

void Client::ObserveAttention()
{
  const bool attending = m_window.IsFocused() && !m_window.IsMinimized();
  if (attending == m_attending)
  {
    return;
  }
  m_attending = attending;
  if (m_drill.RealRunPaused())
  {
    // A drill's attention is not a visit of the real run; LeaveDrill takes it up again.
    return;
  }
  if (attending)
  {
    m_visits.Attend(MomentNow());
  }
  else
  {
    m_visits.Leave(MomentNow());
  }
  m_window.RequestRedraw();
}

void Client::ShowDeveloperControls()
{
  const DevAction action = m_devScreen.Show(m_ui, m_ui.Bounds(), m_clock.Anchor().SpeedFactor(), m_marks, m_clock.Now(), m_devStatus);
  const std::int64_t wall = WallClock::WallNow();
  if (action.speedFactor.has_value() && m_dev.SetSpeed(*action.speedFactor, wall, m_clock.Anchor(), m_marks))
  {
    m_devStatus = std::format(L"Sim time now runs at ×{}.", *action.speedFactor);
  }
  if (action.jump.has_value() && m_dev.JumpAhead(*action.jump, wall, m_clock.Anchor(), m_marks))
  {
    m_devStatus = L"Sim time jumped ahead.";
  }
  if (action.newRun.has_value())
  {
    // A new run is a new first week, unless the launch is --desk's (D138, ADR-035).
    NewRunRequest request = *action.newRun;
    request.firstWeek = !m_options.desk;
    if (!m_runHost.newRun)
    {
      m_devStatus = L"This build has no server to start a run in.";
    }
    else if (m_runHost.newRun(request) && m_dev.BeginRun(request, wall, m_clock.Anchor(), m_marks))
    {
      m_devStatus = L"A new run began.";
      m_lastVisitEnd.reset();
      m_visits.ForgetLast();
    }
    else
    {
      m_devStatus = L"The server did not start the run.";
    }
  }
  if (action.revealTruth)
  {
    // The server writes the truth beside Events.log; the client reads none of it (ADR-015).
    if (!m_runHost.revealTruth)
    {
      m_devStatus = L"This build has no server to ask for the truth.";
    }
    else if (m_runHost.revealTruth(m_options.runFolder) && m_dev.RevealTruth(m_marks))
    {
      m_devStatus = std::format(L"The truth at {} was written to the run folder. This run no longer counts.", DayClockText(m_clock.Now()));
    }
    else
    {
      m_devStatus = L"The truth could not be written to the run folder.";
    }
  }
  if (action.openBase)
  {
    OpenBase();
    m_devOpen = false;
  }
  if (action.close)
  {
    m_devOpen = false;
  }
  if (action.speedFactor.has_value() || action.jump.has_value() || action.newRun.has_value() || action.revealTruth || action.close ||
      action.openBase)
  {
    m_window.RequestRedraw();
  }
}

const CommonLogic::StarSystem& Client::SystemOf(const SeatFeed& _feed)
{
  // The map follows the run: the system its brief names, made once when it changes (ADR-035).
  const CommonLogic::SystemKind kind = _feed.brief != nullptr ? _feed.brief->system : CommonLogic::SystemKind::Arden;
  if (kind != m_systemKind)
  {
    m_system = CommonLogic::MakeSystem(kind);
    m_systemKind = kind;
  }
  return m_system;
}

void Client::OpenBase()
{
  // The fixture stands in only for the dev page's base view over the Ruler's Desk, which has no
  // outpost; the first week's launch reads its own (ADR-035).
  m_baseFixture.reset();
  if (m_options.desk)
  {
    m_baseFixture.emplace(BaseFixture::Moment::Start);
    m_baseOffset = m_baseFixture->Now() - m_clock.Now();
  }
  m_base = BaseScreen{};
  // In the first week the base view is the only screen: the seat screens are the developer's (D138,
  // ADR-035).
  m_base.OfferBriefing(m_options.desk || m_dev.Enabled());
  m_baseOpen = true;
}

double Client::ShowBase()
{
  // The seat's own outpost when its view has heard of one (ADR-034): what it was told, and its orders
  // through the run host. The fixture otherwise, until SA.4 places an outpost in the run.
  const SeatFeed seat = m_runHost.seat ? m_runHost.seat() : SeatFeed{};
  BaseSnapshot snapshot;
  BaseOrders orders;
  if (seat.view != nullptr && !seat.view->Outposts().empty())
  {
    const CommonLogic::OutpostReading& reading = seat.view->Outposts().front();
    const CommonLogic::StarSystem& system = SystemOf(seat);
    std::wstring place = L"Outpost";
    std::wstring placeLine = L"Home base";
    if (reading.report.body.index < system.BodyCount())
    {
      const CommonLogic::Body& body = system.BodyAt(reading.report.body);
      place = Widen(body.name);
      placeLine = std::format(L"Home base · {}", Widen(system.GroupAt(body.group).name));
    }
    // The first week starts at FIRST_WEEK_START_HOUR on its first day, the Ruler's Desk at 07:00.
    const CommonLogic::SimDuration start = CommonLogic::SimDuration::Hours(
      seat.brief != nullptr && seat.brief->system == CommonLogic::SystemKind::Valen ? CommonLogic::FIRST_WEEK_START_HOUR : RUN_START_HOUR);
    m_baseFeed.SetNames({place, placeLine, {}, start});
    m_baseFeed.Read(reading.report, reading.received);
    m_baseFeed.ReadOrders(seat.view->Orders());
    snapshot = m_baseFeed.Snapshot(m_clock.Now());
    orders = m_baseFeed.Orders(m_runHost.orders, m_clock.Now());
    // The rail's threats and answers, from the seat's Briefing (ADR-036).
    SeatFeed briefed = seat;
    briefed.system = &system;
    briefed.now = m_clock.Now();
    std::vector<RailItem> raids = RaidRailItems(briefed, start);
    snapshot.rail.insert(snapshot.rail.end(), std::make_move_iterator(raids.begin()), std::make_move_iterator(raids.end()));
    AddAnswerOrders(orders, briefed, m_runHost.orders, start);
    // The opportunities the seat has heard of (D120, ADR-033).
    std::vector<RailItem> offers = OpportunityRailItems(briefed);
    snapshot.rail.insert(snapshot.rail.end(), std::make_move_iterator(offers.begin()), std::make_move_iterator(offers.end()));
    AddOpportunityOrders(orders, briefed, m_runHost.orders, start);
  }
  else if (m_baseFixture.has_value())
  {
    BaseFixture& fixture = *m_baseFixture;
    fixture.AdvanceTo(m_clock.Now() + m_baseOffset);
    snapshot = fixture.Snapshot();
    orders = fixture.Orders();
  }
  else
  {
    m_baseOpen = false;
    return 0.0;
  }
  const BaseScreenResult result = m_base.Show(m_ui, m_ui.Bounds(), snapshot, orders);
  if (result.close)
  {
    m_baseOpen = false;
  }
  if (result.close || result.queued)
  {
    m_window.RequestRedraw();
  }
  // The clock reads to the minute, and a build's arc moves with it: the next frame is due when the
  // fixture's minute turns over.
  const std::int64_t milliseconds = snapshot.now.InMilliseconds();
  const std::int64_t toNextMinute =
    CommonLogic::MILLISECONDS_PER_MINUTE -
    ((milliseconds % CommonLogic::MILLISECONDS_PER_MINUTE) + CommonLogic::MILLISECONDS_PER_MINUTE) % CommonLogic::MILLISECONDS_PER_MINUTE;
  return static_cast<double>(toNextMinute) / 1000.0;
}

std::optional<double> Client::ShowSeat()
{
  SeatFeed feed = m_runHost.seat();
  feed.system = &SystemOf(feed);
  feed.now = m_clock.Now();
  if (const std::optional<Moment>& last = m_visits.LastStart(); last.has_value() && last->sim <= feed.now)
  {
    feed.lastVisit = last->sim;
  }
  const SeatScreensResult result = m_seat.Show(m_ui, feed, m_runHost.orders, m_dev.Enabled(), m_window.IsFullScreen());
  m_counts.entriesShown += result.entriesShown;
  m_counts.actionsTaken += result.actionsTaken;
  m_counts.expectedOpenedWithNothingToDecide = m_counts.expectedOpenedWithNothingToDecide || result.expectedOpenedWithNothingToDecide;
  if (result.endVisit)
  {
    m_visits.EndNow(MomentNow());
    m_doneSheet = result.doneSheet;
  }
  if (result.hintsChanged)
  {
    // Remembered per player in the run folder, not in Run.sav (Interface.md 10.2, ADR-024).
    static_cast<void>(WriteSeenHints(m_options.runFolder, m_seat.Hints()));
  }
  if (result.openDeveloper && m_dev.Enabled())
  {
    m_devOpen = true;
  }
  m_toggleFullScreen = result.toggleFullScreen;
  if (result.endVisit || result.openDeveloper)
  {
    m_window.RequestRedraw();
  }
  if (result.runDrill)
  {
    BeginDrill();
  }
  return result.redrawAfterSimSeconds;
}

void Client::ShowDrill(const std::vector<NeuronClient::InputEvent>& _input)
{
  const NeuronClient::Rect bounds = m_ui.Bounds();
  switch (m_drill.Shown())
  {
  case DrillShown::None:
    return;
  case DrillShown::Offer:
    if (const DrillChoice choice = ShowDrillOffer(m_ui, bounds); choice == DrillChoice::Primary)
    {
      BeginDrill();
    }
    else if (choice == DrillChoice::Secondary)
    {
      m_drill.Skip();
    }
    return;
  case DrillShown::Finished:
    if (const DrillChoice choice = ShowDrillEnd(m_ui, bounds); choice == DrillChoice::Primary)
    {
      LeaveDrill();
    }
    else if (choice == DrillChoice::Secondary)
    {
      BeginDrill();
    }
    return;
  case DrillShown::Running:
    break;
  }

  SeatScreens& drillSeat = m_drillSeat.has_value() ? *m_drillSeat : m_drillSeat.emplace();
  for (const NeuronClient::InputEvent& event : _input)
  {
    if (event.kind == NeuronClient::InputKind::Press || event.kind == NeuronClient::InputKind::Tap)
    {
      m_drill.Touched(event.position);
    }
  }
  const NeuronClient::Rect band = {bounds.left, bounds.top, bounds.right, bounds.top + DrillBandHeight(m_ui)};
  drillSeat.ReserveTop(band.Height());
  // The drill's run on the real screens, through the drill's own host: nothing of it reaches the
  // real run, its visit counts, its hints or its developer page.
  const SeatScreensResult seen =
    drillSeat.Show(m_ui, m_drill.Session().Feed(m_arden), m_drill.Session().Host().orders, false, m_window.IsFullScreen());
  m_toggleFullScreen = seen.toggleFullScreen;
  // The coach mark points at what the screens drew for its step in this frame, or at the band.
  std::optional<NeuronClient::Rect> target;
  if (const std::optional<CommonLogic::DrillStep> step = m_drill.Step(); step.has_value())
  {
    target = seen.drillTargets[static_cast<std::size_t>(*step)];
  }
  m_drill.Aim(target);
  CommonLogic::DrillEvents events = ShowDrillCoach(m_ui, m_drill, m_arden, target, band);
  events.raidCardOpened = seen.raidCardOpened;
  events.siegeReportOpened = seen.siegeReportOpened;
  events.visitEnded = seen.endVisit;
  const bool leave = ShowDrillBandWithLeave(m_ui, band);
  if (leave)
  {
    LeaveDrill();
  }
  else if (seen.runDrill)
  {
    BeginDrill();
  }
  else if (m_drill.Update(events))
  {
    m_window.RequestRedraw();
  }
}

void Client::BeginDrill()
{
  const bool wasPaused = m_drill.RealRunPaused();
  if (!wasPaused)
  {
    // The real visit stops here; what the player does in the drill is not part of it.
    m_visits.Leave(MomentNow());
  }
  if (m_drill.Begin(m_runHost, m_clock.Anchor(), WallClock::WallNow()))
  {
    // The drill's hints are its coach marks: the first-encounter hints stay the real run's.
    SeenHints allSeen;
    for (std::size_t index = 0; index < HINT_COUNT; ++index)
    {
      allSeen.MarkSeen(static_cast<Hint>(index));
    }
    m_drillSeat.emplace().SetHints(allSeen);
  }
  else if (!wasPaused && m_attending)
  {
    m_visits.Attend(MomentNow());
  }
  m_window.RequestRedraw();
}

void Client::LeaveDrill()
{
  m_drill.Leave(m_clock.Anchor(), WallClock::WallNow());
  m_drillSeat.reset();
  if (m_attending)
  {
    m_visits.Attend(MomentNow());
  }
  m_window.RequestRedraw();
}

void Client::PassOnVisits()
{
  for (const Visit& visit : m_visits.TakeFinished())
  {
    VisitCounts counts = std::exchange(m_counts, VisitCounts{});
    if (m_runHost.seat)
    {
      const SeatFeed feed = m_runHost.seat();
      if (feed.view != nullptr)
      {
        counts.reportsLanded = ReportsLanded(
          *feed.view, m_lastVisitEnd.value_or(CommonLogic::SimTime::Start() - CommonLogic::SimDuration::Milliseconds(1)), visit.start.sim);
      }
    }
    m_lastVisitEnd = visit.end.sim;
    // A run that is not saved, beside a kept one, is not logged either (ADR-035).
    if (m_visitLog && m_savePolicy.has_value())
    {
      m_visitLog(MakeVisitRecord(visit, m_marks, counts));
    }
  }
}

void Client::ScheduleWake()
{
  std::optional<std::int64_t> due = m_frameDueWallMilliseconds;
  if (const std::optional<std::int64_t> check = m_visits.NextCheckWallMilliseconds(); check.has_value())
  {
    due = due.has_value() ? std::min(*due, *check) : *check;
  }
  if (m_savePolicy.has_value() && m_runHost.save && !m_drill.RealRunPaused())
  {
    const std::int64_t save = m_savePolicy->NextIntervalWallMilliseconds();
    due = due.has_value() ? std::min(*due, save) : save;
  }
  if (!due.has_value())
  {
    return;
  }
  const std::int64_t waitMilliseconds =
    std::clamp<std::int64_t>(*due - WallClock::WallNow(), 0, static_cast<std::int64_t>(std::numeric_limits<std::uint32_t>::max()));
  m_window.RequestRedrawAfter(static_cast<std::uint32_t>(waitMilliseconds));
}

int Client::Finish(int _exitCode)
{
  // A drill left open is ended, so the real run is saved at the time it was paused at.
  if (m_drill.RealRunPaused())
  {
    m_drill.Leave(m_clock.Anchor(), WallClock::WallNow());
  }
  m_visits.Close(MomentNow());
  PassOnVisits();
  if (m_savePolicy.has_value())
  {
    m_savePolicy->Exiting();
  }
  SaveIfDue();
  return _exitCode;
}

void Client::SaveIfDue()
{
  if (!m_savePolicy.has_value() || !m_runHost.save || m_drill.RealRunPaused())
  {
    return;
  }
  const std::int64_t wall = WallClock::WallNow();
  if (m_savePolicy->Due(wall).has_value() && m_runHost.save(m_options.runFolder, m_clock.Anchor(), m_marks))
  {
    m_savePolicy->Saved(wall);
  }
}

void Client::RefreshMetrics()
{
  m_metrics = NeuronClient::MonitorMetrics(m_window.Monitor(), m_window.DpiScale());
  m_window.SetGestureDesc({m_metrics.Pixels(NeuronClient::PAN_SLOP_MILLIMETERS), NeuronClient::LONG_PRESS_MILLISECONDS});
}

void Client::ReportDeviceLost() const noexcept
{
  // Recovering the device is not in the MVP (MvpPlan 3.9). Once there is a run to save, it is saved
  // before this message; in stage 2 there is nothing to save.
  MessageBoxW(m_window.Handle(),
              L"The graphics device was lost, for example because its driver was updated or restarted. Vector:Zero will close.",
              WINDOW_TITLE, MB_OK | MB_ICONWARNING);
}

} // namespace GameApp
