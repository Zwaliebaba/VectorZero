// Launches the actual Windows executable under the Windows debug API. It observes the application's
// own frame metrics, drives its real window and requires a clean exit. No game code ships from here.
#include "WindowsHeaders.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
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

// The string a debug event names, read a page at a time up to its terminator. The event's length may run past the
// string's own page into one the process has not mapped: a single read of it all then fails with ERROR_PARTIAL_COPY, by
// where the string happens to lie, and nothing ran out of time.
std::vector<char> DebugBytes(HANDLE _process, const OUTPUT_DEBUG_STRING_INFO& _info, std::size_t _unit)
{
  SYSTEM_INFO system = {};
  GetSystemInfo(&system);
  const std::size_t page = system.dwPageSize;
  const std::size_t wanted = std::min<std::size_t>(_info.nDebugStringLength, 32'768) * _unit;
  const auto start = reinterpret_cast<std::uintptr_t>(_info.lpDebugStringData);
  std::vector<char> bytes;
  bytes.reserve(wanted + _unit);
  while (bytes.size() < wanted)
  {
    const std::uintptr_t at = start + bytes.size();
    const std::size_t chunk = std::min(wanted - bytes.size(), page - at % page);
    const std::size_t had = bytes.size();
    bytes.resize(had + chunk);
    SIZE_T read = 0;
    if (ReadProcessMemory(_process, reinterpret_cast<const void*>(at), bytes.data() + had, chunk, &read) == 0 || read != chunk)
    {
      // The first page is the string's own: if it cannot be read, the event is wrong.
      if (had == 0)
      {
        Check(FALSE, "Read debug text");
      }
      bytes.resize(had);
      break;
    }
    bool ended = false;
    for (std::size_t unit = had - had % _unit; unit + _unit <= bytes.size(); unit += _unit)
    {
      if (std::all_of(bytes.begin() + static_cast<std::ptrdiff_t>(unit), bytes.begin() + static_cast<std::ptrdiff_t>(unit + _unit),
                      [](char _byte) { return _byte == 0; }))
      {
        ended = true;
        break;
      }
    }
    if (ended)
    {
      break;
    }
  }
  bytes.resize(bytes.size() - bytes.size() % _unit + _unit, '\0');
  return bytes;
}

std::wstring DebugText(HANDLE _process, const OUTPUT_DEBUG_STRING_INFO& _info)
{
  if (_info.fUnicode != 0)
  {
    const std::vector<char> bytes = DebugBytes(_process, _info, sizeof(wchar_t));
    std::vector<wchar_t> text(bytes.size() / sizeof(wchar_t));
    std::memcpy(text.data(), bytes.data(), bytes.size());
    return std::wstring(text.data());
  }
  const std::vector<char> bytes = DebugBytes(_process, _info, 1);
  const std::string narrow(bytes.data());
  return {narrow.begin(), narrow.end()};
}

int Run(const std::filesystem::path& _application, const std::filesystem::path& _runFolder, const std::filesystem::path& _report,
        int _awayDays)
{
  // The default launch, the first week (D138): the only screens since SA.9 retired the Ruler's Desk. With days away, the run
  // the folder's save holds, resumed as if left that many days more (--away, ADR-081): its catch-up, which a new run never
  // makes, is in the startup timeline.
  const bool resuming = _awayDays > 0;
  if (resuming && !std::filesystem::exists(_runFolder / L"Run.sav"))
  {
    throw std::runtime_error("A resumed launch needs the run folder's Run.sav, which the first launch saves");
  }
  std::wstring command = L"\"" + _application.wstring() + L"\" --dev --software --frame-log --run \"" + _runFolder.wstring() + L"\"";
  if (resuming)
  {
    command += L" --away " + std::to_wstring(_awayDays);
  }
  // Without the debug heap, which Windows gives a process a debugger starts and which Visual Studio turns off for the
  // processes it starts: the times below are then the game's own, not the heap's checks (ADR-081).
  Check(SetEnvironmentVariableW(L"_NO_DEBUG_HEAP", L"1"), "Turn off the debug heap");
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
  // An empty run folder is a new run, which opens on its arrival (C-19, ADR-073): Escape skips the approach, Enter brings
  // the station up and Escape skips the climb, so the keys after them reach the base screen.
  // A resumed run opens on its lit station, with no arrival, so it begins at the base screen's keys.
  constexpr std::array<WPARAM, 10> NEW_RUN_KEYS = {VK_ESCAPE, VK_RETURN, VK_ESCAPE, '2', '3', '4', VK_ADD, VK_SUBTRACT, '9', VK_ESCAPE};
  constexpr std::array<WPARAM, 7> RESUMED_KEYS = {'2', '3', '4', VK_ADD, VK_SUBTRACT, '9', VK_ESCAPE};
  const std::vector<WPARAM> keys = resuming ? std::vector<WPARAM>(RESUMED_KEYS.begin(), RESUMED_KEYS.end())
                                            : std::vector<WPARAM>(NEW_RUN_KEYS.begin(), NEW_RUN_KEYS.end());
  bool caughtUp = false;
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
    if (sent < keys.size())
    {
      Check(PostMessageW(search.window, WM_KEYDOWN, keys[sent], 1), "Send navigation key");
      Check(PostMessageW(search.window, WM_KEYUP, keys[sent], static_cast<LPARAM>(0xC0000001u)), "Release navigation key");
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
      // The launch's timeline, which the application writes once at its first frame presented (ADR-081), into the log.
      if (text.starts_with(L"Vector:Zero startup:"))
      {
        std::fwprintf(stdout, L"%ls", text.c_str());
        caughtUp = caughtUp || text.find(L"catch-up") != std::wstring::npos;
      }
      if (text.starts_with(L"Vector:Zero frame:") && text.find(L" glyphs") != std::wstring::npos)
      {
        std::fwprintf(stdout, L"+%llu ms %ls", elapsed(), text.c_str());
        // The count is the number before " glyphs": the line goes on after it with the station's pass (ADR-072).
        const auto comma = text.rfind(L',', text.find(L" glyphs"));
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
  if (exitCode != 0 || !closed || sent != keys.size() || frames <= keys.size() || glyphCounts.size() < 2)
  {
    throw std::runtime_error("Actual application did not complete its rendering/navigation/clean-exit smoke");
  }
  if (resuming && !caughtUp)
  {
    throw std::runtime_error("The resumed launch's startup timeline shows no catch-up");
  }
  std::ofstream report(_report);
  report << "{\"application\":\"VectorZero.exe\",\"architecture\":\"x64\",\"adapter\":\"D3D12 WARP\",\"renderedFrames\":" << frames
         << ",\"distinctGlyphCounts\":" << glyphCounts.size() << ",\"navigationKeys\":" << sent << ",\"exitCode\":" << exitCode << "}\n";
  std::fwprintf(stdout, L"Actual x64 application: %zu rendered frames, %zu navigation/zoom/developer keys, exit 0\n", frames, sent);
  std::fwprintf(stdout, L"Actual x64 application timing%ls: first frame %llu ms, close sent %llu ms, exited %llu ms after launch\n",
                resuming ? (L", resumed " + std::to_wstring(_awayDays) + L" days away").c_str() : L"", firstFrameMilliseconds,
                closedMilliseconds, exitedMilliseconds);
  return 0;
}
} // namespace

int wmain(int _argc, wchar_t** _argv)
{
  try
  {
    if (_argc != 4 && _argc != 5)
    {
      throw std::runtime_error("ApplicationSmoke <VectorZero.exe> <run folder> <report.json> [days away, resuming the folder's run]");
    }
    const int awayDays = _argc == 5 ? std::stoi(_argv[4]) : 0;
    if (_argc == 5 && (awayDays < 1 || awayDays > 365))
    {
      throw std::runtime_error("The days away are 1 to 365");
    }
    return Run(std::filesystem::absolute(_argv[1]), std::filesystem::absolute(_argv[2]), std::filesystem::absolute(_argv[3]), awayDays);
  }
  catch (const std::exception& _error)
  {
    std::fprintf(stderr, "::error::%s\n", _error.what());
    return 1;
  }
}
