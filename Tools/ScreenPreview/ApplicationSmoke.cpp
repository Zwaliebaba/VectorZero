// Launches the actual Windows executable under the Windows debug API. It observes the application's
// own frame metrics, drives its real window and requires a clean exit. No game code ships from here.
#include "WindowsHeaders.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
struct HandleCloser
{
  void operator()(void* _handle) const noexcept
  {
    if (_handle != nullptr && _handle != INVALID_HANDLE_VALUE)
    {
      CloseHandle(_handle);
    }
  }
};
using ScopedHandle = std::unique_ptr<void, HandleCloser>;

void Check(BOOL _result, const char* _operation)
{
  if (!_result)
  {
    throw std::runtime_error(std::string(_operation) + ": Windows error " + std::to_string(GetLastError()));
  }
}

struct WindowSearch
{
  DWORD process = 0;
  HWND window = nullptr;
};
BOOL CALLBACK FindApplicationWindow(HWND _window, LPARAM _context)
{
  auto& search = *reinterpret_cast<WindowSearch*>(_context);
  DWORD process = 0;
  GetWindowThreadProcessId(_window, &process);
  if (process == search.process && GetWindow(_window, GW_OWNER) == nullptr && IsWindowVisible(_window))
  {
    search.window = _window;
    return FALSE;
  }
  return TRUE;
}

