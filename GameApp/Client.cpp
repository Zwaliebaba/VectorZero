#include "pch.h"

#include "Client.h"

namespace GameApp
{

namespace
{

constexpr const wchar_t* WINDOW_TITLE = L"Vector:Zero";
constexpr std::uint32_t INITIAL_WIDTH_DIPS = 1280;
constexpr std::uint32_t INITIAL_HEIGHT_DIPS = 800;

// Deep space, a little blue: the colour behind everything until there is something to draw.
constexpr NeuronClient::SwapChain::Color BACKGROUND_COLOR = {0.015f, 0.022f, 0.045f, 1.0f};

constexpr int EXIT_OK = 0;
constexpr int EXIT_STARTUP_FAILED = 1;
constexpr int EXIT_DEVICE_LOST = 2;

} // namespace

int Client::Run(HINSTANCE _instance, int _showCommand) noexcept
{
  // The game opens borderless full screen (ADR-002); F11 and Alt+Enter give a window of this size.
  const NeuronClient::Window::Desc windowDesc = {WINDOW_TITLE, INITIAL_WIDTH_DIPS, INITIAL_HEIGHT_DIPS, true};
  if (!m_window.Create(_instance, windowDesc, _showCommand))
  {
    MessageBoxW(nullptr, L"The window could not be created.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }

  if (!m_device.Create() || !m_swapChain.Create(m_device, m_window.Handle(), m_window.ClientWidthPixels(), m_window.ClientHeightPixels()))
  {
    MessageBoxW(m_window.Handle(), L"No Direct3D 12 device could be created on this machine.", WINDOW_TITLE, MB_OK | MB_ICONERROR);
    return EXIT_STARTUP_FAILED;
  }

  // Draw only when something changed. A window that is left alone costs the GPU nothing.
  while (m_window.WaitAndDispatch())
  {
    std::uint32_t widthPixels = 0;
    std::uint32_t heightPixels = 0;
    if (m_window.TakeResize(widthPixels, heightPixels) && !m_swapChain.Resize(widthPixels, heightPixels))
    {
      if (m_device.IsLost())
      {
        ReportDeviceLost();
        return EXIT_DEVICE_LOST;
      }
    }

    if (m_window.TakeRedrawRequest() && !Redraw())
    {
      ReportDeviceLost();
      return EXIT_DEVICE_LOST;
    }
  }

  return EXIT_OK;
}

bool Client::Redraw() noexcept
{
  if (m_window.IsMinimized())
  {
    return true;
  }
  return m_swapChain.ClearAndPresent(BACKGROUND_COLOR) != NeuronClient::FrameResult::DeviceLost;
}

void Client::ReportDeviceLost() const noexcept
{
  // Recovering the device is not in the MVP (MvpPlan 3.9). Once there is a run to save, it is saved
  // before this message; in stage 0 there is nothing to save.
  MessageBoxW(m_window.Handle(),
              L"The graphics device was lost, for example because its driver was updated or restarted. Vector:Zero will close.",
              WINDOW_TITLE, MB_OK | MB_ICONWARNING);
}

} // namespace GameApp
