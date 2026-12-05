#include "pch.h"

#include "KitCardScreen.h"

#include "MapLabel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <span>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

using NeuronClient::Rect;

constexpr std::size_t SECTION_COUNT = 4;
constexpr double POPOVER_WIDTH_MILLIMETERS = 70.0;
constexpr double BUTTON_WIDTH_MILLIMETERS = 45.0;

constexpr std::array<NeuronClient::TabDesc, SECTION_COUNT> SECTIONS = {
  NeuronClient::TabDesc{L"Buttons", NeuronClient::Glyph::Square},
  NeuronClient::TabDesc{L"Options", NeuronClient::Glyph::Disc},
  NeuronClient::TabDesc{L"Overlays", NeuronClient::Glyph::Lines},
  NeuronClient::TabDesc{L"Labels", NeuronClient::Glyph::Ring},
};

constexpr std::array<NeuronClient::OptionDesc, 3> OPTIONS = {
  NeuronClient::OptionDesc{L"Hold and fight",
                           L"The guard stays at the works and fights if they land. Risk: losses if they come in strength.",
                           L"Standing order", NeuronClient::Glyph::Shield, true},
  NeuronClient::OptionDesc{
    L"Evacuate", L"Everyone leaves on the next ship. Risk: the stores are left behind.", {}, NeuronClient::Glyph::None, false},
  NeuronClient::OptionDesc{L"Send help", L"The guard goes out to meet them.", L"Default", NeuronClient::Glyph::None, false},
};

/// A crowd of marks for the labels section, as fractions of its stage, with names of every length.
struct LabelSample
{
  float x;
  float y;
  std::wstring_view name;
};

constexpr std::array<LabelSample, 14> LABEL_SAMPLES = {
  LabelSample{0.18f, 0.25f, L"Halla"},          LabelSample{0.24f, 0.32f, L"Brask"},
  LabelSample{0.30f, 0.22f, L"Tuve"},           LabelSample{0.52f, 0.50f, L"Vesper Works"},
  LabelSample{0.57f, 0.45f, L"Vesper Cut"},     LabelSample{0.56f, 0.58f, L"Contact 8 · in sight"},
  LabelSample{0.48f, 0.56f, L"the court ship"}, LabelSample{0.80f, 0.80f, L"Pale Harbor"},
  LabelSample{0.84f, 0.74f, L"Farpoint"},       LabelSample{0.12f, 0.78f, L"Ashfall"},
  LabelSample{0.62f, 0.52f, L"Vesper Guard"},   LabelSample{0.53f, 0.40f, L"Contact 9"},
  LabelSample{0.35f, 0.70f, L"Convoy P-2"},     LabelSample{0.90f, 0.20f, L"A name far too long to fit anywhere near the edge"},
};

const NeuronClient::WidgetId CHIP_POPOVER = NeuronClient::MakeId("kit-chip-popover");
const NeuronClient::WidgetId EXPLAIN_POPOVER = NeuronClient::MakeId("kit-explain-popover");
const NeuronClient::WidgetId FOOTER_PRIMARY = NeuronClient::MakeId("kit-footer-primary");
const NeuronClient::WidgetId TAB_BAR = NeuronClient::MakeId("kit-tabs");

/// A button as wide as its label needs, from _left, within _right.
[[nodiscard]] Rect ButtonAt(NeuronClient::Ui& _ui, float _left, float _top, float _right)
{
  const float width = std::min(_right - _left, _ui.Pixels(BUTTON_WIDTH_MILLIMETERS));
  return {_left, _top, _left + width, _top + _ui.TargetPixels()};
}

} // namespace

