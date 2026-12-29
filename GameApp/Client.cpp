#include "pch.h"

#include "Client.h"

#include "BodyCard.h"
#include "Monitor.h"
#include "GltfModel.h"
#include "PixMarkers.h"
#include "RunFile.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "StationParts.h"
#include "StationPlating.h"
#include "TopBar.h"
#include "TextureMips.h"
#include "Tuning.h"

#include <shellapi.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <type_traits>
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

/// However fast sim time runs, the system screen is drawn no more often than this.
constexpr double SEAT_FRAME_FLOOR_SECONDS = 0.1;

/// The folder the executable is in, from its own path; empty when Windows cannot say.
[[nodiscard]] std::filesystem::path ExecutableFolder()
{
  std::wstring path(MAX_PATH, L'\0');
  for (;;)
  {
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0)
    {
      return {};
    }
    if (length < path.size())
    {
      path.resize(length);
      return std::filesystem::path(path).parent_path();
    }
    path.resize(path.size() * 2);
  }
}

/// _text, UTF-8, as the wide text a message box shows.
[[nodiscard]] std::wstring WideFromUtf8(const std::string& _text)
{
  if (_text.empty())
  {
    return {};
  }
  const int size = static_cast<int>(_text.size());
  const int length = MultiByteToWideChar(CP_UTF8, 0, _text.data(), size, nullptr, 0);
  std::wstring wide(static_cast<std::size_t>(std::max(length, 0)), L'\0');
  if (length > 0)
  {
    MultiByteToWideChar(CP_UTF8, 0, _text.data(), size, wide.data(), length);
  }
  return wide;
}

/// _text, wide, as UTF-8, for a file.
[[nodiscard]] std::string Utf8FromWide(const std::wstring& _text)
{
  if (_text.empty())
  {
    return {};
  }
  const int size = static_cast<int>(_text.size());
  const int length = WideCharToMultiByte(CP_UTF8, 0, _text.data(), size, nullptr, 0, nullptr, nullptr);
  std::string narrow(static_cast<std::size_t>(std::max(length, 0)), '\0');
  if (length > 0)
  {
    WideCharToMultiByte(CP_UTF8, 0, _text.data(), size, narrow.data(), length, nullptr, nullptr);
  }
  return narrow;
}

/// The command line and %LOCALAPPDATA%, read through Windows and handed to ParseLaunchOptions.
/// %LOCALAPPDATA%: empty when it is not set.
[[nodiscard]] std::wstring LocalAppDataFolder()
{
  std::wstring localAppData;
  const DWORD needed = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
  if (needed > 1)
  {
    localAppData.resize(needed);
    const DWORD written = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData.data(), needed);
    localAppData.resize(written < needed ? written : 0);
  }
  return localAppData;
}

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

  return ParseLaunchOptions(arguments, LocalAppDataFolder());
}

/// Reads the station's parts from _folder into _outTable: the fault, naming the file, or nothing.
[[nodiscard]] std::optional<std::string> LoadStationParts(const std::filesystem::path& _folder, NeuronClient::ModelTable& _outTable,
                                                          NeuronClient::GltfLoadCost* _cost = nullptr)
{
  // Each part with the points the game places ships by, which its file must name.
  std::array<std::vector<std::string_view>, NeuronClient::STATION_PART_COUNT> required;
  for (const NeuronClient::StationNode& node : NeuronClient::STATION_REQUIRED_NODES)
  {
    required[static_cast<std::size_t>(node.part)].push_back(node.name);
  }
  std::array<NeuronClient::GltfFile, NeuronClient::STATION_PART_COUNT> files = {};
  for (std::uint32_t part = 0; part < NeuronClient::STATION_PART_COUNT; ++part)
  {
    files[part] = {part, NeuronClient::STATION_PART_NAMES[part], required[part]};
  }
  std::size_t droppedTriangles = 0;
  return NeuronClient::LoadGltfFolder(_folder, files, _outTable, droppedTriangles, _cost);
}

} // namespace

/// The station's parts, read on a thread of their own while the run, the window, the device and the renderer are made,
/// with their textures' mipmaps: work with no Direct3D in it (ADR-081). What the thread leaves: the table, or what to
/// tell the player; the mipmaps; when it began and ended each, for the startup timeline; and an exception it met, for
/// the thread that waits for it to throw again.
struct StationLoad
{
  NeuronClient::ModelTable table;
  NeuronClient::TableMips mips;
  std::optional<std::wstring> fault;
  NeuronClient::GltfLoadCost cost;
  double beganMilliseconds = 0.0;
  double readMilliseconds = 0.0;
  double mippedMilliseconds = 0.0;
  std::exception_ptr error;
};

namespace
{

/// Reads the station's parts into _load from GameData\Models beside the executable, which a shortcut or a test harness
/// cannot move as it can the working directory, with their plating from GameData\Textures where _plating asks for it, and
/// makes their mipmaps. Nothing escapes it: an exception is kept in _load.
void LoadStation(StationLoad& _load, bool _plating) noexcept
{
  try
  {
    _load.beganMilliseconds = NeuronClient::StartupTimeline::SinceProcessStart();
    std::filesystem::path folder = ExecutableFolder();
    if (folder.empty())
    {
      _load.fault = L"The station's models could not be found: the executable's own path is not known.";
      return;
    }
    folder /= L"GameData";
    if (const std::optional<std::string> fault = LoadStationParts(folder / L"Models", _load.table, &_load.cost))
    {
      _load.fault = std::format(L"The station's models could not be read: GameData\\Models\\{}", WideFromUtf8(*fault));
      return;
    }
    if (_plating)
    {
      if (const std::optional<std::string> fault = NeuronClient::LoadStationPlating(folder / L"Textures", _load.table))
      {
        _load.fault = std::format(L"The station's plating could not be read: GameData\\Textures\\{}", WideFromUtf8(*fault));
        return;
      }
    }
    _load.readMilliseconds = NeuronClient::StartupTimeline::SinceProcessStart();
    _load.mips = NeuronClient::MakeTableMips(_load.table);
    _load.mippedMilliseconds = NeuronClient::StartupTimeline::SinceProcessStart();
  }
  catch (...)
  {
    _load.error = std::current_exception();
  }
}

} // namespace

