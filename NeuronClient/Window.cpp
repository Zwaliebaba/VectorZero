#include "pch.h"

#include <unknwn.h>

#include <UIViewSettingsInterop.h>

#include <winrt/base.h>
#include <winrt/Windows.UI.ViewManagement.h>

#include "Window.h"

#include "ScreenMetrics.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

namespace NeuronClient
{

namespace
{

constexpr const wchar_t* WINDOW_CLASS_NAME = L"NeuronClientWindow";
// The window property that carries the Window object. A property holds a pointer, where
// GWLP_USERDATA would hold an integer that has to be cast back into one.
constexpr const wchar_t* OWNER_PROPERTY = L"NeuronClient.Window";
constexpr UINT DEFAULT_DPI = USER_DEFAULT_SCREEN_DPI;
constexpr DWORD WINDOWED_STYLE = WS_OVERLAPPEDWINDOW;
constexpr DWORD FULL_SCREEN_STYLE = WS_POPUP;
constexpr UINT_PTR LONG_PRESS_TIMER = 1;
constexpr UINT_PTR REDRAW_TIMER = 2;
constexpr std::uint64_t LONGEST_TIMER_MILLISECONDS = 60'000;

/// How the machine behind _window is being used (ADR-048). A machine with no touch screen is used with
/// a pointer. One with a touch screen is used as Windows' own interaction mode says: Touch while it is
/// a tablet, Mouse while its keyboard is attached. Where Windows cannot be asked, Touch, which is the
/// layout as it was before the mode was read.
[[nodiscard]] InteractionMode ReadInteractionMode(HWND _window) noexcept
{
  if (GetSystemMetrics(SM_MAXIMUMTOUCHES) == 0)
  {
    return InteractionMode::Mouse;
  }
  try
  {
    using winrt::Windows::UI::ViewManagement::UIViewSettings;
    using winrt::Windows::UI::ViewManagement::UserInteractionMode;
    // A desktop window has no CoreWindow, so its view settings come through the interop factory.
    const winrt::com_ptr<IUIViewSettingsInterop> interop = winrt::get_activation_factory<UIViewSettings, IUIViewSettingsInterop>();
    UIViewSettings settings{nullptr};
    winrt::check_hresult(interop->GetForWindow(_window, winrt::guid_of<UIViewSettings>(), winrt::put_abi(settings)));
    return settings.UserInteractionMode() == UserInteractionMode::Touch ? InteractionMode::Touch : InteractionMode::Mouse;
  }
  catch (...)
  {
    return InteractionMode::Touch;
  }
}

/// A WM_POINTER or wheel message carries its point in screen coordinates.
[[nodiscard]] Point ClientPoint(HWND _handle, LPARAM _lParam) noexcept
{
  POINT point = {static_cast<short>(LOWORD(_lParam)), static_cast<short>(HIWORD(_lParam))};
  ScreenToClient(_handle, &point);
  return {static_cast<float>(point.x), static_cast<float>(point.y)};
}

/// _color as GDI's 8 bits a channel, as the swap chain's clear writes it into its 8-bit target.
[[nodiscard]] COLORREF GdiColor(const Color& _color) noexcept
{
  const auto channel = [](float _value) { return static_cast<BYTE>(std::lround(std::clamp(_value, 0.0f, 1.0f) * 255.0f)); };
  return RGB(channel(_color.red), channel(_color.green), channel(_color.blue));
}

/// The class, registered once a process, its background brush _background's: what DefWindowProc
/// erases with until the first frame is presented. The system deletes a class's brush with the class.
bool RegisterWindowClass(HINSTANCE _instance, const Color& _background) noexcept
{
  WNDCLASSEXW windowClass = {};
  if (GetClassInfoExW(_instance, WINDOW_CLASS_NAME, &windowClass) != FALSE)
  {
    return true;
  }

  windowClass.cbSize = sizeof(windowClass);
  windowClass.style = CS_HREDRAW | CS_VREDRAW;
  windowClass.lpfnWndProc = DefWindowProcW;
  windowClass.hInstance = _instance;
  windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  windowClass.hbrBackground = CreateSolidBrush(GdiColor(_background));
  windowClass.lpszClassName = WINDOW_CLASS_NAME;
  if (RegisterClassExW(&windowClass) != 0)
  {
    return true;
  }
  if (windowClass.hbrBackground != nullptr)
  {
    DeleteObject(windowClass.hbrBackground);
  }
  return false;
}

} // namespace

namespace
{
[[nodiscard]] bool ReducedMotionRequested() noexcept
{
  BOOL enabled = TRUE;
  return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0) != FALSE && enabled == FALSE;
}
} // namespace

