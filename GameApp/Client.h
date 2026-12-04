#pragma once

#include "WindowsHeaders.h"

#include "DrawList.h"
#include "FrameStats.h"
#include "GraphicsDevice.h"
#include "Renderer.h"
#include "ScreenMetrics.h"
#include "SwapChain.h"
#include "TextSystem.h"
#include "Ui.h"
#include "WallClock.h"
#include "Window.h"
#include "Workbench.h"

namespace GameApp
{

/// The client half of VectorZero.exe: the window, the device and the loop that ties them together.
/// It draws a frame when there is input, when the window changed, or when something on screen moves
/// on its own, and at no other time (MvpPlan 3.9). It never reaches into GameLogic (ADR-001): what
/// it learns of the world will come to it as messages.
class Client
{
public:
  Client();

  /// Runs until the window is closed or the graphics device is lost. Returns the process exit code.
  [[nodiscard]] int Run(HINSTANCE _instance, int _showCommand);

private:
  /// Builds the interface from the input since the last frame and draws it. False when the device
  /// was lost.
  [[nodiscard]] bool Redraw();
  void RefreshMetrics();
  void ReportDeviceLost() const noexcept;

  // Declared in this order so that they are destroyed in the reverse: the swap chain waits for the
  // GPU to finish before the renderer's resources go, and the device goes last.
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
};

} // namespace GameApp