Client::Client()
  : m_ui([this](std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidthPixels)
         { return m_text.Measure(_text, _style, _maxWidthPixels); })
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
  m_renderer.SetLitRooms(m_options.litRooms);
  m_renderer.SetWear(m_options.wear);
  m_renderer.SetDepthFirst(m_options.depthFirst);
  m_renderer.SetLightsPerPart(m_options.lampsPerPart);
  m_renderer.SetRelief(m_options.relief);
  m_renderer.SetTerrain(m_options.terrain);
  std::error_code folderError;
  std::filesystem::create_directories(m_options.runFolder, folderError);
  if (folderError)
  {
    const std::wstring message = std::format(L"The run folder {} could not be made.", m_options.runFolder.wstring());
    MessageBoxW(nullptr, message.c_str(), WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }
  m_startup.Mark(L"launch options");
  // The sounds, from GameData\Audio beside the executable (D328, ADR-082); the background waits for the run to begin
  // (D330). The device is made and the files read on the engine's own thread, so nothing here waits for them.
  // The player's settings first, from their own file by the device and never from a run (D329, D332), so that the
  // background starts at the volume the player left it.
  if (const std::wstring localAppData = LocalAppDataFolder(); !localAppData.empty())
  {
    m_settingsFile = DefaultSettingsFile(localAppData);
    const SettingsRead read = ReadSettings(m_settingsFile);
    for (const std::wstring& refusal : read.refusals)
    {
      OutputDebugStringW(
        std::format(L"Vector:Zero settings: {} is refused, {}; the default stands.\n", m_settingsFile.wstring(), refusal).c_str());
    }
    m_systemScreen.SetSettings(read.settings);
  }
  m_sound.Apply(m_systemScreen.CurrentSettings());
  if (const std::filesystem::path folder = ExecutableFolder(); !folder.empty())
  {
    m_sound.Start(folder / L"GameData" / L"Audio");
  }

  // The station's parts are read on a thread of their own from here, while the run, the window, the device and the
  // renderer are made (ADR-081). The thread is joined before anything it writes is read, and before Run returns: its
  // jthread goes first, then the event it sets, then what it fills.
  StationLoad station;
  const UniqueEvent stationRead(CreateEventW(nullptr, TRUE, FALSE, nullptr));
  std::jthread stationReader;
  if (stationRead != nullptr)
  {
    stationReader = std::jthread(
      [&station, plating = m_options.plating, event = stationRead.get()]
      {
        LoadStation(station, plating);
        SetEvent(event);
      });
  }

  // The launch runs the first week, not the Ruler's Desk the server began with (D138, ADR-035).
  if (m_runHost.newRun)
  {
    if (!m_runHost.newRun(NewRunRequest{}))
    {
      MessageBoxW(nullptr, L"The first week could not be built.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
      return EXIT_STARTUP_FAILED;
    }
  }
  m_startup.Mark(L"first week built");

  // The run saved in the folder, if the server accepts it; otherwise the run the server began with
  // goes on, from the clock this client started. A run of the other scenario is kept as it is: this
  // run is neither saved over it nor logged beside it, and the player is told so (ADR-035).
  const std::wstring kept = m_runHost.keptRun ? m_runHost.keptRun(m_options.runFolder) : std::wstring();
  bool resumed = false;
  if (kept.empty() && m_runHost.load)
  {
    if (const std::optional<RunResume> saved = m_runHost.load(m_options.runFolder); saved.has_value())
    {
      m_clock.Anchor() = saved->anchor;
      m_marks = saved->marks;
      m_visits.ResumeFrom(saved->savedAt);
      resumed = true;
      // --away, a developer's: the run caught up as if it had been left that many days more (ADR-081).
      if (m_options.awayDays > 0)
      {
        m_clock.Anchor().JumpAhead(WallClock::WallNow(), CommonLogic::SimDuration::Days(m_options.awayDays));
      }
    }
    else
    {
      // A run this build cannot read is set aside before the new run's first save, never written
      // over (ADR-006): another format, a damaged file, or a delay scale that disagrees.
      static_cast<void>(SetAsideUnreadableRun(m_options.runFolder));
    }
  }
  m_runSaved = kept.empty();
  if (!kept.empty())
  {
    MessageBoxW(nullptr, kept.c_str(), WINDOW_TITLE, MB_OK | MB_ICONINFORMATION);
  }
  // A new run opens on its arrival, and begins when the station is brought up (D298, ADR-073): until then nothing of it
  // is stepped, timed or saved. A run restored from its save opens on the lit station and goes on at once.
  if (OpensOnArrival(resumed, static_cast<bool>(m_runHost.seat)))
  {
    m_arrival.emplace(WallClock::MonotonicNow());
    m_arrivalDrawn = false;
    m_runBegun = false;
  }
  else
  {
    BeginRun();
  }
  m_startup.Mark(L"save read");
  // A resumed run catches up across the time it was away on a thread of its own, to the clock's now, while the rest of
  // the launch is made; the loop's first catch-up covers the seconds after (ADR-081). Every way out of Run takes the run
  // back first, joining the thread.
  if (m_runBegun && m_runHost.catchUp)
  {
    LendRunForCatchUp(m_clock.Now());
  }
  struct RunReturn
  {
    Client& client;
    ~RunReturn()
    {
      client.m_runLoan.reset();
    }
  };
  const RunReturn runReturn{*this};

  // The game opens borderless full screen (ADR-002); F11, Alt+Enter and the workbench's button
  // give a window of this size.
  const NeuronClient::Window::Desc windowDesc = {WINDOW_TITLE, INITIAL_WIDTH_DIPS, INITIAL_HEIGHT_DIPS, true, m_ui.Colors().background};
  if (!m_window.Create(_instance, windowDesc, _showCommand))
  {
    MessageBoxW(nullptr, L"The window could not be created.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }
  m_startup.Mark(L"window shown");

  bool graphics = m_device.Create(m_options.software);
  m_startup.Mark(L"device");
  graphics = graphics && m_swapChain.Create(m_device, m_window.Handle(), m_window.ClientWidthPixels(), m_window.ClientHeightPixels());
  if (graphics)
  {
    PresentBackground();
  }
  m_startup.Mark(L"swap chain, background presented");
  graphics = graphics && m_renderer.Create(m_device);
  m_startup.Mark(L"renderer");
  if (!graphics)
  {
    MessageBoxW(m_window.Handle(), L"No Direct3D 12 device could be created on this machine.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return Finish(EXIT_STARTUP_FAILED);
  }
  if (!m_text.Create())
  {
    MessageBoxW(m_window.Handle(), L"DirectWrite could not be started.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return Finish(EXIT_STARTUP_FAILED);
  }
  m_startup.Mark(L"DirectWrite");
  // The station's parts: every base is drawn as its station, and there is no other base screen (D296, D308). The window
  // answers while they are read; closed meanwhile, the launch ends there.
  if (stationReader.joinable())
  {
    const bool open = m_window.DispatchUntil(stationRead.get());
    stationReader.join();
    if (!open)
    {
      return Finish(EXIT_OK);
    }
  }
  else
  {
    LoadStation(station, m_options.plating);
  }
  if (station.error != nullptr)
  {
    std::rethrow_exception(station.error);
  }
  m_startup.Mark(L"station read, waited for");
  m_startup.AddPart(L"thread began at", station.beganMilliseconds);
  m_startup.AddPart(L"models read by", station.readMilliseconds);
  m_startup.AddPart(L"mipmaps made by", station.mippedMilliseconds);
  m_startup.AddPart(L"files read", station.cost.readMilliseconds);
  m_startup.AddPart(L"parts parsed, side by side", station.cost.parseMilliseconds);
  m_startup.AddPart(L"tangents (summed)", station.cost.tangentMilliseconds);
  m_startup.AddPart(L"PNGs decoded, side by side", station.cost.decodeMilliseconds);
  m_startup.AddPart(L"parts added in order", station.cost.assembleMilliseconds);
  // A model that cannot be read, or a mesh pipeline that cannot be made, stops the launch.
  if (const std::optional<std::wstring> fault = CreateStation(station))
  {
    MessageBoxW(m_window.Handle(), fault->c_str(), WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return Finish(EXIT_STARTUP_FAILED);
  }
  m_systemScreen.SetStation(&m_stationTable);
  if (m_arrival.has_value())
  {
    m_arrival->SetStation(&m_stationTable);
  }
  RefreshMetrics();
  if (m_options.measureLights)
  {
    StartLightBench();
  }
  else if (!m_options.measureTextures.empty())
  {
    StartTextureBench(m_options.measureTextures);
  }
  // The run back from its catch-up, before anything reads it; the window answers meanwhile, and closed, the launch ends.
  if (m_runLoan.has_value())
  {
    if (!ReturnRun(true))
    {
      return Finish(EXIT_OK);
    }
    m_startup.Mark(L"catch-up taken back");
    m_startup.AddPart(L"thread began at", m_catchUpBeganMilliseconds);
    m_startup.AddPart(L"caught up by", m_catchUpEndedMilliseconds);
    if (m_runHost.lastCatchUp)
    {
      const CatchUpFigures figures = m_runHost.lastCatchUp();
      m_startup.AddFigure(L"sim time caught up", figures.simHours, L"h");
      m_startup.AddFigure(L"events fired", static_cast<double>(figures.events), L"events");
    }
  }
  // The first frame, asked for through the queue: the wait for the station dispatched every message there was, and
  // the loop below draws only once one comes (ADR-081).
  m_window.RequestRedraw();
  m_startup.Mark(L"loop entered");

  // Draw only when something changed. A window that is left alone costs the GPU nothing.
  while (m_window.WaitAndDispatch())
  {
    if (m_runHost.catchUp && m_runBegun)
    {
      // The server's step, in this process for the MVP (ADR-001).
      const NeuronClient::CpuScope event("Client.ServerCatchUp");
      m_runHost.catchUp(m_clock.Now());
      // A resumed launch's first catch-up in the loop, after the one on its own thread, in the launch's timeline.
      if (!m_loopCaughtUp && !m_startupReported)
      {
        m_loopCaughtUp = true;
        m_startup.Mark(L"loop's first catch-up");
        if (m_runHost.lastCatchUp)
        {
          const CatchUpFigures figures = m_runHost.lastCatchUp();
          m_startup.AddFigure(L"sim time caught up", figures.simHours, L"h");
          m_startup.AddFigure(L"events fired", static_cast<double>(figures.events), L"events");
        }
      }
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
  const NeuronClient::CpuScope frameEvent("Client.Frame");
  const std::vector<NeuronClient::InputEvent> input = m_window.TakeInput();
  m_frameDueWallMilliseconds.reset();
  // A tap that answers the questions of a visit that has ended begins no new visit, and the arrival is no visit: the run
  // has not begun (ADR-073).
  if (!input.empty() && !m_visits.Asking().has_value() && m_runBegun)
  {
    m_visits.Activity(MomentNow());
  }
  if (m_window.IsMinimized())
  {
    return true;
  }

  // The frame's own cost, for the workbench; this is a measurement, not the game's time.
  const auto started = std::chrono::steady_clock::now();
  const double sinceLastFrame =
    m_lastFrameStarted.has_value() ? std::chrono::duration<double, std::milli>(started - *m_lastFrameStarted).count() : 0.0;
  m_lastFrameStarted = started;
  const NeuronClient::Size viewport = {static_cast<float>(m_window.ClientWidthPixels()), static_cast<float>(m_window.ClientHeightPixels())};

  m_text.NextFrame();
  m_draw.Clear();
  std::optional<NeuronClient::CpuScope> showEvent;
  showEvent.emplace("Client.Show");
  std::optional<NeuronClient::Rect> playbackControl;
  m_ui.Begin({viewport, m_metrics, input, WallClock::MonotonicNow(), m_window.ReducedMotion(), m_attending}, m_draw);
  WorkbenchResult result;
  if (m_lightBench.has_value())
  {
    // The measure of the lamps' lights fills the screen while it runs (ADR-078).
    ShowLightBench(result);
  }
  else if (!m_lightBenchDone.empty())
  {
    ShowLightBenchDone();
  }
  else if (m_visits.Asking().has_value())
  {
    // The end of a visit asks its two questions before anything else is shown (MvpPlan 3.8).
    m_mapUse.Frame(MomentNow().wallMilliseconds, false, false);
    m_questions.Show(m_ui, m_ui.Bounds(), m_visits);
    PassOnVisits();
  }
  else if (m_dev.Enabled() && m_devOpen)
  {
    m_mapUse.Frame(MomentNow().wallMilliseconds, false, false);
    ShowDeveloperControls();
  }
  else
  {
    if (m_dev.Enabled() && m_ui.NumberPressed() == DEVELOPER_KEY_DIGIT)
    {
      m_devOpen = true;
      m_window.RequestRedraw();
    }
    if (m_runHost.seat && m_arrival.has_value() && m_arrival->Covers(m_ui.Now()))
    {
      // A new run's arrival (C-19), at the display's pace while it moves (ADR-072, D306).
      if (const std::optional<std::int64_t> due = ShowArrival(); m_attending && due.has_value())
      {
        result.redrawAfterSeconds = static_cast<double>(*due) / 1000.0;
      }
      if (m_attending && m_arrival.has_value())
      {
        const ArrivalScreen& shown = *m_arrival;
        const ArrivalPhase phase = shown.Phase(m_ui.Now());
        if (phase == ArrivalPhase::Dark || phase == ArrivalPhase::Approach)
        {
          playbackControl = shown.Layout().skip;
        }
      }
    }
    else if (m_runHost.seat)
    {
      const double simSeconds = ShowBase();
      result.redrawAfterSeconds = std::max(SEAT_FRAME_FLOOR_SECONDS, simSeconds / static_cast<double>(m_clock.Anchor().SpeedFactor()));
      // A glide of the system screen's zoom runs on the wall clock, at the display's pace (D100).
      if (const std::optional<std::int64_t> glide = std::exchange(m_glideDueMilliseconds, std::nullopt); glide.has_value())
      {
        if (m_attending)
        {
          result.redrawAfterSeconds = std::min(*result.redrawAfterSeconds, static_cast<double>(*glide) / 1000.0);
        }
      }
      // The arrival's dip through black lifting off the base screen's first frames.
      if (m_arrival.has_value())
      {
        const ArrivalResult over = m_arrival->ShowOver(m_ui, m_ui.Bounds(), m_ui.Now());
        if (m_attending && over.redrawAfterMilliseconds.has_value())
        {
          result.redrawAfterSeconds = std::min(*result.redrawAfterSeconds, static_cast<double>(*over.redrawAfterMilliseconds) / 1000.0);
        }
        if (over.over)
        {
          m_arrival.reset();
          m_sound.EndArrival();
        }
      }
    }
    else
    {
      // A build with no server has no run to show: the workbench of stage 2 (ADR-002).
      result = m_workbench.Show(m_ui, m_stats, m_clock.Now(), m_window.IsFullScreen());
    }
  }
  ShowLightFaults();
  m_ui.End();
  m_window.UpdatePlaybackCursor(playbackControl);
  // The interface's and the reports' cues, from what this frame showed and did (D329).
  if (std::exchange(m_systemShown, false))
  {
    CueFrame cues;
    cues.activations = m_ui.Activations();
    cues.sheetsOpened = m_ui.SheetsOpened();
    cues.tappedOrKeyed = m_ui.TappedOrKeyed();
    cues.orderSent = std::exchange(m_orderSent, false);
    cues.cards = m_systemScreen.CueCards();
    cues.attending = m_hearing;
    m_sound.Play(m_cues.Frame(cues));
  }
  if (const auto due = m_ui.Deadline(); due.has_value())
  {
    const double seconds = static_cast<double>(*due) / 1000.0;
    result.redrawAfterSeconds = std::min(result.redrawAfterSeconds.value_or(seconds), seconds);
  }
  showEvent.reset();
  if (!m_startupReported)
  {
    m_startup.Mark(L"first frame laid out");
  }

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
    if (!m_startupReported)
    {
      m_startup.Mark(L"first frame recorded");
    }
    if (m_swapChain.EndFrame() == NeuronClient::FrameResult::DeviceLost)
    {
      return false;
    }
    m_window.FramePresented();
    if (!m_startupReported)
    {
      // The launch's timeline, once (ADR-081): to the first Present, and to the GPU's end of that frame, waited for here
      // only to be measured: once, a stall of the CPU for that frame's GPU time, milliseconds on a GPU.
      m_startup.Mark(L"first present");
      m_device.WaitForIdle();
      m_startup.Mark(L"first frame done on the GPU");
      m_startup.Report();
      m_startupReported = true;
    }
    // Per frame, as PIX counters: what the screen asked to draw and the upload memory it took.
    NeuronClient::ReportCounter(L"DrawList.Shapes", static_cast<float>(m_draw.Shapes().size()));
    NeuronClient::ReportCounter(L"DrawList.Texts", static_cast<float>(m_draw.Texts().size()));
    NeuronClient::ReportCounter(L"UploadRing.UsedBytes", static_cast<float>(m_renderer.LastUploadBytes()));
  }

  // The frame's wall time less what it spent waiting for the GPU and the display (ADR-072).
  const double wallMilliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  m_stats.cpuMilliseconds = std::max(0.0, wallMilliseconds - m_swapChain.LastWaitMilliseconds());
  m_stats.gpuMilliseconds = m_swapChain.LastGpuMilliseconds();
  m_stats.meshGpuMilliseconds = m_renderer.LastMeshGpuMilliseconds();
  m_stats.skyGpuMilliseconds = m_renderer.LastSkyGpuMilliseconds();
  m_stats.terrainGpuMilliseconds = m_renderer.LastTerrainGpuMilliseconds();
  m_stats.terrainPictureGpuMilliseconds = m_renderer.LastTerrainPictureGpuMilliseconds();
  m_stats.glyphs = m_renderer.LastGlyphCount();
  if (m_lightBench.has_value())
  {
    m_lightBenchReading.wallMilliseconds = sinceLastFrame;
    m_lightBenchReading.gpuMilliseconds = m_stats.gpuMilliseconds;
    m_lightBenchReading.shadowMilliseconds = m_renderer.LastShadowGpuMilliseconds();
    m_lightBenchReading.litMilliseconds = m_renderer.LastLitGpuMilliseconds();
    m_lightBenchReading.lights = m_renderer.LastLightCount();
    m_lightBenchReading.shadowViewsMade = m_renderer.LastShadowViewsMade();
    m_lightBenchReading.shadowFaults = m_renderer.LastShadowFaults();
    m_lightBenchReading.shadowSlices = m_renderer.ShadowSlices();
    m_lightBenchReading.shadowBytes = m_renderer.ShadowBytes();
    m_lightBenchReading.textures = m_renderer.TextureCount();
    m_lightBenchReading.textureBytes = m_renderer.TextureBytes();
    m_lightBenchReading.texturePrepareMilliseconds = m_renderer.TexturePrepareMilliseconds();
    m_lightBenchReading.uploadMilliseconds = m_renderer.UploadGpuMilliseconds();
    m_lightBenchReading.starMilliseconds = m_renderer.LastStarShadowGpuMilliseconds();
    m_lightBenchReading.starTexelMeters = m_renderer.StarView().texelMeters;
    m_lightBenchReading.starDepthMeters = m_renderer.StarView().depthMeters;
    m_lightBenchReading.starShadowBytes = m_renderer.StarShadowBytes();
  }
  // A line a frame to the debugger only when asked (--frame-log): the application smoke test reads it, a device is
  // measured by it (ADR-072), and an ordinary run, under the debugger or not, writes nothing a frame. PIX markers time
  // frames. The station's pass, the sky and the planet surface's ground are their own GPU time, "-" in a frame that drew
  // none or where the queue cannot time.
  if (m_options.frameLog)
  {
    const auto milliseconds = [](const std::optional<double>& _value)
    { return _value.has_value() ? std::format(L"{:.3f}", *_value) : std::wstring(L"-"); };
    const std::wstring line =
      std::format(L"Vector:Zero frame: CPU {:.3f} ms, GPU {} ms, {} glyphs, station {} ms, sky {} ms, ground {} ms, its picture {} ms\n",
                  m_stats.cpuMilliseconds, milliseconds(m_stats.gpuMilliseconds), m_stats.glyphs, milliseconds(m_stats.meshGpuMilliseconds),
                  milliseconds(m_stats.skyGpuMilliseconds), milliseconds(m_stats.terrainGpuMilliseconds),
                  milliseconds(m_stats.terrainPictureGpuMilliseconds));
    OutputDebugStringW(line.c_str());
  }

  if (result.toggleFullScreen)
  {
    m_window.ToggleFullScreen();
  }
  const std::optional<std::int64_t> dueMilliseconds =
    result.redrawAfterSeconds.transform([](double _seconds) { return static_cast<std::int64_t>(std::llround(_seconds * 1000.0)); });
  // The display's pace is kept by Present, which waits for the display: a timer set after that wait comes a refresh late
  // (ADR-073).
  if (m_ui.WantsAnotherFrame() || (dueMilliseconds.has_value() && *dueMilliseconds <= STATION_FRAME_MILLISECONDS))
  {
    m_window.RequestRedraw();
  }
  else if (dueMilliseconds.has_value())
  {
    m_frameDueWallMilliseconds = WallClock::WallNow() + *dueMilliseconds;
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
  // The sound falls quiet without the player, asleep too, and comes back with them (D329).
  m_hearing = m_window.IsFocused() && !m_window.IsMinimized() && !m_window.IsSuspended();
  m_sound.SetAttending(m_hearing);
  const bool attending = m_window.IsFocused() && !m_window.IsMinimized();
  if (attending == m_attending)
  {
    return;
  }
  m_attending = attending;
  // Before the run begins, its arrival is no visit (ADR-073): BeginRun starts the first one if the window has the player.
  if (m_runBegun)
  {
    if (attending)
    {
      m_visits.Attend(MomentNow());
    }
    else
    {
      m_visits.Leave(MomentNow());
    }
  }
  m_window.RequestRedraw();
}

std::optional<std::wstring> Client::CreateStation(StationLoad& _load)
{
  if (_load.fault.has_value())
  {
    return _load.fault;
  }
  m_stationTable = std::move(_load.table);
  if (!m_renderer.CreateMeshes(m_device, m_stationTable, m_options.fourSamples, &_load.mips))
  {
    return std::wstring(L"The station's models could not be drawn on this machine.");
  }
  // The mipmaps are in upload memory now; their copies on this side are done with.
  _load.mips = {};
  // The mesh pipeline's steps for the launch's timeline (ADR-081).
  m_startup.Mark(L"station on the GPU");
  const NeuronClient::MeshCreateCost& meshes = m_renderer.MeshCost();
  m_startup.AddPart(L"mipmaps made here", meshes.mipMilliseconds);
  m_startup.AddPart(L"GPU memory and upload", meshes.uploadMilliseconds);
  m_startup.AddPart(L"root signatures, PSOs", meshes.pipelineMilliseconds);
  m_startup.AddPart(L"heaps, star map, timers", meshes.otherMilliseconds);
  return std::nullopt;
}

void Client::LendRunForCatchUp(CommonLogic::SimTime _target)
{
  UniqueEvent done(CreateEventW(nullptr, TRUE, FALSE, nullptr));
  if (done == nullptr)
  {
    return;
  }
  RunLoan& loan = m_runLoan.emplace();
  loan.host = std::exchange(m_runHost, RunHost{});
  loan.visitLog = std::exchange(m_visitLog, VisitLog{});
  loan.mapUseLog = std::exchange(m_mapUseLog, MapUseLog{});
  loan.target = _target;
  loan.done = std::move(done);
  loan.thread = std::jthread(
    [&loan]
    {
      try
      {
        loan.beganMilliseconds = NeuronClient::StartupTimeline::SinceProcessStart();
        loan.host.catchUp(loan.target);
        loan.endedMilliseconds = NeuronClient::StartupTimeline::SinceProcessStart();
      }
      catch (...)
      {
        loan.error = std::current_exception();
      }
      SetEvent(loan.done.get());
    });
}

bool Client::ReturnRun(bool _dispatch)
{
  if (!m_runLoan.has_value())
  {
    return true;
  }
  const bool open = !_dispatch || m_window.DispatchUntil(m_runLoan->done.get());
  m_runLoan->thread.join();
  m_runHost = std::move(m_runLoan->host);
  m_visitLog = std::move(m_runLoan->visitLog);
  m_mapUseLog = std::move(m_runLoan->mapUseLog);
  m_catchUpBeganMilliseconds = m_runLoan->beganMilliseconds;
  m_catchUpEndedMilliseconds = m_runLoan->endedMilliseconds;
  const std::exception_ptr error = m_runLoan->error;
  m_runLoan.reset();
  if (error != nullptr)
  {
    std::rethrow_exception(error);
  }
  return open;
}

void Client::PresentBackground()
{
  NeuronClient::FrameTarget frame;
  if (m_swapChain.BeginFrame(m_ui.Colors().background, frame) == NeuronClient::FrameResult::Presented &&
      m_swapChain.EndFrame() == NeuronClient::FrameResult::Presented)
  {
    m_window.FramePresented();
  }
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
    // A new run is a new first week (D138); the Ruler's Desk was retired (SA.9).
    const NewRunRequest request = *action.newRun;
    if (!m_runHost.newRun)
    {
      m_devStatus = L"This build has no server to start a run in.";
    }
    else if (m_runHost.newRun(request) && m_dev.BeginRun(request, wall, m_clock.Anchor(), m_marks))
    {
      // A run a developer began opens on its arrival, as a new run does (D315): until the station is brought up nothing
      // of it is stepped, timed or saved, and BeginRun then anchors it as the developer's anchor would have, at one
      // second a second from the start. The developer page closes so that the arrival is seen.
      m_runBegun = false;
      m_savePolicy.reset();
      m_ui.ResetMotion();
      m_arrival.emplace(WallClock::MonotonicNow());
      m_arrivalDrawn = false;
      m_sound.BeginArrival();
      m_arrival->SetStation(&m_stationTable);
      m_devOpen = false;
      m_devStatus = L"A new run began.";
      // What the seat was told belongs to the old run; a feed that kept it would refuse the new run's
      // reports, which start again at sim time 0.
      m_systemScreen.ForgetRun();
      m_cues.Forget();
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
  if (action.measureLights)
  {
    // The measure fills the screen; the page closes so that nothing else is drawn while it runs.
    StartLightBench();
    m_devOpen = false;
  }
  if (action.close)
  {
    m_devOpen = false;
  }
  if (action.speedFactor.has_value() || action.jump.has_value() || action.newRun.has_value() || action.revealTruth || action.close ||
      action.measureLights)
  {
    m_window.RequestRedraw();
  }
}

void Client::StartLightBench()
{
  m_lightBench.emplace(m_stationTable);
  m_lightBenchReading = {};
  m_lightBenchDone.clear();
  m_window.RequestRedraw();
}

void Client::StartTextureBench(const std::filesystem::path& _folder)
{
  // The textured parts are read as the station's are, every PNG decoded and every tangent made, and timed; the mesh
  // pipeline is made again from them for the measure, and from the station's own when it ends.
  m_lightBenchDone.clear();
  m_measureTable = {};
  const auto started = std::chrono::steady_clock::now();
  if (const std::optional<std::string> fault = LoadStationParts(_folder, m_measureTable))
  {
    m_measureTable = {};
    m_lightBenchDone = std::format(L"The textured parts could not be read: {}\\{}", _folder.wstring(), WideFromUtf8(*fault));
    m_window.RequestRedraw();
    return;
  }
  LightBenchTextures textures;
  textures.folder = Utf8FromWide(_folder.wstring());
  textures.images = m_measureTable.images.size();
  textures.readMilliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  if (!m_renderer.CreateMeshes(m_device, m_measureTable, m_options.fourSamples))
  {
    m_measureTable = {};
    m_lightBenchDone = L"The textured parts could not be drawn on this machine.";
    RestoreStationMeshes();
    m_window.RequestRedraw();
    return;
  }
  m_lightBench.emplace(m_measureTable, std::move(textures));
  m_lightBenchReading = {};
  m_window.RequestRedraw();
}

void Client::RestoreStationMeshes()
{
  if (!m_renderer.CreateMeshes(m_device, m_stationTable, m_options.fourSamples))
  {
    m_lightBenchDone += L" The station's own models could not be drawn again.";
  }
}

void Client::ShowLightBench(WorkbenchResult& _result)
{
  if (!m_lightBench.has_value())
  {
    return;
  }
  LightBench& bench = *m_lightBench;
  const LightBenchStep step = bench.Advance(m_lightBenchReading);
  if (step.finished)
  {
    FinishLightBench();
    m_window.RequestRedraw();
    return;
  }
  if (step.invalidateShadows)
  {
    m_renderer.InvalidateShadows();
  }
  bench.Draw(m_ui, m_ui.Bounds());
  _result.redrawAfterSeconds = 0.0; // frame after frame, as fast as the display takes them
}

void Client::FinishLightBench()
{
  if (!m_lightBench.has_value())
  {
    return;
  }
  const LightBenchDevice device = {Utf8FromWide(m_device.AdapterName()),
                                   m_window.ClientWidthPixels(),
                                   m_window.ClientHeightPixels(),
                                   m_renderer.MeshesMultisampled(),
                                   m_renderer.MeshesDepthFirst(),
                                   m_renderer.LitRooms(),
                                   m_renderer.Wear(),
                                   m_renderer.LightsPerPart()};
  const std::string json = (*m_lightBench).Json(device);
  const bool textured = m_lightBench->MeasuresTextures();
  m_lightBench.reset();
  // Beside the run's other files, named by the moment it ended, in UTC.
  const auto ended = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
  const std::filesystem::path path =
    m_options.runFolder / std::format(L"{}-{:%Y%m%d-%H%M%S}.json", textured ? L"TextureMeasure" : L"LightMeasure", ended);
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(json.data(), static_cast<std::streamsize>(json.size()));
  file.close();
  const wchar_t* const measure = textured ? L"the parts' textures" : L"the lamps' lights";
  m_lightBenchDone = file.good() ? std::format(L"The measure of {} was written to {}.", measure, path.wstring())
                                 : std::format(L"The measure of {} could not be written to {}.", measure, path.wstring());
  if (textured)
  {
    m_measureTable = {};
    RestoreStationMeshes();
  }
}

void Client::ShowLightBenchDone()
{
  const NeuronClient::Rect inside = m_ui.Bounds().Inflated(-m_ui.SpacingPixels());
  static_cast<void>(m_ui.Label({inside.left, inside.top, inside.right - m_ui.TargetPixels(), inside.bottom}, m_lightBenchDone, m_ui.Body(),
                               m_ui.Colors().text));
  if (m_ui.CloseButton(NeuronClient::MakeId("light-bench-close"), inside) || m_ui.EscapePressed())
  {
    m_lightBenchDone.clear();
    m_window.RequestRedraw();
  }
}

void Client::ShowLightFaults()
{
  const std::size_t faults = m_renderer.LastShadowFaults();
  if (faults == 0 || (!m_dev.Enabled() && !m_lightBench.has_value()))
  {
    return;
  }
  const NeuronClient::Rect inside = m_ui.Bounds().Inflated(-m_ui.SpacingPixels());
  const std::wstring fault =
    std::format(L"{} of {} lamp lights have no shadow map and are not drawn (ADR-078).", faults, m_renderer.LastLightCount());
  static_cast<void>(
    m_ui.Label({inside.left, inside.bottom - m_ui.TargetPixels(), inside.right, inside.bottom}, fault, m_ui.Body(), m_ui.Colors().warning));
}

const CommonLogic::StarSystem& Client::SystemOf(const SeatFeed& _feed)
{
  // The map follows the run: the system its brief names, made again when it changes (ADR-035).
  const CommonLogic::SystemKind kind = _feed.brief != nullptr ? _feed.brief->system : CommonLogic::SystemKind::Arden;
  return m_system.Of(kind, _feed.view, _feed.now);
}

double Client::ShowBase()
{
  // The first week: the system screen, over what the seat was told (SA.8, ADR-037). It opens on the
  // seat's own outpost (ADR-034), and shows the home group's map until the view has heard of one.
  SeatFeed seat = m_runHost.seat();
  seat.now = m_clock.Now();
  seat.absence = m_visits.LastAbsence();
  seat.system = &SystemOf(seat);
  const std::optional<BodyCard> before = m_systemScreen.ShownCard();
  const SystemScreenResult result = m_systemScreen.Show(m_ui, m_ui.Bounds(), seat, m_runHost.orders, m_ui.Now());
  m_systemShown = true;
  m_orderSent = result.queued;
  // The world events the outpost's screen shows, placed where they are drawn; none while the player is away (D329).
  m_sound.HearBase(m_hearing ? m_systemScreen.BaseHearingNow() : std::nullopt);
  if (result.settingsChanged)
  {
    m_sound.Apply(m_systemScreen.CurrentSettings());
  }
  if (result.settingsKeep && !m_settingsFile.empty() && !WriteSettings(m_settingsFile, m_systemScreen.CurrentSettings()))
  {
    OutputDebugStringW(std::format(L"Vector:Zero settings: {} could not be written.\n", m_settingsFile.wstring()).c_str());
  }
  if (result.quit)
  {
    // The loop ends on it and Finish saves the run, as for Alt+F4 (D439).
    m_window.RequestClose();
  }
  // The map's use, for MapUse.csv (D225): its tab on screen, and each card opened on it.
  const std::optional<BodyCard>& after = m_systemScreen.ShownCard();
  const bool opened = after.has_value() && (!before.has_value() || !after->SameSubject(*before));
  m_mapUse.Frame(MomentNow().wallMilliseconds, m_systemScreen.Tab() == SystemTab::SystemMap, opened);
  if (result.queued)
  {
    m_window.RequestRedraw();
  }
  m_glideDueMilliseconds = result.redrawAfterWallMilliseconds;
  return result.redrawAfterSimSeconds;
}

std::optional<std::int64_t> Client::ShowArrival()
{
  if (!m_arrival.has_value())
  {
    return std::nullopt;
  }
  ArrivalScreen& arrival = *m_arrival;
  // The film runs from its first frame drawn (D370): a launch can take seconds after the save is read before it can draw,
  // and those seconds would otherwise come out of the black, the first line and its voice.
  if (!std::exchange(m_arrivalDrawn, true))
  {
    arrival.StartAt(m_ui.Now());
  }
  SeatFeed seat = m_runHost.seat();
  seat.system = &SystemOf(seat);
  const ArrivalResult result = arrival.Show(m_ui, m_ui.Bounds(), ArrivalBase(seat), m_ui.Now());
  m_sound.HearArrival(arrival.Hearing());
  if (result.begun)
  {
    BeginRun();
  }
  return result.redrawAfterMilliseconds;
}

void Client::BeginRun()
{
  const std::int64_t wall = WallClock::WallNow();
  // A new run's sim time starts now, as a new clock would have started it at launch without the arrival (RunStartsAt);
  // a restored run keeps its saved anchor. Its saves are timed from now, so the first is the save a launch without
  // the arrival makes at the same moment, byte for byte.
  if (!m_runBegun)
  {
    m_clock.Anchor() = RunStartsAt(wall);
  }
  m_runBegun = true;
  // The music enters as the run begins: at the launch of a restored run, and at the lights of a new one (D330).
  m_sound.StartBackground();
  if (m_runSaved)
  {
    m_savePolicy.emplace(wall);
  }
  if (m_attending)
  {
    m_visits.Attend(MomentNow());
  }
}

void Client::PassOnVisits()
{
  for (const Visit& visit : m_visits.TakeFinished())
  {
    VisitCounts counts;
    if (m_runHost.seat)
    {
      const SeatFeed feed = m_runHost.seat();
      if (feed.view != nullptr)
      {
        counts.actionsTaken = DecisionsSent(*feed.view, visit.start.sim, visit.end.sim);
      }
    }
    const MapUse mapUse = m_mapUse.Take(visit.start.wallMilliseconds, visit.end.wallMilliseconds);
    // A run that is not saved, beside a kept one, is not logged either (ADR-035).
    if (m_visitLog && m_savePolicy.has_value())
    {
      m_visitLog(MakeVisitRecord(
        visit, m_marks, counts,
        {WallClock::UtcOffsetMinutesAt(visit.start.wallMilliseconds), WallClock::UtcOffsetMinutesAt(visit.end.wallMilliseconds)}));
    }
    if (m_mapUseLog && m_savePolicy.has_value())
    {
      m_mapUseLog(visit.start.sim, mapUse);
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
  if (m_savePolicy.has_value() && m_runHost.save)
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
  // The run back from its catch-up, if it is still lent, before it is saved.
  static_cast<void>(ReturnRun(false));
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
  if (!m_savePolicy.has_value() || !m_runHost.save)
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
  m_metrics.interaction = m_window.Interaction();
  // Two fingers are classified on their first 8 mm as a pinch, a twist or a tilt (D200, ADR-045).
  m_window.SetGestureDesc({m_metrics.Pixels(NeuronClient::PAN_SLOP_MILLIMETERS), NeuronClient::LONG_PRESS_MILLISECONDS,
                           m_metrics.Pixels(NeuronClient::TWO_FINGER_CLASSIFY_MILLIMETERS)});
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