Window::Window() noexcept
  : m_gestures({static_cast<float>(PAN_SLOP_MILLIMETERS * NominalPixelsPerMillimeter(1.0f)), LONG_PRESS_MILLISECONDS})
{
  m_reducedMotion = ReducedMotionRequested();
}

Window::~Window() noexcept
{
  if (m_handle != nullptr)
  {
    RemovePropW(m_handle, OWNER_PROPERTY);
    DestroyWindow(m_handle);
    m_handle = nullptr;
  }
}

bool Window::Create(HINSTANCE _instance, const Desc& _desc, int _showCommand) noexcept
{
  // Fails harmlessly when the awareness was already set for this process.
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

  // The mouse comes through WM_POINTER as touch and pen do, so that all three share one path.
  EnableMouseInPointer(TRUE);

  if (!RegisterWindowClass(_instance, _desc.background))
  {
    return false;
  }

  m_handle = CreateWindowExW(0, WINDOW_CLASS_NAME, _desc.title, WINDOWED_STYLE, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                             nullptr, nullptr, _instance, nullptr);
  if (m_handle == nullptr)
  {
    return false;
  }

  SetPropW(m_handle, OWNER_PROPERTY, this);
  SetWindowLongPtrW(m_handle, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Window::WindowProc));

  // Size the client area in device-independent pixels on whichever monitor the window opened on.
  const UINT dpi = GetDpiForWindow(m_handle);
  RECT frame = {0, 0, MulDiv(static_cast<int>(_desc.widthDips), static_cast<int>(dpi), static_cast<int>(DEFAULT_DPI)),
                MulDiv(static_cast<int>(_desc.heightDips), static_cast<int>(dpi), static_cast<int>(DEFAULT_DPI))};
  AdjustWindowRectExForDpi(&frame, WINDOWED_STYLE, FALSE, 0, dpi);
  SetWindowPos(m_handle, nullptr, 0, 0, frame.right - frame.left, frame.bottom - frame.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

  // Full screen before the window is first shown, so that it never flashes up windowed. The
  // windowed placement just set is the one F11 returns to.
  if (_desc.fullScreen)
  {
    ToggleFullScreen();
  }

  ShowWindow(m_handle, _showCommand);
  // Painted now, with the background, rather than when the owner's loop first runs, which is after the
  // device and the models are made (ADR-081).
  UpdateWindow(m_handle);
  m_monitor = MonitorFromWindow(m_handle, MONITOR_DEFAULTTONEAREST);
  m_interaction = ReadInteractionMode(m_handle);
  OnClientResized();
  m_redrawRequested = true;
  return true;
}

bool Window::WaitAndDispatch() noexcept
{
  MSG message = {};
  if (GetMessageW(&message, nullptr, 0, 0) <= 0)
  {
    return false;
  }

  do
  {
    if (message.message == WM_QUIT)
    {
      return false;
    }
    TranslateMessage(&message);
    DispatchMessageW(&message);
  } while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE) != FALSE);

  return !m_closed;
}

bool Window::DispatchUntil(HANDLE _event) noexcept
{
  for (;;)
  {
    MSG message = {};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE) != FALSE)
    {
      if (message.message == WM_QUIT)
      {
        return false;
      }
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
    if (m_closed)
    {
      return false;
    }
    const DWORD woken = MsgWaitForMultipleObjectsEx(1, &_event, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    // Signalled; or a wait that cannot be made, after which the owner waits for the work without the messages.
    if (woken != WAIT_OBJECT_0 + 1)
    {
      return true;
    }
  }
}

