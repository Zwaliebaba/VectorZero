#pragma once

#include "Settings.h"
#include "Ui.h"

#include <utility>

namespace GameApp
{

/// What the Settings page asks for on one frame.
struct SettingsPageResult
{
  bool close = false;   // its cross, or Escape
  bool changed = false; // a setting moved in this frame: it is heard at once
  bool keep = false;    // the settings stand still after a change, or the page closed on one: they are written now
};

/// The volume of the two sliders moves by this share a key press, and the knob lands on it.
inline constexpr float SETTINGS_VOLUME_STEP = 0.05f;

/// The Settings page (D332), opened from the menu of the gear (D439) on the top bar of the Outpost and System map screens:
/// the music's volume, the effects' volume and a mute, under the heading SOUND, and later settings under headings of their
/// own. It is a sheet with a cross and no footer (D234): a setting takes effect as it is moved, and there is nothing to send.
class SettingsPage
{
public:
  void Open() noexcept
  {
    m_open = true;
  }
  /// Closes the page; true when a change was not yet kept, and is to be written now.
  bool Close() noexcept
  {
    m_open = false;
    return std::exchange(m_unkept, false);
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }

  /// Draws the page in _area and edits _settings in place.
  [[nodiscard]] SettingsPageResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, Settings& _settings);

private:
  bool m_open = false;
  bool m_unkept = false; // a change made and not yet written: a slider still moving writes once it stands
};

/// The page's controls, for tests to find: the three sliders and the mute.
inline constexpr NeuronClient::WidgetId SETTINGS_MUSIC_SLIDER = NeuronClient::MakeId("settings-music");
inline constexpr NeuronClient::WidgetId SETTINGS_EFFECTS_SLIDER = NeuronClient::MakeId("settings-effects");
inline constexpr NeuronClient::WidgetId SETTINGS_VOICE_SLIDER = NeuronClient::MakeId("settings-voice");
inline constexpr NeuronClient::WidgetId SETTINGS_MUTE = NeuronClient::MakeId("settings-mute");
inline constexpr NeuronClient::WidgetId SETTINGS_CLOSE = NeuronClient::MakeId("settings-close");

} // namespace GameApp
