#pragma once

#include "WindowsHeaders.h"

#include "Color.h"
#include "GestureRecognizer.h"
#include "Input.h"
#include "ScreenMetrics.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace NeuronClient
{

/// The one top-level window, per-monitor DPI aware (version 2). It can open borderless full screen
/// or as a resizable window, and F11 and Alt+Enter switch between the two. It does not draw: it
/// pumps messages and reports what the owner has to do next — redraw, resize, read input, or quit.
/// It asks to redraw only on input, on a change of size, or when the owner asked for it, so a
/// window whose contents have not changed costs the GPU nothing (MvpPlan 3.9).
///
/// Touch, pen and mouse all arrive as WM_POINTER messages (EnableMouseInPointer) and go through one
/// GestureRecognizer; the keys the interface uses arrive as KeyDown events (MvpPlan 3.10).
///
/// Until the owner says a frame has been presented, the window paints its own background, the game's,
/// so that from the moment it is shown it is never white (ADR-081).
class Window
{
public:
  struct Desc
  {
    const wchar_t* title;
    std::uint32_t widthDips; // client area when windowed, in device-independent pixels
    std::uint32_t heightDips;
    bool fullScreen;  // open borderless full screen on the monitor the window opens on
    Color background; // what the window shows before the first frame is presented
  };

  Window() noexcept;
  ~Window() noexcept;

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  /// Creates and shows the window. Sets the process to per-monitor DPI awareness (version 2)
  /// first, in code rather than in a manifest.
  [[nodiscard]] bool Create(HINSTANCE _instance, const Desc& _desc, int _showCommand) noexcept;

  /// Waits for at least one message, then dispatches every message that is waiting. Returns false
  /// once the window has been closed and the message loop should end. A closed window is still
  /// there until the Window is destroyed, so that a swap chain on it can be released first.
  [[nodiscard]] bool WaitAndDispatch() noexcept;

  /// Dispatches messages as they come until _event is signalled, so that the window stays painted and
  /// answers while the owner waits for work on another thread. Returns false if the window was closed
  /// meanwhile, and _event is not waited for any longer; true once _event is signalled, or if the wait
  /// itself cannot be made, when the owner is left to wait for the work without the messages.
  [[nodiscard]] bool DispatchUntil(HANDLE _event) noexcept;

  /// The owner presented a frame: from now on the swap chain covers the client area, and the window
  /// paints nothing of its own.
  void FramePresented() noexcept
  {
    m_framePresented = true;
  }

  /// True, once, after something asked for the window to be drawn again.
  [[nodiscard]] bool TakeRedrawRequest() noexcept;

  /// True, once, after the client area changed size; the new size is in pixels.
  [[nodiscard]] bool TakeResize(std::uint32_t& _widthPixels, std::uint32_t& _heightPixels) noexcept;

  /// True, once, after the window moved to another monitor, or the monitors were rearranged.
  [[nodiscard]] bool TakeMonitorChange() noexcept;

  /// The input since the last call, oldest first.
  [[nodiscard]] std::vector<InputEvent> TakeInput();

  /// Asks for the window to close, as Alt+F4 or its title bar's cross does: WaitAndDispatch returns false once the
  /// message is dispatched.
  void RequestClose() noexcept;

  /// Asks for a redraw as soon as the message loop next runs.
  void RequestRedraw() noexcept;

  /// Asks for a redraw after _milliseconds, unless one is asked for sooner. A later call replaces an
  /// earlier one.
  void RequestRedrawAfter(std::uint32_t _milliseconds) noexcept;

  /// The slop and long-press time of the gestures, in this monitor's pixels.
  void SetGestureDesc(const GestureRecognizer::Desc& _desc) noexcept;

  void ToggleFullScreen() noexcept;

  [[nodiscard]] HWND Handle() const noexcept
  {
    return m_handle;
  }
  [[nodiscard]] HMONITOR Monitor() const noexcept
  {
    return m_monitor;
  }
  [[nodiscard]] bool IsMinimized() const noexcept
  {
    return m_minimized;
  }
  /// True while the window has the keyboard focus.
  [[nodiscard]] bool ReducedMotion() const noexcept
  {
    return m_reducedMotion;
  }
  [[nodiscard]] bool IsFocused() const noexcept
  {
    return m_focused;
  }
  /// True from the system's notice that it is about to sleep until its notice that it has woken (PBT_APMSUSPEND and
  /// PBT_APMRESUMEAUTOMATIC).
  [[nodiscard]] bool IsSuspended() const noexcept
  {
    return m_suspended;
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

  /// How the machine is being used, as Windows says it (ADR-048). Read when the window is created and
  /// again when Windows says it changed, which also counts as a monitor change, so that the owner
  /// works its metrics out again.
  [[nodiscard]] InteractionMode Interaction() const noexcept
  {
    return m_interaction;
  }

  /// Pixels per device-independent pixel on the monitor the window is on: 1.0 at 96 DPI.
  [[nodiscard]] float DpiScale() const noexcept;

  /// During passive playback, hide an idle mouse only outside the active control. Pass no control to restore it.
  void UpdatePlaybackCursor(const std::optional<Rect>& _control) noexcept;

private:
  void RestoreCursor() noexcept;
  static LRESULT CALLBACK WindowProc(HWND _handle, UINT _message, WPARAM _wParam, LPARAM _lParam) noexcept;
  [[nodiscard]] LRESULT HandleMessage(UINT _message, WPARAM _wParam, LPARAM _lParam);
  [[nodiscard]] bool HandlePointer(UINT _message, WPARAM _wParam, LPARAM _lParam);
  [[nodiscard]] bool HandleKey(WPARAM _key, LPARAM _flags, InputKind _kind);
  void EndRightDrag();
  void ArmLongPress() noexcept;
  void OnClientResized() noexcept;
  void CheckMonitor() noexcept;
  void CheckInteraction() noexcept;

  HWND m_handle = nullptr;
  HMONITOR m_monitor = nullptr;
  GestureRecognizer m_gestures;
  std::vector<InputEvent> m_input;
  WINDOWPLACEMENT m_placementBeforeFullScreen = {};
  std::uint32_t m_clientWidthPixels = 0;
  std::uint32_t m_clientHeightPixels = 0;
  bool m_fullScreen = false;
  bool m_minimized = false;
  bool m_reducedMotion = false;
  bool m_focused = false;
  bool m_suspended = false;
  bool m_redrawRequested = false;
  bool m_resized = false;
  bool m_monitorChanged = false;
  InteractionMode m_interaction = InteractionMode::Touch;
  std::uint64_t m_cursorActiveAt = 0;
  bool m_cursorHidden = false;
  bool m_mouseCaptured = false;
  std::optional<Point> m_rightDragAt; // the right button is dragging the 3D view's turn and tilt (D200)
  std::vector<InputEvent> m_keysDown; // the keys pressed and not yet let go, to let go if the window loses the keyboard
  bool m_closed = false;
  bool m_framePresented = false;
};

} // namespace NeuronClient
