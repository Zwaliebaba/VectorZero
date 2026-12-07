#include "pch.h"

#include "LaunchOptions.h"

#include <cstddef>
#include <filesystem>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace GameApp
{

namespace
{

constexpr std::wstring_view RUN_ARGUMENT = L"--run";
constexpr std::wstring_view SOFTWARE_ARGUMENT = L"--software";
constexpr std::wstring_view DEV_ARGUMENT = L"--dev";
constexpr std::wstring_view BASE_ARGUMENT = L"--base";
constexpr std::wstring_view DESK_ARGUMENT = L"--desk";

[[nodiscard]] LaunchParse Failure(std::wstring _error)
{
  LaunchParse parse;
  parse.error = std::move(_error);
  return parse;
}

} // namespace

std::filesystem::path DefaultRunFolder(const std::filesystem::path& _localAppData)
{
  return _localAppData / L"VectorZero" / L"Run";
}

std::filesystem::path DefaultFirstWeekFolder(const std::filesystem::path& _localAppData)
{
  return _localAppData / L"VectorZero" / L"FirstWeek";
}

LaunchParse ParseLaunchOptions(std::span<const std::wstring> _arguments, const std::filesystem::path& _localAppData)
{
  LaunchOptions options;
  bool runGiven = false;
  bool baseGiven = false;
  for (std::size_t index = 0; index < _arguments.size(); ++index)
  {
    const std::wstring& argument = _arguments[index];
    if (argument == RUN_ARGUMENT)
    {
      if (runGiven)
      {
        return Failure(L"--run is given more than once.");
      }
      if (index + 1 == _arguments.size() || _arguments[index + 1].empty())
      {
        return Failure(L"--run needs the folder of the run after it.");
      }
      options.runFolder = _arguments[++index];
      runGiven = true;
    }
    else if (argument == SOFTWARE_ARGUMENT)
    {
      options.software = true;
    }
    else if (argument == DEV_ARGUMENT)
    {
      options.dev = true;
    }
    else if (argument == BASE_ARGUMENT)
    {
      // The default since D138; kept so that old shortcuts still launch.
      baseGiven = true;
    }
    else if (argument == DESK_ARGUMENT)
    {
      options.desk = true;
    }
    else
    {
      return Failure(std::format(
        L"\"{}\" is not an option. The options are --run <folder>, --dev, --software (with --dev), --desk and --base.", argument));
    }
  }

  if (options.desk && baseGiven)
  {
    return Failure(L"--desk and --base ask for different runs: give one.");
  }
  if (options.software && !options.dev)
  {
    return Failure(L"--software requires --dev.");
  }

  if (!runGiven)
  {
    if (_localAppData.empty())
    {
      return Failure(L"LOCALAPPDATA is not set, so there is no run folder. Name one with --run <folder>.");
    }
    options.runFolder = options.desk ? DefaultRunFolder(_localAppData) : DefaultFirstWeekFolder(_localAppData);
  }

  LaunchParse parse;
  parse.options = std::move(options);
  return parse;
}

} // namespace GameApp
