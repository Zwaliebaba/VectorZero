#pragma once

#include "WindowsHeaders.h"

#include "BaseFixture.h"
#include "BaseScreen.h"
#include "DevControls.h"
#include "DevScreen.h"
#include "DrawList.h"
#include "DrillFlow.h"
#include "FrameStats.h"
#include "GraphicsDevice.h"
#include "LaunchOptions.h"
#include "Renderer.h"
#include "RunHost.h"
#include "RunLog.h"
#include "RunMarks.h"
#include "SavePolicy.h"
#include "ScreenMetrics.h"
#include "SeatScreens.h"
#include "SimTime.h"
#include "StarSystem.h"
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

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace GameApp
{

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

  Client();

  void SetRunHost(RunHost _host)
  {
    m_runHost = std::move(_host);
  }
  void SetVisitLog(VisitLog _log)
  {
    m_visitLog = std::move(_log);
  }

  /// Runs until the window is closed or the graphics device is lost. Returns the process exit code.
  /// It reads the command line first (LaunchOptions) and makes the run folder if there is none.
  [[nodiscard]] int Run(HINSTANCE _instance, int _showCommand);

  /// Where Run.sav and the logs are written; set once Run has read the command line.
  [[nodiscard]] const LaunchOptions& Options() const noexcept
  {
    return m_options;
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
  /// Opens the base view (SA.5), at a launch of the first week or from the developer page: in the
  /// first week, the system screen, on the seat's own outpost (SA.8, ADR-037); under --desk, over a
  /// fresh fixture of the start (ADR-030), whose clock runs with the client's from the moment it opens.
  void OpenBase();
  /// The system screen, or the fixture's base view, and its rail, while open. Returns how much sim
  /// time may pass before it must be drawn again; a glide of the zoom asks for its frame through
  /// m_glideDueMilliseconds.
  [[nodiscard]] double ShowBase();
  /// The map of the run _feed is from, of the system its brief names (ADR-035).
  [[nodiscard]] const CommonLogic::StarSystem& SystemOf(const SeatFeed& _feed);
  /// The seat screens, read from the run host's seat at the client's clock. Returns how much sim
  /// time may pass before the map must be drawn again, when it is on screen.
  [[nodiscard]] std::optional<double> ShowSeat();
  /// The drill's screens, while one is offered, running or at its last card (Interface.md 11).
  void ShowDrill(const std::vector<NeuronClient::InputEvent>& _input);
  /// Pauses the real run and begins a drill; ends the drill and resumes the real run (ADR-023).
  void BeginDrill();
  void LeaveDrill();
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
  DevControls m_dev;
  DevScreen m_devScreen;
  bool m_devOpen = false;
  std::wstring m_devStatus;
  RunMarks m_marks;
  VisitTracker m_visits;
  VisitQuestionsScreen m_questions;
  VisitCounts m_counts; // since the last visit was passed on
  std::optional<CommonLogic::SimTime> m_lastVisitEnd;
  CommonLogic::StarSystem m_arden;  // the drill's map, and the client's own: never the world's (ADR-014)
  CommonLogic::StarSystem m_system; // the run's map, of the system its brief names (ADR-035)
  CommonLogic::SystemKind m_systemKind = CommonLogic::SystemKind::Arden;
  SeatScreens m_seat;
  std::optional<BaseFixture> m_baseFixture;           // the dev page's base view while the seat has no outpost (ADR-030)
  CommonLogic::SimDuration m_baseOffset;              // the fixture's clock less the client's
  BaseScreen m_base;                                  // the fixture's base view, under --desk
  SystemScreen m_systemScreen;                        // the first week's map and planet screens (SA.8)
  std::optional<std::int64_t> m_glideDueMilliseconds; // the zoom's next frame, in wall milliseconds
  bool m_baseOpen = false;
  std::optional<SeatScreens> m_drillSeat; // the drill's screens: their tabs and drafts are not the real run's
  DrillFlow m_drill;
  std::wstring m_doneSheet; // what "Done for now" said, shown above the visit's two questions
  bool m_toggleFullScreen = false;
  std::optional<SavePolicy> m_savePolicy; // from the moment the run folder is known
  bool m_askingSeen = false;              // the questions now open were seen opening
  bool m_attending = false;
  std::optional<std::int64_t> m_frameDueWallMilliseconds;
  RunHost m_runHost;
  VisitLog m_visitLog;
};

} // namespace GameApp