bool Window::TakeRedrawRequest() noexcept
{
  const bool requested = m_redrawRequested;
  m_redrawRequested = false;
  return requested;
}

bool Window::TakeResize(std::uint32_t& _widthPixels, std::uint32_t& _heightPixels) noexcept
{
  if (!m_resized)
  {
    return false;
  }
  m_resized = false;
  _widthPixels = m_clientWidthPixels;
  _heightPixels = m_clientHeightPixels;
  return true;
}

bool Window::TakeMonitorChange() noexcept
{
  return std::exchange(m_monitorChanged, false);
}

std::vector<InputEvent> Window::TakeInput()
{
  return std::exchange(m_input, {});
}

void Window::RequestClose() noexcept
{
  if (m_handle != nullptr)
  {
    PostMessageW(m_handle, WM_CLOSE, 0, 0);
  }
}

void Window::RequestRedraw() noexcept
{
  // Through WM_PAINT, so that a loop waiting for a message wakes up for it.
  if (m_handle != nullptr)
  {
    InvalidateRect(m_handle, nullptr, FALSE);
  }
}

void Window::RequestRedrawAfter(std::uint32_t _milliseconds) noexcept
{
  if (m_handle != nullptr)
  {
    SetTimer(m_handle, REDRAW_TIMER, std::max<UINT>(USER_TIMER_MINIMUM, _milliseconds), nullptr);
  }
}

void Window::SetGestureDesc(const GestureRecognizer::Desc& _desc) noexcept
{
  m_gestures.SetDesc(_desc);
}