void KitCardScreen::Show(NeuronClient::Ui& _ui, const Rect& _area)
{
  const float spacing = _ui.SpacingPixels();
  const std::size_t panes = std::min(SECTION_COUNT, NeuronClient::PaneCount(_ui.Class()));

  // The bottom tab bar chooses the section; the footer holds the screen's one Primary button.
  const float tabsHeight = _ui.BottomTabsHeight();
  const Rect tabs = {_area.left, _area.bottom - tabsHeight, _area.right, _area.bottom};
  if (_ui.BottomTabs(TAB_BAR, tabs, SECTIONS, m_section))
  {
    m_last = std::format(L"tab {}", SECTIONS[m_section].label);
  }
  _ui.Remember(TAB_BAR, tabs);
  const NeuronClient::FooterLayout layout = _ui.PinnedFooter({_area.left, _area.top, _area.right, tabs.top});
  const std::vector<Rect> footer = NeuronClient::Columns(layout.footer, 2, spacing);
  if (_ui.Button(FOOTER_PRIMARY, footer[1], L"Send order", NeuronClient::Emphasis::Primary))
  {
    m_last = L"Send order (Primary)";
  }
  _ui.Remember(FOOTER_PRIMARY, footer[1]);
  const std::wstring last = L"Last: " + m_last;
  const float lastHeight = _ui.Measure(last, _ui.Body(), footer[0].Width()).height;
  _ui.Label({footer[0].left, footer[0].Center().y - lastHeight * 0.5f, footer[0].right, footer[0].bottom}, last, _ui.Body(),
            _ui.Colors().mutedText);

  // As many sections side by side as there are panes, the chosen one among them.
  const Rect page = {layout.page.left, layout.page.top, layout.page.right, layout.page.bottom - spacing};
  const std::size_t first = m_section / panes * panes;
  const std::vector<Rect> columns = NeuronClient::Columns(page, panes, spacing);
  for (std::size_t pane = 0; pane < panes && first + pane < SECTION_COUNT; ++pane)
  {
    const Rect& column = columns[pane];
    _ui.Panel(column);
    const Rect inner = column.Inflated(-spacing);
    switch (first + pane)
    {
    case 0:
      ShowButtons(_ui, inner);
      break;
    case 1:
      ShowOptions(_ui, inner);
      break;
    case 2:
      ShowOverlays(_ui, inner);
      break;
    default:
      ShowLabels(_ui, inner);
      break;
    }
  }

  // The coach marks last, so that they read where the footer and the tab bar were drawn.
  if (m_coachStep.has_value())
  {
    const std::size_t step = *m_coachStep;
    const bool firstStep = step == 0;
    const std::optional<Rect> target = _ui.Remembered(firstStep ? FOOTER_PRIMARY : TAB_BAR);
    if (target.has_value() &&
        _ui.CoachMark(NeuronClient::MakeId("kit-coach"), *target,
                      firstStep ? L"This is the screen's one Primary button." : L"These are the tabs.",
                      firstStep ? L"Everything else is dimmed. Only the button in the hole and this card take a touch: try both."
                                : L"On a phone they run along the bottom, under the thumb.",
                      std::format(L"Step {} of 2", step + 1), firstStep ? L"Next" : L"Done"))
    {
      m_coachStep = firstStep ? std::optional<std::size_t>(1) : std::nullopt;
      m_last = L"coach mark";
    }
  }
}

float KitCardScreen::Heading(NeuronClient::Ui& _ui, const Rect& _area, std::wstring_view _text)
{
  return _ui.Label(_area, _text, _ui.Heading(), _ui.Colors().text) + _ui.SpacingPixels();
}

