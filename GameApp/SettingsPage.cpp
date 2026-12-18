#include "pch.h"

#include "SettingsPage.h"

#include "DesignTokens.h"

#include <cmath>
#include <format>
#include <string>

namespace GameApp
{

namespace
{

using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;

} // namespace

SettingsPageResult SettingsPage::Show(NeuronClient::Ui& _ui, const Rect& _area, Settings& _settings)
{
  SettingsPageResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("settings-page"), _area, theme.panel, _ui.Pixels(NeuronClient::CORNER_MILLIMETERS));
  // Its ground takes every touch its controls do not, so that nothing it covers is touched through it.
  _ui.Block(_area);
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  const Rect inner = _area.Inflated(-padding);
  float y = inner.top;

  y += _ui.Label({inner.left, y, inner.right - target - spacing, inner.bottom}, L"Settings", _ui.Heading(), theme.text);
  y += spacing * 1.5f;

  // The group's heading, in capitals as a heading is (UIDesignSystem.md 4), over a hairline.
  TextStyle heading = _ui.Body();
  heading.weight = NeuronClient::FontWeight::Bold;
  heading.singleLine = true;
  const float headingHeight = _ui.Measure(L"SOUND", heading, inner.Width()).height;
  _ui.LabelLine({inner.left, y, inner.right, y + headingHeight}, L"SOUND", heading, theme.mutedText);
  y += headingHeight + spacing * 0.5f;
  _ui.Draw().FillRect({inner.left, y, inner.right, y + 1.0f}, theme.mutedText.WithAlpha(NeuronClient::HAIRLINE_ALPHA));
  y += spacing;

  // A volume: its word and its percent on one line, the slider on the next, a full target tall.
  const auto volume = [&](NeuronClient::WidgetId _id, std::wstring_view _word, std::int32_t& _percent)
  {
    TextStyle word = _ui.Body();
    word.singleLine = true;
    TextStyle figure = heading;
    figure.align = NeuronClient::TextAlign::Trailing;
    const float lineHeight = _ui.Measure(_word, word, inner.Width()).height;
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, _word, word, theme.text);
    _ui.LabelLine({inner.left, y, inner.right, y + lineHeight}, std::format(L"{}%", _percent), figure,
                  _settings.muted ? theme.mutedText : theme.text);
    y += lineHeight;
    float share = static_cast<float>(_percent) / static_cast<float>(VOLUME_MOST_PERCENT);
    if (_ui.Slider(_id, {inner.left, y, inner.right, y + target}, share, SETTINGS_VOLUME_STEP))
    {
      const auto percent = static_cast<std::int32_t>(std::lround(share * static_cast<float>(VOLUME_MOST_PERCENT)));
      if (percent != _percent)
      {
        _percent = percent;
        result.changed = true;
      }
    }
    y += target + spacing;
  };
  volume(SETTINGS_MUSIC_SLIDER, L"Music", _settings.musicPercent);
  volume(SETTINGS_EFFECTS_SLIDER, L"Effects", _settings.effectsPercent);
  volume(SETTINGS_VOICE_SLIDER, L"Voice", _settings.voicePercent);

  if (_ui.Toggle(SETTINGS_MUTE, {inner.left, y, inner.right, y + target}, L"Mute all sound", _settings.muted,
                 NeuronClient::ToggleLook::Switch))
  {
    result.changed = true;
  }

  // Escape is the system screen's to take while the page is open, so that it closes this page and no sheet under it.
  if (_ui.CloseButton(SETTINGS_CLOSE, inner))
  {
    result.close = true;
  }
  // A change is written on the first frame that changes nothing more: a drag writes once it stands, not on every step.
  if (result.changed)
  {
    m_unkept = true;
  }
  else if (m_unkept)
  {
    m_unkept = false;
    result.keep = true;
  }
  return result;
}

} // namespace GameApp