void Window::ToggleFullScreen() noexcept
{
  if (m_handle == nullptr)
  {
    return;
  }

  if (!m_fullScreen)
  {
    m_placementBeforeFullScreen.length = sizeof(m_placementBeforeFullScreen);
    GetWindowPlacement(m_handle, &m_placementBeforeFullScreen);
    if (m_placementBeforeFullScreen.showCmd == SW_HIDE)
    {
      // Entered before the window was first shown: coming back must show it, not hide it.
      m_placementBeforeFullScreen.showCmd = SW_SHOWNORMAL;
    }

    MONITORINFO monitor = {};
    monitor.cbSize = sizeof(monitor);
    GetMonitorInfoW(MonitorFromWindow(m_handle, MONITOR_DEFAULTTONEAREST), &monitor);

    SetWindowLongPtrW(m_handle, GWL_STYLE, static_cast<LONG_PTR>(FULL_SCREEN_STYLE | WS_VISIBLE));
    SetWindowPos(m_handle, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top, monitor.rcMonitor.right - monitor.rcMonitor.left,
                 monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    m_fullScreen = true;
  }
  else
  {
    SetWindowLongPtrW(m_handle, GWL_STYLE, static_cast<LONG_PTR>(WINDOWED_STYLE | WS_VISIBLE));
    SetWindowPlacement(m_handle, &m_placementBeforeFullScreen);
    SetWindowPos(m_handle, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER);
    m_fullScreen = false;
  }

  m_redrawRequested = true;
}

float Window::DpiScale() const noexcept
{
  if (m_handle == nullptr)
  {
    return 1.0f;
  }
  return static_cast<float>(GetDpiForWindow(m_handle)) / static_cast<float>(DEFAULT_DPI);
}

LRESULT CALLBACK Window::WindowProc(HWND _handle, UINT _message, WPARAM _wParam, LPARAM _lParam) noexcept
{
  auto* window = static_cast<Window*>(GetPropW(_handle, OWNER_PROPERTY));
  if (window == nullptr)
  {
    return DefWindowProcW(_handle, _message, _wParam, _lParam);
  }
  // Nothing may be thrown back into Windows. Input is the only thing here that allocates; if that
  // fails, the message is handled as Windows would have handled it.
  try
  {
    // What this message adds to the input happened now: it is stamped so that the view eases to it
    // at the time it happened, not the time it is read (Game/System-Map.md 2.19, M9).
    const std::size_t before = window->m_input.size();
    const LRESULT handled = window->HandleMessage(_message, _wParam, _lParam);
    if (window->m_input.size() > before)
    {
      const std::int64_t now = MonotonicMilliseconds();
      for (std::size_t index = before; index < window->m_input.size(); ++index)
      {
        window->m_input[index].timeMilliseconds = now;
      }
    }
    return handled;
  }
  catch (...)
  {
    return DefWindowProcW(_handle, _message, _wParam, _lParam);
  }
}

void Window::RestoreCursor() noexcept
{
  m_cursorActiveAt = GetTickCount64();
  if (std::exchange(m_cursorHidden, false))
  {
    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
  }
}

void Window::UpdatePlaybackCursor(const std::optional<Rect>& _control) noexcept
{
  constexpr std::uint64_t IDLE_MILLISECONDS = 1'500;
  if (m_cursorActiveAt == 0 || !_control.has_value() || !m_focused || m_mouseCaptured || m_gestures.IsTracking())
  {
    RestoreCursor();
    return;
  }
  if (GetTickCount64() - m_cursorActiveAt < IDLE_MILLISECONDS)
  {
    return;
  }
  POINT point = {};
  RECT client = {};
  if (!GetCursorPos(&point) || WindowFromPoint(point) != m_handle || !ScreenToClient(m_handle, &point) ||
      !GetClientRect(m_handle, &client) || !PtInRect(&client, point) ||
      _control->Contains({static_cast<float>(point.x), static_cast<float>(point.y)}))
  {
    RestoreCursor();
    return;
  }
  if (!std::exchange(m_cursorHidden, true))
  {
    SetCursor(nullptr);
  }
}

LRESULT Window::HandleMessage(UINT _message, WPARAM _wParam, LPARAM _lParam)
{
  switch (_message)
  {
  case WM_SETCURSOR:
    if (m_cursorHidden && LOWORD(_lParam) == HTCLIENT)
    {
      SetCursor(nullptr);
      return TRUE;
    }
    break;

  case WM_MOUSEMOVE:
    RestoreCursor();
    break;

  case WM_POINTERDOWN:
  case WM_POINTERUPDATE:
  case WM_POINTERUP:
  case WM_POINTERCAPTURECHANGED:
    RestoreCursor();
    if (HandlePointer(_message, _wParam, _lParam))
    {
      return 0;
    }
    break;

  case WM_POINTERWHEEL:
  case WM_MOUSEWHEEL:
  {
    RestoreCursor();
    InputEvent wheel;
    wheel.kind = InputKind::Wheel;
    wheel.position = ClientPoint(m_handle, _lParam);
    wheel.wheelNotches = static_cast<float>(GET_WHEEL_DELTA_WPARAM(_wParam)) / static_cast<float>(WHEEL_DELTA);
    m_input.push_back(wheel);
    m_redrawRequested = true;
    return 0;
  }

  case WM_TIMER:
    if (_wParam == LONG_PRESS_TIMER)
    {
      KillTimer(m_handle, LONG_PRESS_TIMER);
      const std::size_t before = m_input.size();
      m_gestures.Tick(GetTickCount64(), m_input);
      m_redrawRequested = m_redrawRequested || m_input.size() != before;
      ArmLongPress();
      return 0;
    }
    if (_wParam == REDRAW_TIMER)
    {
      KillTimer(m_handle, REDRAW_TIMER);
      m_redrawRequested = true;
      return 0;
    }
    break;

  case WM_MOVE:
    CheckMonitor();
    break;

  case WM_SETTINGCHANGE:
  {
    m_reducedMotion = ReducedMotionRequested();
    m_redrawRequested = true;
    // Windows names the setting that changed in a string the integer points at. A 2-in-1 whose keyboard
    // is folded back or attached sends one of these two.
    const auto* setting = reinterpret_cast<const wchar_t*>(_lParam); // NOLINT(performance-no-int-to-ptr)
    if (setting != nullptr &&
        (std::wstring_view(setting) == L"UserInteractionMode" || std::wstring_view(setting) == L"ConvertibleSlateMode"))
    {
      CheckInteraction();
    }
    break;
  }

  case WM_DISPLAYCHANGE:
    // A resolution or an arrangement changed: the metrics are worked out again even if the window
    // is still on the same monitor.
    m_monitorChanged = true;
    CheckMonitor();
    m_redrawRequested = true;
    break;

  case WM_PAINT:
    if (!m_framePresented)
    {
      // No frame yet: BeginPaint erases with the class's brush, the game's background (ADR-081).
      PAINTSTRUCT paint = {};
      if (BeginPaint(m_handle, &paint) != nullptr)
      {
        EndPaint(m_handle, &paint);
      }
    }
    else
    {
      ValidateRect(m_handle, nullptr);
    }
    m_redrawRequested = true;
    return 0;

  case WM_ERASEBKGND:
    // Before the first frame, the class's brush, by DefWindowProc. After it, the swap chain covers the
    // whole client area, and erasing it first would only flicker.
    if (!m_framePresented)
    {
      break;
    }
    return 1;

  case WM_SETFOCUS:
  case WM_KILLFOCUS:
    // The owner reads the change on its next pass through the loop; a redraw makes sure there is one.
    RestoreCursor();
    m_focused = (_message == WM_SETFOCUS);
    m_redrawRequested = true;
    // A key held as the keyboard goes elsewhere is never let go here: it is let go now (M5).
    for (InputEvent& held : m_keysDown)
    {
      held.kind = InputKind::KeyUp;
      held.repeat = false;
      m_input.push_back(held);
    }
    m_keysDown.clear();
    break;

  case WM_POWERBROADCAST:
    // The system is about to sleep, or has woken: the owner falls quiet before it sleeps, and comes back after (D329).
    if (_wParam == PBT_APMSUSPEND)
    {
      m_suspended = true;
      m_redrawRequested = true;
    }
    else if (_wParam == PBT_APMRESUMEAUTOMATIC || _wParam == PBT_APMRESUMESUSPEND)
    {
      m_suspended = false;
      m_redrawRequested = true;
    }
    break;

  case WM_SIZE:
    m_minimized = (_wParam == SIZE_MINIMIZED);
    OnClientResized();
    return 0;

  case WM_DPICHANGED:
  {
    // Windows passes the suggested rectangle as a pointer inside an integer; there is no other way to read it.
    const auto* suggested = reinterpret_cast<const RECT*>(_lParam); // NOLINT(performance-no-int-to-ptr)
    SetWindowPos(m_handle, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    m_monitorChanged = true;
    CheckMonitor();
    return 0;
  }

  case WM_KEYDOWN:
    if (_wParam == VK_F11)
    {
      ToggleFullScreen();
      return 0;
    }
    if (HandleKey(_wParam, _lParam, InputKind::KeyDown))
    {
      return 0;
    }
    break;

  case WM_KEYUP:
    if (HandleKey(_wParam, _lParam, InputKind::KeyUp))
    {
      return 0;
    }
    break;

  case WM_SYSKEYDOWN:
    // Alt+Enter, the other way every Windows game toggles full screen. Bit 29 of lParam is the
    // context code: set when Alt is held.
    if (_wParam == VK_RETURN && (_lParam & (1 << 29)) != 0)
    {
      ToggleFullScreen();
      return 0;
    }
    break;

  case WM_CLOSE:
    // Closing ends the message loop and nothing more. The window is destroyed by ~Window, after its
    // owner has released the swap chain: a flip-model present still queued for a window destroyed
    // under it may never complete, and the swap chain's wait for the GPU would then never end.
    m_closed = true;
    return 0;

  case WM_DESTROY:
    RemovePropW(m_handle, OWNER_PROPERTY);
    m_handle = nullptr;
    PostQuitMessage(0);
    return 0;

  default:
    break;
  }

  return DefWindowProcW(m_handle, _message, _wParam, _lParam);
}

bool Window::HandlePointer(UINT _message, WPARAM _wParam, LPARAM _lParam)
{
  const UINT32 pointerId = GET_POINTERID_WPARAM(_wParam);
  POINTER_INPUT_TYPE type = PT_POINTER;
  GetPointerType(pointerId, &type);
  const bool mouse = type == PT_MOUSE;
  const PointerSample sample = {pointerId, ClientPoint(m_handle, _lParam), GetTickCount64()};
  const std::size_t before = m_input.size();

  switch (_message)
  {
  case WM_POINTERDOWN:
    // The right button alone drags the 3D system view's turn and tilt (D200); the mouse's other
    // buttons do nothing yet.
    if (mouse && IS_POINTER_SECONDBUTTON_WPARAM(_wParam) && !IS_POINTER_FIRSTBUTTON_WPARAM(_wParam) && !m_gestures.IsTracking())
    {
      m_rightDragAt = sample.position;
      SetCapture(m_handle);
      m_mouseCaptured = true;
      break;
    }
    if (mouse && !IS_POINTER_FIRSTBUTTON_WPARAM(_wParam))
    {
      return false;
    }
    if (mouse)
    {
      // Captured, so that a drag that leaves the window still ends in it.
      SetCapture(m_handle);
      m_mouseCaptured = true;
    }
    m_gestures.Down(sample, m_input);
    ArmLongPress();
    break;

  case WM_POINTERUPDATE:
    if (m_rightDragAt.has_value())
    {
      if (mouse && IS_POINTER_SECONDBUTTON_WPARAM(_wParam))
      {
        TurnAndTiltFromDrag(sample.position, {sample.position.x - m_rightDragAt->x, sample.position.y - m_rightDragAt->y},
                            static_cast<float>(m_clientWidthPixels), m_input);
        m_rightDragAt = sample.position;
      }
      else
      {
        EndRightDrag(); // released outside what this window heard
      }
      break;
    }
    if (!m_gestures.IsTracking())
    {
      return false; // the mouse moving with no button down
    }
    m_gestures.Move(sample, m_input);
    break;

  case WM_POINTERUP:
    if (m_rightDragAt.has_value())
    {
      EndRightDrag();
      if (m_mouseCaptured)
      {
        m_mouseCaptured = false;
        ReleaseCapture();
      }
      break;
    }
    m_gestures.Up(sample, m_input);
    KillTimer(m_handle, LONG_PRESS_TIMER);
    if (m_mouseCaptured)
    {
      m_mouseCaptured = false;
      ReleaseCapture();
    }
    break;

  case WM_POINTERCAPTURECHANGED:
    EndRightDrag();
    m_gestures.Cancel(pointerId, m_input);
    KillTimer(m_handle, LONG_PRESS_TIMER);
    m_mouseCaptured = false;
    break;

  default:
    return false;
  }

  m_redrawRequested = m_redrawRequested || m_input.size() != before;
  return true;
}

void Window::EndRightDrag()
{
  // The right button's turn and tilt end as two fingers' do, once (M31).
  if (m_rightDragAt.has_value())
  {
    InputEvent up;
    up.kind = InputKind::TwoFingersUp;
    up.position = *m_rightDragAt;
    m_input.push_back(up);
    m_rightDragAt.reset();
  }
}

bool Window::HandleKey(WPARAM _key, LPARAM _flags, InputKind _kind)
{
  InputEvent event;
  event.kind = _kind;
  // Bit 30 of lParam is the previous key state: set when the key was already down, a repeat.
  event.repeat = _kind == InputKind::KeyDown && (_flags & (LPARAM{1} << 30)) != 0;
  switch (_key)
  {
  case VK_UP:
    event.key = Key::Up;
    break;
  case VK_DOWN:
    event.key = Key::Down;
    break;
  case VK_LEFT:
    event.key = Key::Left;
    break;
  case VK_RIGHT:
    event.key = Key::Right;
    break;
  case VK_RETURN:
    event.key = Key::Enter;
    break;
  case VK_ESCAPE:
    event.key = Key::Escape;
    break;
  case VK_PRIOR:
    event.key = Key::PageUp;
    break;
  case VK_NEXT:
    event.key = Key::PageDown;
    break;
  case VK_TAB:
    event.key = Key::Tab;
    break;
  case VK_OEM_PLUS: // the key that carries = and +, unshifted or not
  case VK_ADD:
    event.key = Key::Plus;
    break;
  case VK_OEM_MINUS:
  case VK_SUBTRACT:
    event.key = Key::Minus;
    break;
  case 'F':
    event.key = Key::F;
    break;
  case 'Q':
    event.key = Key::Q;
    break;
  case 'E':
    event.key = Key::E;
    break;
  case 'R':
    event.key = Key::R;
    break;
  case VK_HOME:
    event.key = Key::Home;
    break;
  default:
    if (_key >= '1' && _key <= '9')
    {
      event.key = Key::Number;
      event.number = static_cast<std::uint8_t>(_key - '0');
    }
    else if (_key >= VK_NUMPAD1 && _key <= VK_NUMPAD9)
    {
      event.key = Key::Number;
      event.number = static_cast<std::uint8_t>(_key - VK_NUMPAD0);
    }
    else
    {
      return false;
    }
    break;
  }
  const auto same = [&](const InputEvent& _held) { return _held.key == event.key && _held.number == event.number; };
  if (_kind == InputKind::KeyUp)
  {
    std::erase_if(m_keysDown, same);
  }
  else if (std::ranges::none_of(m_keysDown, same))
  {
    m_keysDown.push_back(event);
  }
  m_input.push_back(event);
  m_redrawRequested = true;
  return true;
}

void Window::ArmLongPress() noexcept
{
  const std::optional<std::uint64_t> deadline = m_gestures.Deadline();
  if (!deadline.has_value())
  {
    KillTimer(m_handle, LONG_PRESS_TIMER);
    return;
  }
  const std::uint64_t now = GetTickCount64();
  const std::uint64_t wait = *deadline > now ? std::min(*deadline - now, LONGEST_TIMER_MILLISECONDS) : 0;
  // A millisecond late rather than early: a timer that fires before the deadline does nothing.
  SetTimer(m_handle, LONG_PRESS_TIMER, static_cast<UINT>(wait) + 1, nullptr);
}

void Window::CheckMonitor() noexcept
{
  if (m_handle == nullptr)
  {
    return;
  }
  const HMONITOR monitor = MonitorFromWindow(m_handle, MONITOR_DEFAULTTONEAREST);
  if (monitor != m_monitor)
  {
    m_monitor = monitor;
    m_monitorChanged = true;
    m_redrawRequested = true;
  }
}

void Window::CheckInteraction() noexcept
{
  if (m_handle == nullptr)
  {
    return;
  }
  const InteractionMode interaction = ReadInteractionMode(m_handle);
  if (interaction != m_interaction)
  {
    m_interaction = interaction;
    m_monitorChanged = true;
    m_redrawRequested = true;
  }
}

void Window::OnClientResized() noexcept
{
  RECT client = {};
  GetClientRect(m_handle, &client);
  const auto widthPixels = static_cast<std::uint32_t>(client.right - client.left);
  const auto heightPixels = static_cast<std::uint32_t>(client.bottom - client.top);
  if (widthPixels == 0 || heightPixels == 0)
  {
    return;
  }

  if (widthPixels != m_clientWidthPixels || heightPixels != m_clientHeightPixels)
  {
    m_clientWidthPixels = widthPixels;
    m_clientHeightPixels = heightPixels;
    m_resized = true;
  }
  m_redrawRequested = true;
}

} // namespace NeuronClient
