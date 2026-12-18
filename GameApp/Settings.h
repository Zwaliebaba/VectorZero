#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

// The player's settings (D329, D332, D357): a music volume, an effects volume, a voice volume and a mute, kept between
// launches in a file of their own by the device, %LOCALAPPDATA%\VectorZero\Settings.txt, beside the runs and never in one.
// Nothing of them reaches a run's save, its logs or the wire. A missing or unreadable file is the defaults, and the game goes on.
//
// The file is plain text, one setting a line, its name, a space and its value, CRLF after each, as Hints.txt is:
//
//   MusicVolume 100
//   EffectsVolume 100
//   VoiceVolume 100
//   Mute off
//
// A volume is a whole percent from 0 to 100, and the mute "on" or "off". A line that is not one of these is refused
// alone, with its reason, and its setting keeps its default; so is a setting given twice, after its first. A file kept
// before the voice had a volume has no VoiceVolume line, and the voice is at its default.

/// The file's name, in the device's folder for the game.
inline constexpr std::wstring_view SETTINGS_FILE_NAME = L"Settings.txt";
/// A file larger than this is no settings file: it is refused whole, and the defaults stand.
inline constexpr std::uintmax_t SETTINGS_FILE_MOST_BYTES = 4'096;
inline constexpr std::int32_t VOLUME_MOST_PERCENT = 100;

struct Settings
{
  std::int32_t musicPercent = VOLUME_MOST_PERCENT;
  std::int32_t effectsPercent = VOLUME_MOST_PERCENT;
  bool muted = false;
  std::int32_t voicePercent = VOLUME_MOST_PERCENT; // the spoken word (D357)

  [[nodiscard]] friend bool operator==(const Settings&, const Settings&) noexcept = default;
};

/// What reading the file gave: the settings, and each line refused with why, for the debugger.
struct SettingsRead
{
  Settings settings;
  std::vector<std::wstring> refusals;
};

/// %LOCALAPPDATA%\VectorZero\Settings.txt, beside the first week's folder (LaunchOptions.h).
[[nodiscard]] std::filesystem::path DefaultSettingsFile(const std::filesystem::path& _localAppData);

/// The settings in _file: the defaults where it is missing, cannot be read or is refused, and for every line refused.
[[nodiscard]] SettingsRead ReadSettings(const std::filesystem::path& _file);

/// The settings' lines, as the file holds them.
[[nodiscard]] std::string SettingsText(const Settings& _settings);

/// Writes _settings to _file whole, through a file beside it renamed over it, so that a write cut short leaves the last.
/// Makes _file's folder if it is missing. False when it could not.
bool WriteSettings(const std::filesystem::path& _file, const Settings& _settings);

/// A bus's volume from its percent: the square of its share, so that the slider's middle is a quarter, -12 dB, near
/// half as loud to the ear; silent at 0 and while muted.
[[nodiscard]] float BusVolume(std::int32_t _percent, bool _muted) noexcept;

} // namespace GameApp
