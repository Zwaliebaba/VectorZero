#pragma once

#include "WindowsHeaders.h"

#include "GraphicsDevice.h"
#include "SwapChain.h"
#include "Window.h"

namespace GameApp
{

/// The client half of VectorZero.exe: the window, the device and the loop that ties them together.
/// In stage 0 it opens a window and clears it; the screens arrive later. It never reaches into
/// GameLogic (ADR-001): what it learns of the world will come to it as messages.
class Client
{
public:
  /// Runs until the window is closed or the graphics device is lost. Returns the process exit code.
  [[nodiscard]] int Run(HINSTANCE _instance, int _showCommand) noexcept;

private:
  [[nodiscard]] bool Redraw() noexcept;
  void ReportDeviceLost() const noexcept;

  NeuronClient::Window m_window;
  NeuronClient::GraphicsDevice m_device;
  NeuronClient::SwapChain m_swapChain;
};

} // namespace GameApp