std::wstring DebugText(HANDLE _process, const OUTPUT_DEBUG_STRING_INFO& _info)
{
  const std::size_t length = std::min<std::size_t>(_info.nDebugStringLength, 32'768);
  if (_info.fUnicode != 0)
  {
    std::vector<wchar_t> text(length + 1, L'\0');
    SIZE_T read = 0;
    Check(ReadProcessMemory(_process, _info.lpDebugStringData, text.data(), length * sizeof(wchar_t), &read), "Read debug text");
    return std::wstring(text.data());
  }
  std::vector<char> text(length + 1, '\0');
  SIZE_T read = 0;
  Check(ReadProcessMemory(_process, _info.lpDebugStringData, text.data(), length, &read), "Read debug text");
  const std::string narrow(text.data());
  return {narrow.begin(), narrow.end()};
}

int Run(const std::filesystem::path& _application, const std::filesystem::path& _runFolder, const std::filesystem::path& _report,
        const std::wstring& _launch)
{
  // _launch is what the run asks for besides the smoke's own options: nothing for the default
  // launch, the first week, or --desk for the Ruler's Desk (D138).
  std::wstring command = L"\"" + _application.wstring() + L"\" --dev --software --run \"" + _runFolder.wstring() + L"\"";
  if (!_launch.empty())
  {
    command += L" " + _launch;
  }
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  Check(CreateProcessW(_application.c_str(), command.data(), nullptr, nullptr, FALSE, DEBUG_ONLY_THIS_PROCESS, nullptr, nullptr, &startup,
                       &process),
        "Launch actual application");
  // Debug-event process/thread handles are managed by the debug API and closed when exit is
  // continued. Keep a separate owned handle for reads, independently of those borrowed handles.
  const ScopedHandle reader(
    OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE, FALSE, process.dwProcessId));
  Check(reader != nullptr, "Open application for frame observation");
  constexpr std::array<WPARAM, 7> KEYS = {'2', '3', '4', VK_ADD, VK_SUBTRACT, '9', VK_ESCAPE};
  std::size_t sent = 0;
  std::size_t frames = 0;
  std::set<std::size_t> glyphCounts;
  bool initialBreakpoint = false;
  bool closed = false;
  bool exited = false;
  DWORD exitCode = 1;
  std::size_t framesBeforeInput = 0;
  ULONGLONG nextInput = 0;
  bool windowSeen = false;
  std::string lastDebug;
  // Times since launch, for the log: when the first frame was drawn, the close was sent and the
  // process exited.
  const ULONGLONG started = GetTickCount64();
  const auto elapsed = [started] { return GetTickCount64() - started; };
  ULONGLONG firstFrameMilliseconds = 0;
  ULONGLONG closedMilliseconds = 0;
  ULONGLONG exitedMilliseconds = 0;
  const auto advanceInput = [&]
  {
    WindowSearch search{process.dwProcessId, nullptr};
    EnumWindows(FindApplicationWindow, reinterpret_cast<LPARAM>(&search));
    windowSeen = windowSeen || search.window != nullptr;
    if (search.window == nullptr || frames <= framesBeforeInput || GetTickCount64() < nextInput || closed)
    {
      return;
    }
    if (sent < KEYS.size())
    {
      Check(PostMessageW(search.window, WM_KEYDOWN, KEYS[sent], 1), "Send navigation key");
      Check(PostMessageW(search.window, WM_KEYUP, KEYS[sent], static_cast<LPARAM>(0xC0000001u)), "Release navigation key");
      ++sent;
    }
    else
    {
      Check(PostMessageW(search.window, WM_CLOSE, 0, 0), "Close actual application");
      closed = true;
      closedMilliseconds = elapsed();
    }
    framesBeforeInput = frames;
    nextInput = GetTickCount64() + 350;
  };
  const ULONGLONG deadline = GetTickCount64() + 60'000;
  while (!exited && GetTickCount64() < deadline)
  {
    // Pace input after continuing the debug event. Optimized builds can otherwise coalesce
    // several posted navigation keys before the preceding screen has finished changing.
    advanceInput();
    DEBUG_EVENT event = {};
    if (!WaitForDebugEventEx(&event, 100))
    {
      continue;
    }
    DWORD disposition = DBG_CONTINUE;
    if (event.dwDebugEventCode == OUTPUT_DEBUG_STRING_EVENT)
    {
      const std::wstring text = DebugText(reader.get(), event.u.DebugString);
      lastDebug.clear();
      for (const wchar_t character : text.substr(0, 240))
      {
        lastDebug.push_back(character >= 32 && character <= 126 ? static_cast<char>(character) : ' ');
      }
      if (text.starts_with(L"Vector:Zero frame:") && text.find(L" glyphs") != std::wstring::npos)
      {
        std::fwprintf(stdout, L"+%llu ms %ls", elapsed(), text.c_str());
        const auto comma = text.rfind(L',');
        const std::size_t glyphs = comma == std::wstring::npos ? 0 : std::stoull(text.substr(comma + 1));
        if (glyphs == 0)
        {
          throw std::runtime_error("The actual application rendered no glyphs");
        }
        if (frames == 0)
        {
          firstFrameMilliseconds = elapsed();
        }
        ++frames;
        glyphCounts.insert(glyphs);
      }
    }
    else if (event.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT)
    {
      const ScopedHandle image(event.u.CreateProcessInfo.hFile);
    }
    else if (event.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT)
    {
      const ScopedHandle image(event.u.LoadDll.hFile);
    }
    else if (event.dwDebugEventCode == EXCEPTION_DEBUG_EVENT)
    {
      const DWORD code = event.u.Exception.ExceptionRecord.ExceptionCode;
      if (code == EXCEPTION_BREAKPOINT)
      {
        if (initialBreakpoint)
        {
          throw std::runtime_error("Unexpected application breakpoint");
        }
        initialBreakpoint = true;
      }
      if (code != EXCEPTION_BREAKPOINT && code != EXCEPTION_SINGLE_STEP)
      {
        disposition = DBG_EXCEPTION_NOT_HANDLED;
        if (event.u.Exception.dwFirstChance == 0)
        {
          throw std::runtime_error("Unhandled application exception " + std::to_string(code));
        }
      }
    }
    else if (event.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT)
    {
      exited = true;
      exitedMilliseconds = elapsed();
      exitCode = event.u.ExitProcess.dwExitCode;
    }
    Check(ContinueDebugEvent(event.dwProcessId, event.dwThreadId, disposition), "Continue application");
  }
  if (!exited)
  {
    TerminateProcess(reader.get(), 1);
    throw std::runtime_error("Actual application smoke timed out: frames=" + std::to_string(frames) + ", keys=" + std::to_string(sent) +
                             ", glyph states=" + std::to_string(glyphCounts.size()) + ", window=" + std::to_string(windowSeen) +
                             ", close requested=" + std::to_string(closed) + ", last debug=" + lastDebug);
  }
  if (exitCode != 0 || !closed || sent != KEYS.size() || frames <= KEYS.size() || glyphCounts.size() < 2)
  {
    throw std::runtime_error("Actual application did not complete its rendering/navigation/clean-exit smoke");
  }
  std::ofstream report(_report);
  report << "{\"application\":\"VectorZero.exe\",\"architecture\":\"x64\",\"adapter\":\"D3D12 WARP\",\"renderedFrames\":" << frames
         << ",\"distinctGlyphCounts\":" << glyphCounts.size() << ",\"navigationKeys\":" << sent << ",\"exitCode\":" << exitCode << "}\n";
  std::fwprintf(stdout, L"Actual x64 application: %zu rendered frames, %zu navigation/zoom/developer keys, exit 0\n", frames, sent);
  std::fwprintf(stdout, L"Actual x64 application timing: first frame %llu ms, close sent %llu ms, exited %llu ms after launch\n",
                firstFrameMilliseconds, closedMilliseconds, exitedMilliseconds);
  return 0;
}
} // namespace

int wmain(int _argc, wchar_t** _argv)
{
  try
  {
    if (_argc != 4 && _argc != 5)
    {
      throw std::runtime_error("ApplicationSmoke <VectorZero.exe> <run folder> <report.json> [--desk]");
    }
    const std::wstring launch = _argc == 5 ? std::wstring(_argv[4]) : std::wstring();
    if (!launch.empty() && launch != L"--desk")
    {
      throw std::runtime_error("ApplicationSmoke takes --desk or nothing after the report");
    }
    return Run(std::filesystem::absolute(_argv[1]), std::filesystem::absolute(_argv[2]), std::filesystem::absolute(_argv[3]), launch);
  }
  catch (const std::exception& _error)
  {
    std::fprintf(stderr, "::error::%s\n", _error.what());
    return 1;
  }
}
