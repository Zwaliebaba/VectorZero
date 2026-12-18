#include "pch.h"

#include "LaunchOptions.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <optional>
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
constexpr std::wstring_view FRAME_LOG_ARGUMENT = L"--frame-log";
constexpr std::wstring_view MEASURE_LIGHTS_ARGUMENT = L"--measure-lights";
constexpr std::wstring_view MEASURE_TEXTURES_ARGUMENT = L"--measure-textures";
constexpr std::wstring_view STATION_ARGUMENT = L"--station";
constexpr std::wstring_view STATION_MULTISAMPLE_ARGUMENT = L"--station-msaa";
constexpr std::wstring_view BASE_ARGUMENT = L"--base";
constexpr std::wstring_view DESK_ARGUMENT = L"--desk";
constexpr std::wstring_view AWAY_ARGUMENT = L"--away";
constexpr std::wstring_view LIT_ROOMS_ARGUMENT = L"--lit-rooms";
constexpr std::wstring_view DEPTH_FIRST_ARGUMENT = L"--depth-first";
constexpr std::int32_t MOST_AWAY_DAYS = 365;

[[nodiscard]] LaunchParse Failure(std::wstring _error)
{
  LaunchParse parse;
  parse.error = std::move(_error);
  return parse;
}

/// _text as a whole number of days from 1 to MOST_AWAY_DAYS, or nothing.
[[nodiscard]] std::optional<std::int32_t> AwayDays(const std::wstring& _text) noexcept
{
  if (_text.empty() || _text.size() > 3)
  {
    return std::nullopt;
  }
  std::int32_t days = 0;
  for (const wchar_t digit : _text)
  {
    if (digit < L'0' || digit > L'9')
    {
      return std::nullopt;
    }
    days = days * 10 + (digit - L'0');
  }
  if (days < 1 || days > MOST_AWAY_DAYS)
  {
    return std::nullopt;
  }
  return days;
}

} // namespace

std::filesystem::path DefaultFirstWeekFolder(const std::filesystem::path& _localAppData)
{
  return _localAppData / L"VectorZero" / L"FirstWeek";
}

LaunchParse ParseLaunchOptions(std::span<const std::wstring> _arguments, const std::filesystem::path& _localAppData)
{
  LaunchOptions options;
  bool runGiven = false;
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
    else if (argument == FRAME_LOG_ARGUMENT)
    {
      options.frameLog = true;
    }
    else if (argument == MEASURE_LIGHTS_ARGUMENT)
    {
      options.measureLights = true;
    }
    else if (argument == MEASURE_TEXTURES_ARGUMENT)
    {
      if (!options.measureTextures.empty())
      {
        return Failure(L"--measure-textures is given more than once.");
      }
      if (index + 1 == _arguments.size() || _arguments[index + 1].empty())
      {
        return Failure(L"--measure-textures needs the folder of textured parts after it (Tools/StationModels/MakeTextureMeasure.py).");
      }
      options.measureTextures = _arguments[++index];
    }
    else if (argument == STATION_ARGUMENT || argument == STATION_MULTISAMPLE_ARGUMENT)
    {
      return Failure(std::format(L"{} opened the station's bench, which was removed (D308). The base screen is the station, and "
                                 L"--frame-log measures it.",
                                 argument));
    }
    else if (argument == AWAY_ARGUMENT)
    {
      if (options.awayDays != 0)
      {
        return Failure(L"--away is given more than once.");
      }
      const std::optional<std::int32_t> days = index + 1 < _arguments.size() ? AwayDays(_arguments[index + 1]) : std::nullopt;
      if (!days.has_value())
      {
        return Failure(L"--away needs the days after it, a whole number from 1 to 365.");
      }
      options.awayDays = *days;
      ++index;
    }
    else if (argument == LIT_ROOMS_ARGUMENT)
    {
      options.litRooms = true;
    }
    else if (argument == DEPTH_FIRST_ARGUMENT)
    {
      options.depthFirst = true;
    }
    else if (argument == BASE_ARGUMENT)
    {
      // The default since D138; kept so that old shortcuts still launch.
    }
    else if (argument == DESK_ARGUMENT)
    {
      return Failure(L"--desk launched the Ruler's Desk, which was retired with its screens (SA.9). A launch runs the first week.");
    }
    else
    {
      return Failure(std::format(L"\"{}\" is not an option. The options are --run <folder>, --dev, --software (with --dev), --frame-log, "
                                 L"--measure-lights, --measure-textures <folder>, --away <days> (with --dev), --lit-rooms (with --dev), "
                                 L"--depth-first (with --dev) and --base.",
                                 argument));
    }
  }

  if (options.software && !options.dev)
  {
    return Failure(L"--software requires --dev.");
  }
  if (options.awayDays != 0 && !options.dev)
  {
    return Failure(L"--away requires --dev.");
  }
  if (options.litRooms && !options.dev)
  {
    return Failure(L"--lit-rooms requires --dev.");
  }
  if (options.depthFirst && !options.dev)
  {
    return Failure(L"--depth-first requires --dev.");
  }
  if (options.measureLights && !options.measureTextures.empty())
  {
    return Failure(L"--measure-lights and --measure-textures are a measure each: ask for one at a launch.");
  }

  if (!runGiven)
  {
    if (_localAppData.empty())
    {
      return Failure(L"LOCALAPPDATA is not set, so there is no run folder. Name one with --run <folder>.");
    }
    options.runFolder = DefaultFirstWeekFolder(_localAppData);
  }

  LaunchParse parse;
  parse.options = std::move(options);
  return parse;
}

} // namespace GameApp
