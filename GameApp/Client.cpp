#include "pch.h"

#include "Client.h"

#include "Monitor.h"

#include <chrono>
#include <cmath>
#include <format>
#include <string>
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

} // namespace

Client::Client()
  : m_ui([this](std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidthPixels)
         { return m_text.Measure(_text, _style, _maxWidthPixels); })
{
}

int Client::Run(HINSTANCE _instance, int _showCommand)
{
  // The game opens borderless full screen (ADR-002); F11, Alt+Enter and the workbench's button
  // give a window of this size.
  const NeuronClient::Window::Desc windowDesc = {WINDOW_TITLE, INITIAL_WIDTH_DIPS, INITIAL_HEIGHT_DIPS, true};
  if (!m_window.Create(_instance, windowDesc, _showCommand))
  {
    MessageBoxW(nullptr, L"The window could not be created.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }

  if (!m_device.Create() || !m_swapChain.Create(m_device, m_window.Handle(), m_window.ClientWidthPixels(), m_window.ClientHeightPixels()) ||
      !m_renderer.Create(m_device))
  {
    MessageBoxW(m_window.Handle(), L"No Direct3D 12 device could be created on this machine.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }
  if (!m_text.Create())
  {
    MessageBoxW(m_window.Handle(), L"DirectWrite could not be started.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }
  RefreshMetrics();

  // Draw only when something changed. A window that is left alone costs the GPU nothing.
  while (m_window.WaitAndDispatch())
  {
    if (m_window.TakeMonitorChange())
    {
      RefreshMetrics();
    }

    std::uint32_t widthPixels = 0;
    std::uint32_t heightPixels = 0;
    if (m_window.TakeResize(widthPixels, heightPixels) && !m_swapChain.Resize(widthPixels, heightPixels) && m_device.IsLost())
    {
      ReportDeviceLost();
      return EXIT_DEVICE_LOST;
    }

    if (m_window.TakeRedrawRequest() && !Redraw())
    {
      ReportDeviceLost();
      return EXIT_DEVICE_LOST;
    }
  }

  return EXIT_OK;
}

bool Client::Redraw()
{
  const std::vector<NeuronClient::InputEvent> input = m_window.TakeInput();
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
  const WorkbenchResult result = m_workbench.Show(m_ui, m_stats, m_clock.Now(), m_window.IsFullScreen());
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
    m_window.RequestRedrawAfter(static_cast<std::uint32_t>(std::lround(*result.redrawAfterSeconds * 1000.0)));
  }
  return true;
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