void KitCardScreen::ShowButtons(NeuronClient::Ui& _ui, const Rect& _area)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  float top = _area.top + Heading(_ui, _area, L"Buttons and tags");

  struct Sample
  {
    std::wstring_view label;
    NeuronClient::Emphasis emphasis;
  };
  constexpr std::array<Sample, 3> BUTTONS = {Sample{L"Compare outcomes", NeuronClient::Emphasis::Secondary},
                                             Sample{L"‹ Briefing", NeuronClient::Emphasis::Quiet},
                                             Sample{L"Burn the stores", NeuronClient::Emphasis::Danger}};
  for (std::size_t index = 0; index < BUTTONS.size(); ++index)
  {
    if (_ui.Button(NeuronClient::MakeId("kit-button", index), ButtonAt(_ui, _area.left, top, _area.right), BUTTONS[index].label,
                   BUTTONS[index].emphasis))
    {
      m_last = std::wstring(BUTTONS[index].label);
    }
    top += _ui.TargetPixels() + spacing * 0.5f;
  }
  top += _ui.Label({_area.left, top, _area.right, _area.bottom}, L"Primary: the footer's Send order, the one on screen.", _ui.Body(),
                   theme.mutedText) +
         spacing;

  struct TagSample
  {
    NeuronClient::Glyph glyph;
    std::wstring_view word;
    NeuronClient::Color color;
  };
  const std::array<TagSample, 4> tags = {TagSample{NeuronClient::Glyph::Diamond, L"Needs you", theme.needs},
                                         TagSample{NeuronClient::Glyph::Shield, L"Handled for you", theme.standing},
                                         TagSample{NeuronClient::Glyph::Arrow, L"In motion", theme.motion},
                                         TagSample{NeuronClient::Glyph::Triangle, L"Overdue", theme.warning}};
  float left = _area.left;
  for (const TagSample& tag : tags)
  {
    const NeuronClient::Size size = _ui.TagSize(tag.word);
    if (left > _area.left && left + size.width > _area.right)
    {
      left = _area.left;
      top += size.height + spacing * 0.5f;
    }
    _ui.Tag({left, top, left + size.width, top + size.height}, tag.glyph, tag.word, tag.color);
    left += size.width + spacing * 1.5f;
  }
  top += _ui.TagSize(L"Ag").height + spacing;

  const std::wstring_view chipText = L"2 min old";
  const NeuronClient::Size chip = _ui.TimeChipSize(chipText);
  const Rect chipRect = {_area.left, top, _area.left + chip.width, top + chip.height};
  if (_ui.TimeChip(NeuronClient::MakeId("kit-chip"), chipRect, chipText))
  {
    _ui.OpenPopover(CHIP_POPOVER);
    m_last = L"time chip";
  }
  const std::wstring_view said = L"Seen there at 06:59. Heard here at 07:01. News from Vesper takes 2 min to reach you.";
  const float width = std::min(_ui.Pixels(POPOVER_WIDTH_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
  const NeuronClient::Size content = {width, _ui.Measure(said, _ui.Body(), width).height};
  _ui.Popover(CHIP_POPOVER, chipRect, content,
              [said](NeuronClient::Ui& _inner, const Rect& _inside) { _inner.Label(_inside, said, _inner.Body(), _inner.Colors().text); });
}

void KitCardScreen::ShowOptions(NeuronClient::Ui& _ui, const Rect& _area)
{
  float top = _area.top + Heading(_ui, _area, L"Options");
  const Rect group = {_area.left, top, _area.right, _area.bottom};
  if (const std::optional<std::size_t> chosen = _ui.OptionGroup(NeuronClient::MakeId("kit-options"), group, OPTIONS, m_option);
      chosen.has_value())
  {
    m_last = std::format(L"option {}", OPTIONS[*chosen].label);
  }
  top += _ui.OptionGroupHeight(OPTIONS, group.Width()) + _ui.SpacingPixels();
  if (_ui.Toggle(NeuronClient::MakeId("kit-switch"), {_area.left, top, _area.right, top + _ui.TargetPixels()}, L"Also make this standing",
                 m_standing, NeuronClient::ToggleLook::Switch))
  {
    m_last = m_standing ? L"switch on" : L"switch off";
  }
}

void KitCardScreen::ShowOverlays(NeuronClient::Ui& _ui, const Rect& _area)
{
  const float spacing = _ui.SpacingPixels();
  float top = _area.top + Heading(_ui, _area, L"Popover and coach marks");

  const Rect explain = ButtonAt(_ui, _area.left, top, _area.right);
  if (_ui.Button(NeuronClient::MakeId("kit-explain"), explain, L"Standing orders ?", NeuronClient::Emphasis::Quiet))
  {
    _ui.OpenPopover(EXPLAIN_POPOVER);
    m_last = L"explainer";
  }
  top += _ui.TargetPixels() + spacing * 0.5f;

  if (_ui.Button(NeuronClient::MakeId("kit-coach-start"), ButtonAt(_ui, _area.left, top, _area.right), L"Show coach marks"))
  {
    m_coachStep = 0;
    m_last = L"coach marks";
  }
  top += _ui.TargetPixels() + spacing;
  _ui.Label({_area.left, top, _area.right, _area.bottom},
            L"A tap outside a popover, or Escape, closes it and does nothing else. What it covers takes no touch.", _ui.Body(),
            _ui.Colors().mutedText);

  const std::wstring_view title = L"Standing orders";
  const std::wstring_view said =
    L"What a region does when no order from you can arrive in time. You set them in advance, on the Standing orders page.";
  const float width = std::min(_ui.Pixels(POPOVER_WIDTH_MILLIMETERS), _ui.Bounds().Width() * 0.8f);
  NeuronClient::TextStyle bold = _ui.Body();
  bold.weight = NeuronClient::FontWeight::Bold;
  const float titleHeight = _ui.Measure(title, bold, width).height;
  const float saidHeight = _ui.Measure(said, _ui.Body(), width).height;
  const NeuronClient::Size content = {width, titleHeight + saidHeight + spacing + _ui.TargetPixels()};
  _ui.Popover(EXPLAIN_POPOVER, explain, content,
              [&](NeuronClient::Ui& _inner, const Rect& _inside)
              {
                float y = _inside.top + _inner.Label(_inside, title, bold, _inner.Colors().text);
                y += _inner.Label({_inside.left, y, _inside.right, _inside.bottom}, said, _inner.Body(), _inner.Colors().text) + spacing;
                if (_inner.Button(NeuronClient::MakeId("kit-glossary"), ButtonAt(_inner, _inside.left, y, _inside.right), L"Glossary ›",
                                  NeuronClient::Emphasis::Quiet))
                {
                  m_last = L"Glossary (inside the popover)";
                  _inner.ClosePopover();
                }
              });
}

void KitCardScreen::ShowLabels(NeuronClient::Ui& _ui, const Rect& _area)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float top = _area.top + Heading(_ui, _area, L"Labels clear of marks");
  const float captionHeight = _ui.Measure(L"Ag", _ui.Body(), _area.Width()).height * 2.0f + spacing;
  const Rect stage = {_area.left, top, _area.right, std::max(top + _ui.TargetPixels(), _area.bottom - captionHeight)};
  _ui.Draw().StrokeRect(stage, theme.mutedText.WithAlpha(0.35f), 1.0f);

  const float radius = _ui.Pixels(1.5);
  std::vector<Rect> marks;
  std::vector<NeuronClient::MapLabel> labels;
  std::vector<NeuronClient::Size> sizes;
  std::vector<std::wstring_view> names;
  for (const LabelSample& sample : LABEL_SAMPLES)
  {
    const NeuronClient::Point center = {stage.left + stage.Width() * sample.x, stage.top + stage.Height() * sample.y};
    marks.push_back({center.x - radius, center.y - radius, center.x + radius, center.y + radius});
    NeuronClient::MapLabel label;
    label.leftPixels = center.x - radius;
    label.rightPixels = center.x + radius;
    label.centerYPixels = center.y;
    label.halfHeightPixels = radius;
    labels.push_back(std::move(label));
    const NeuronClient::Size measured = _ui.Measure(sample.name, _ui.Body(), stage.Width());
    sizes.push_back({std::ceil(measured.width) + 1.0f, measured.height});
    names.push_back(sample.name);
  }
  const NeuronClient::LabelPlacement placement = NeuronClient::PlaceLabels(marks, labels, sizes, radius, stage);

  for (std::size_t index = 0; index < marks.size(); ++index)
  {
    const NeuronClient::Point center = marks[index].Center();
    const std::optional<Rect>& placed = placement.rects[index];
    const bool unplaced = !placed.has_value();
    if (_ui.Mark(NeuronClient::MakeId("kit-mark", index), center, radius, unplaced ? theme.warning : theme.accent))
    {
      m_last = std::format(L"mark {}", names[index]);
    }
    if (!placed.has_value())
    {
      // A label with no room keeps its mark and its target, and is ringed here so it can be seen.
      _ui.Draw().StrokeCircle(center, radius * 2.5f, 1.5f, theme.warning);
    }
    else
    {
      _ui.Draw().Text(names[index], _ui.Body(), *placed, theme.text);
    }
  }
  _ui.Label({_area.left, stage.bottom + spacing, _area.right, _area.bottom},
            std::format(L"{} of {} labels had no room: reported, ringed, not drawn.", placement.unplaced.size(), labels.size()), _ui.Body(),
            theme.mutedText);
}

} // namespace GameApp
