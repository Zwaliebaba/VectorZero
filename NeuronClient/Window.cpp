#include "pch.h"

#include "Window.h"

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

bool RegisterWindowClass(HINSTANCE _instance) noexcept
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
  windowClass.lpszClassName = WINDOW_CLASS_NAME;
  return RegisterClassExW(&windowClass) != 0;
}

} // namespace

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

  if (!RegisterWindowClass(_instance))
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
  return window->HandleMessage(_message, _wParam, _lParam);
}

LRESULT Window::HandleMessage(UINT _message, WPARAM _wParam, LPARAM _lParam) noexcept
{
  switch (_message)
  {
  case WM_PAINT:
    ValidateRect(m_handle, nullptr);
    m_redrawRequested = true;
    return 0;

  case WM_ERASEBKGND:
    // The swap chain covers the whole client area; erasing it first would only flicker.
    return 1;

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
    return 0;
  }

  case WM_KEYDOWN:
    if (_wParam == VK_F11)
    {
      ToggleFullScreen();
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
    m_closed = true;
    DestroyWindow(m_handle);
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
