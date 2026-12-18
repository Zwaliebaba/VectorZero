#include "pch.h"

#include "Settings.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <system_error>

namespace GameApp
{

namespace
{

constexpr std::string_view MUSIC_KEY = "MusicVolume";
constexpr std::string_view EFFECTS_KEY = "EffectsVolume";
constexpr std::string_view MUTE_KEY = "Mute";
constexpr std::string_view VOICE_KEY = "VoiceVolume";

[[nodiscard]] std::wstring Widened(std::string_view _text)
{
  // The file is ASCII when it is ours; anything else is shown byte by byte, which is enough to name it.
  std::wstring wide;
  wide.reserve(_text.size());
  for (const char character : _text)
  {
    wide.push_back(static_cast<wchar_t>(static_cast<unsigned char>(character)));
  }
  return wide;
}

[[nodiscard]] std::optional<std::int32_t> PercentOf(std::string_view _value) noexcept
{
  std::int32_t percent = 0;
  const auto [end, error] = std::from_chars(_value.data(), _value.data() + _value.size(), percent);
  if (error != std::errc{} || end != _value.data() + _value.size() || percent < 0 || percent > VOLUME_MOST_PERCENT)
  {
    return std::nullopt;
  }
  return percent;
}

} // namespace

std::filesystem::path DefaultSettingsFile(const std::filesystem::path& _localAppData)
{
  return _localAppData / L"VectorZero" / SETTINGS_FILE_NAME;
}

SettingsRead ReadSettings(const std::filesystem::path& _file)
{
  SettingsRead read;
  std::error_code error;
  if (!std::filesystem::exists(_file, error))
  {
    return read;
  }
  const std::uintmax_t bytes = std::filesystem::file_size(_file, error);
  if (error)
  {
    read.refusals.push_back(L"the file's size cannot be read");
    return read;
  }
  if (bytes > SETTINGS_FILE_MOST_BYTES)
  {
    read.refusals.push_back(std::format(L"the file is {} bytes, more than {}", bytes, SETTINGS_FILE_MOST_BYTES));
    return read;
  }
  std::ifstream file(_file, std::ios::binary);
  if (!file)
  {
    read.refusals.push_back(L"the file cannot be opened");
    return read;
  }
  const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  std::array<bool, 4> given = {false, false, false, false};
  std::size_t lineNumber = 0;
  std::size_t start = 0;
  while (start < text.size())
  {
    const std::size_t end = std::min(text.find('\n', start), text.size());
    std::string_view line(text.data() + start, end - start);
    start = end + 1;
    ++lineNumber;
    if (!line.empty() && line.back() == '\r')
    {
      line.remove_suffix(1);
    }
    if (line.empty())
    {
      continue;
    }
    const std::size_t space = line.find(' ');
    const std::string_view key = line.substr(0, space);
    const std::string_view value = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
    const auto refuse = [&](std::wstring_view _why)
    { read.refusals.push_back(std::format(L"line {}, \"{}\": {}", lineNumber, Widened(line), _why)); };
    const std::size_t slot = key == MUSIC_KEY ? 0 : key == EFFECTS_KEY ? 1 : key == MUTE_KEY ? 2 : key == VOICE_KEY ? 3 : given.size();
    if (slot == given.size())
    {
      refuse(L"no such setting");
      continue;
    }
    if (given[slot])
    {
      refuse(L"the setting is given again");
      continue;
    }
    if (slot == 2)
    {
      if (value != "on" && value != "off")
      {
        refuse(L"the mute is \"on\" or \"off\"");
        continue;
      }
      read.settings.muted = value == "on";
    }
    else
    {
      const std::optional<std::int32_t> percent = PercentOf(value);
      if (!percent.has_value())
      {
        refuse(L"a volume is a whole percent from 0 to 100");
        continue;
      }
      (slot == 0 ? read.settings.musicPercent : slot == 1 ? read.settings.effectsPercent : read.settings.voicePercent) = *percent;
    }
    given[slot] = true;
  }
  return read;
}

std::string SettingsText(const Settings& _settings)
{
  return std::format("{} {}\r\n{} {}\r\n{} {}\r\n{} {}\r\n", MUSIC_KEY, _settings.musicPercent, EFFECTS_KEY, _settings.effectsPercent,
                     VOICE_KEY, _settings.voicePercent, MUTE_KEY, _settings.muted ? "on" : "off");
}

bool WriteSettings(const std::filesystem::path& _file, const Settings& _settings)
{
  std::error_code error;
  if (_file.has_parent_path())
  {
    std::filesystem::create_directories(_file.parent_path(), error);
    if (error)
    {
      return false;
    }
  }
  std::filesystem::path temporary = _file;
  temporary += L".new";
  {
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file)
    {
      return false;
    }
    const std::string text = SettingsText(_settings);
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!file)
    {
      return false;
    }
  }
  std::filesystem::rename(temporary, _file, error);
  return !error;
}

float BusVolume(std::int32_t _percent, bool _muted) noexcept
{
  if (_muted)
  {
    return 0.0f;
  }
  const float share = static_cast<float>(std::clamp(_percent, 0, VOLUME_MOST_PERCENT)) / static_cast<float>(VOLUME_MOST_PERCENT);
  return share * share;
}

} // namespace GameApp
