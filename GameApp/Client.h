#pragma once

#include "WindowsHeaders.h"

#include "ArrivalScreen.h"
#include "DevControls.h"
#include "DevScreen.h"
#include "DrawList.h"
#include "FrameStats.h"
#include "GraphicsDevice.h"
#include "LaunchOptions.h"
#include "LightBench.h"
#include "MapUse.h"
#include "ModelTable.h"
#include "Renderer.h"
#include "RunHost.h"
#include "RunLog.h"
#include "RunMarks.h"
#include "SavePolicy.h"
#include "ScreenMetrics.h"
#include "SimTime.h"
#include "Soundscape.h"
#include "StarSystem.h"
#include "StartupTimeline.h"
#include "SwapChain.h"
#include "SystemScreen.h"
#include "TextSystem.h"
#include "Ui.h"
#include "VisitQuestionsScreen.h"
#include "VisitTracker.h"
#include "VisitsFile.h"
#include "WallClock.h"
#include "Window.h"
#include "Workbench.h"

#include <chrono>
#include <exception>
#include <filesystem>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace GameApp
{

struct StationLoad;

/// A Windows event, closed when it goes.
struct EventCloser
{
  void operator()(HANDLE _event) const noexcept
  {
    CloseHandle(_event);
  }
};
using UniqueEvent = std::unique_ptr<std::remove_pointer_t<HANDLE>, EventCloser>;

/// The client half of VectorZero.exe: the window, the device and the loop that ties them together.
/// It draws a frame when there is input, when the window changed, or when something on screen moves
/// on its own, and at no other time (MvpPlan 3.9). It never reaches into GameLogic (ADR-001): what
/// it learns of the world comes to it through the run host, as the seat's view.
class Client
{
public:
  /// Receives each visit's row of Visits.csv once its record is complete. The log that writes the
  /// file is behind it.
  using VisitLog = std::function<void(const CommonLogic::VisitRecord&)>;
  /// Receives each visit's use of the system map, with the visit's start, once the visit has ended
  /// (D225). The log that writes MapUse.csv is behind it.
  using MapUseLog = std::function<void(CommonLogic::SimTime, const MapUse&)>;

  Client();

  void SetRunHost(RunHost _host)
  {
    m_runHost = std::move(_host);
  }
  void SetVisitLog(VisitLog _log)
  {
    m_visitLog = std::move(_log);
  }
  void SetMapUseLog(MapUseLog _log)
  {
    m_mapUseLog = std::move(_log);
  }

  /// Runs until the window is closed or the graphics device is lost. Returns the process exit code.
  /// It reads the command line first (LaunchOptions) and makes the run folder if there is none.
  [[nodiscard]] int Run(HINSTANCE _instance, int _showCommand);

  /// Where Run.sav and the logs are written; set once Run has read the command line.
  [[nodiscard]] const LaunchOptions& Options() const noexcept
  {
    return m_options;
  }

  /// The launch's timeline (ADR-081), reported to the debugger once the first frame is presented.
  [[nodiscard]] NeuronClient::StartupTimeline& Startup() noexcept
  {
    return m_startup;
  }

private:
  /// Builds the interface from the input since the last frame and draws it. False when the device
  /// was lost.
  [[nodiscard]] bool Redraw();
  void RefreshMetrics();
  void ReportDeviceLost() const noexcept;

  [[nodiscard]] Moment MomentNow() const noexcept;
  /// Tells the visit tracker when the window gains or loses the player's attention.
  void ObserveAttention();
  void ShowDeveloperControls();
  /// The measure of the lamps' lights (ADR-078, LightBench.h): begun, a frame of it, written to the run folder at its end,
  /// and what became of it, shown until it is closed.
  void StartLightBench();
  /// The measure of the parts' textures (ADR-079): the textured parts in _folder read, drawn, measured, and the station's
  /// own drawn again at its end.
  void StartTextureBench(const std::filesystem::path& _folder);
  void RestoreStationMeshes();
  void ShowLightBench(WorkbenchResult& _result);
  void FinishLightBench();
  void ShowLightBenchDone();
  /// For a developer, the lamps' lights the last frame could not make a shadow map for, which were not drawn (ADR-078).
  void ShowLightFaults();
  /// Takes the parts' models _load read from GameData\Models beside the executable (ADR-076, ADR-081) and makes the
  /// pipeline that draws them (ADR-072). On failure, what to tell the player: the file and line that was refused, or that
  /// the pipeline could not be made.
  [[nodiscard]] std::optional<std::wstring> CreateStation(StationLoad& _load);
  /// The game's background, presented as soon as the swap chain is there, so that the window shows the game's own dark
  /// from then on while the rest is made (ADR-081).
  void PresentBackground();
  /// Lends the run, by its host and the logs that reach it, to a thread of its own that catches it up to _target, while the
  /// rest of the launch is made (ADR-081). Until ReturnRun the client holds none of them, so nothing here can reach the
  /// run; with no event to wait on, nothing is lent and the loop's first catch-up makes it all, as before.
  void LendRunForCatchUp(CommonLogic::SimTime _target);
  /// Takes the run back once its catch-up is done, first dispatching the window's messages as it waits when _dispatch;
  /// throws again what the thread threw. False if the window was closed during the wait. Nothing when nothing is lent.
  [[nodiscard]] bool ReturnRun(bool _dispatch);
  /// The first week's system screen and its planet screens (SA.8, ADR-037), the only screens since
  /// SA.9 retired the seat screens (D117). Returns how much sim time may pass before it must be drawn
  /// again; a glide of the zoom asks for its frame through m_glideDueMilliseconds.
  [[nodiscard]] double ShowBase();
  /// A frame of the arrival, while it fills the screen (C-19, D298). Returns when its next frame is due, in wall
  /// milliseconds from now; nothing while it rests at the lock waiting for the player.
  [[nodiscard]] std::optional<std::int64_t> ShowArrival();
  /// The run begins (D298): its sim time's start now, its saves and its visits from now. At launch for a run restored
  /// from its save; for a new run, when the station is brought up at the end of the arrival (ADR-073).
  void BeginRun();
  /// The map of the run _feed is from, of the system its brief names (ADR-035).
  [[nodiscard]] const CommonLogic::StarSystem& SystemOf(const SeatFeed& _feed);
  /// Hands each visit whose record is complete to the visit log.
  void PassOnVisits();
  /// Wakes the loop in time for the next frame something on screen asked for, or the next moment
  /// the visit tracker has something to end.
  void ScheduleWake();
  /// Saves the run if SavePolicy says a save is due (MvpPlan 3.7).
  void SaveIfDue();
  /// Ends the visit in progress as the client closes. Every return from Run after the window was
  /// made goes through here.
  [[nodiscard]] int Finish(int _exitCode);

  // Declared in this order so that they are destroyed in the reverse: the swap chain waits for the
  // GPU to finish before the renderer's resources go, and the device goes last. The window outlives
  // all of them: closing it only ends the loop, and ~Window destroys it after the swap chain has
  // drained, because a present queued for a destroyed window may never complete. The Client owns the
  // window's lifetime; do not move m_window below m_swapChain.
  NeuronClient::Window m_window;
  NeuronClient::GraphicsDevice m_device;
  NeuronClient::Renderer m_renderer;
  NeuronClient::SwapChain m_swapChain;
  NeuronClient::TextSystem m_text;
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  NeuronClient::ScreenMetrics m_metrics;
  Workbench m_workbench;
  WallClock m_clock;
  FrameStats m_stats;

  LaunchOptions m_options;
  NeuronClient::StartupTimeline m_startup;
  bool m_startupReported = false; // the timeline goes to the debugger once, at the first frame presented
  DevControls m_dev;
  DevScreen m_devScreen;
  NeuronClient::ModelTable m_stationTable; // the parts' models, read from their files at every launch (ADR-076)
  std::optional<LightBench> m_lightBench;  // the measure of the lamps' lights, while it runs (ADR-078)
  NeuronClient::ModelTable m_measureTable; // the textured parts, while the measure of textures runs (ADR-079)
  LightBenchReading m_lightBenchReading;   // what the renderer read for its last frame
  std::wstring m_lightBenchDone;           // what became of it, until it is closed
  std::optional<std::chrono::steady_clock::time_point> m_lastFrameStarted;
  bool m_devOpen = false;
  std::wstring m_devStatus;
  RunMarks m_marks;
  VisitTracker m_visits;
  VisitQuestionsScreen m_questions;
  MapUseTracker m_mapUse;           // the system map's tab and cards, by the wall clock visits are timed on (D225)
  CommonLogic::StarSystem m_system; // the run's map, of the system its brief names, never the world's (ADR-014, ADR-035)
  CommonLogic::SystemKind m_systemKind = CommonLogic::SystemKind::Arden;
  SystemScreen m_systemScreen;                        // the first week's map and planet screens (SA.8)
  std::optional<std::int64_t> m_glideDueMilliseconds; // the zoom's next frame, in wall milliseconds
  std::optional<SavePolicy> m_savePolicy;             // from the moment the run begins, when it is saved
  std::optional<ArrivalScreen> m_arrival;             // a new run's arrival, until the base screen has taken over (C-19)
  bool m_arrivalDrawn = false;                        // its first frame has been drawn: its clock runs from that frame (D370)
  Soundscape m_sound;                                 // the background from the run's start, and the arrival's engine (ADR-082)
  CueDirector m_cues;                                 // the interface's, the reports' and the alerts' cues (D329)
  std::filesystem::path m_settingsFile;               // the player's settings, by the device (D332); empty without LOCALAPPDATA
  bool m_hearing = true;                              // the sound has the player: focused, not minimised, not asleep
  bool m_systemShown = false;                         // the system screen was drawn in this frame, and its cues are due
  bool m_orderSent = false;
  bool m_runBegun = true;    // false while a new run waits on its arrival: nothing is stepped, timed or saved
  bool m_runSaved = false;   // the run is saved and logged: not beside a kept run (ADR-035)
  bool m_askingSeen = false; // the questions now open were seen opening
  bool m_attending = false;
  std::optional<std::int64_t> m_frameDueWallMilliseconds;
  RunHost m_runHost;
  VisitLog m_visitLog;
  MapUseLog m_mapUseLog;
  /// The run while it is lent for a resumed launch's catch-up (ADR-081): what the client gave up, the catch-up's target,
  /// when it began and ended, an exception it met, the event it sets at its end and the thread, last, so that the thread
  /// is joined before anything it uses goes.
  struct RunLoan
  {
    RunHost host;
    VisitLog visitLog;
    MapUseLog mapUseLog;
    CommonLogic::SimTime target;
    double beganMilliseconds = 0.0;
    double endedMilliseconds = 0.0;
    std::exception_ptr error;
    UniqueEvent done;
    std::jthread thread;
  };
  std::optional<RunLoan> m_runLoan;
  double m_catchUpBeganMilliseconds = 0.0; // the last loan's, read once it is back
  double m_catchUpEndedMilliseconds = 0.0;
  bool m_loopCaughtUp = false; // the loop's first catch-up is in the launch's timeline
};

} // namespace GameApp
