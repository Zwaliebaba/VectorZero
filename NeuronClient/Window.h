#pragma once

#include "WindowsHeaders.h"

#include <cstdint>

namespace NeuronClient
{

/// The one top-level window, per-monitor DPI aware (version 2). It can open borderless full screen
/// or as a resizable window, and F11 and Alt+Enter switch between the two. It does not draw: it pumps messages and reports what
/// the owner has to do next — redraw, resize, or quit. It never asks to redraw on its own, so a
/// window whose contents have not changed costs the GPU nothing (MvpPlan 3.9).
class Window
{
public:
  struct Desc
  {
    const wchar_t* title;
    std::uint32_t widthDips; // client area when windowed, in device-independent pixels
    std::uint32_t heightDips;
    bool fullScreen; // open borderless full screen on the monitor the window opens on
  };

  Window() noexcept = default;
  ~Window() noexcept;

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  /// Creates and shows the window. Sets the process to per-monitor DPI awareness (version 2)
  /// first, in code rather than in a manifest.
  [[nodiscard]] bool Create(HINSTANCE _instance, const Desc& _desc, int _showCommand) noexcept;

  /// Waits for at least one message, then dispatches every message that is waiting. Returns false
  /// once the window has been closed and the message loop should end.
  [[nodiscard]] bool WaitAndDispatch() noexcept;

  /// True, once, after something asked for the window to be drawn again.
  [[nodiscard]] bool TakeRedrawRequest() noexcept;

  /// True, once, after the client area changed size; the new size is in pixels.
  [[nodiscard]] bool TakeResize(std::uint32_t& _widthPixels, std::uint32_t& _heightPixels) noexcept;

  void ToggleFullScreen() noexcept;

  [[nodiscard]] HWND Handle() const noexcept
  {
    return m_handle;
  }
  [[nodiscard]] bool IsMinimized() const noexcept
  {
    return m_minimized;
  }
  [[nodiscard]] bool IsFullScreen() const noexcept
  {
    return m_fullScreen;
  }
  [[nodiscard]] std::uint32_t ClientWidthPixels() const noexcept
  {
    return m_clientWidthPixels;
  }
  [[nodiscard]] std::uint32_t ClientHeightPixels() const noexcept
  {
    return m_clientHeightPixels;
  }

  /// Pixels per device-independent pixel on the monitor the window is on: 1.0 at 96 DPI.
  [[nodiscard]] float DpiScale() const noexcept;

private:
  static LRESULT CALLBACK WindowProc(HWND _handle, UINT _message, WPARAM _wParam, LPARAM _lParam) noexcept;
  LRESULT HandleMessage(UINT _message, WPARAM _wParam, LPARAM _lParam) noexcept;
  void OnClientResized() noexcept;

  HWND m_handle = nullptr;
  WINDOWPLACEMENT m_placementBeforeFullScreen = {};
  std::uint32_t m_clientWidthPixels = 0;
  std::uint32_t m_clientHeightPixels = 0;
  bool m_fullScreen = false;
  bool m_minimized = false;
  bool m_redrawRequested = false;
  bool m_resized = false;
  bool m_closed = false;
};

} // namespace NeuronClient
