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
constexpr std::wstring_view FRAME_LOG_ARGUMENT = L"--frame-log";
constexpr std::wstring_view MEASURE_LIGHTS_ARGUMENT = L"--measure-lights";
constexpr std::wstring_view MEASURE_TEXTURES_ARGUMENT = L"--measure-textures";
constexpr std::wstring_view STATION_ARGUMENT = L"--station";
constexpr std::wstring_view STATION_MULTISAMPLE_ARGUMENT = L"--station-msaa";
constexpr std::wstring_view BASE_ARGUMENT = L"--base";
constexpr std::wstring_view DESK_ARGUMENT = L"--desk";

[[nodiscard]] LaunchParse Failure(std::wstring _error)
{
  LaunchParse parse;
  parse.error = std::move(_error);
  return parse;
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
                                 L"--measure-lights, --measure-textures <folder> and --base.",
                                 argument));
    }
  }

  if (options.software && !options.dev)
  {
    return Failure(L"--software requires --dev.");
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
