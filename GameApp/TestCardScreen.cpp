#include "pch.h"

#include "TestCardScreen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::array<std::wstring_view, 8> CAPTIONS = {
  L"Filled rectangles",   L"Rounded corners",        L"Outlines 1, 2 and 4 px", L"Discs of 2 to 20 px",
  L"Rings 1, 2 and 3 px", L"Lines 1, 2, 3 and 5 px", L"Hairlines every 15°",    L"Half-transparent overlaps",
};

} // namespace

void TestCardScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area)
{
  using NeuronClient::Color;
  using NeuronClient::Point;
  using NeuronClient::Rect;

  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const std::size_t columns = _ui.Class() == NeuronClient::SizeClass::OneColumn ? 2 : 4;
  const std::vector<Rect> cells = NeuronClient::GridCells(_area, columns, CAPTIONS.size() / columns, spacing);

  const std::array<Color, 4> colors = {theme.text, theme.accent, Color{0.95f, 0.45f, 0.35f, 1.0f}, Color{0.45f, 0.85f, 0.55f, 1.0f}};

  for (std::size_t index = 0; index < cells.size(); ++index)
  {
    const Rect& cell = cells[index];
    _ui.Panel(cell);
    const float captionHeight = _ui.Label(cell.Inflated(-spacing), CAPTIONS[index], _ui.Body(), theme.mutedText);
    const Rect stage = {cell.left + spacing, cell.top + spacing * 2.0f + captionHeight, cell.right - spacing, cell.bottom - spacing};
    const Point center = stage.Center();
    const float size = std::max(4.0f, std::min(stage.Width(), stage.Height()));
    const float step = stage.Width() / 4.0f;

    switch (index)
    {
    case 0:
      for (int item = 0; item < 4; ++item)
      {
        const float x = stage.left + step * (static_cast<float>(item) + 0.2f);
        const float extent = size * 0.15f * static_cast<float>(item + 1);
        draw.FillRect({x, center.y - extent * 0.5f, x + step * 0.6f, center.y + extent * 0.5f}, colors[static_cast<std::size_t>(item)]);
      }
      break;
    case 1:
      for (int item = 0; item < 3; ++item)
      {
        const float x = stage.left + stage.Width() / 3.0f * static_cast<float>(item);
        const float radius = std::array<float, 3>{2.0f, 6.0f, 12.0f}[static_cast<std::size_t>(item)];
        draw.FillRect({x + spacing, center.y - size * 0.3f, x + stage.Width() / 3.0f - spacing, center.y + size * 0.3f}, theme.accent,
                      radius);
      }
      break;
    case 2:
      for (int item = 0; item < 3; ++item)
      {
        const float x = stage.left + stage.Width() / 3.0f * static_cast<float>(item);
        const float thickness = std::array<float, 3>{1.0f, 2.0f, 4.0f}[static_cast<std::size_t>(item)];
        draw.StrokeRect({x + spacing, center.y - size * 0.3f, x + stage.Width() / 3.0f - spacing, center.y + size * 0.3f}, theme.text,
                        thickness, item == 2 ? 8.0f : 0.0f);
      }
      break;
    case 3:
      for (int item = 0; item < 4; ++item)
      {
        const float radius = std::array<float, 4>{2.0f, 5.0f, 10.0f, 20.0f}[static_cast<std::size_t>(item)];
        draw.FillCircle({stage.left + step * (static_cast<float>(item) + 0.5f), center.y}, std::min(radius, step * 0.45f),
                        colors[static_cast<std::size_t>(item)]);
      }
      break;
    case 4:
      for (int item = 0; item < 3; ++item)
      {
        draw.StrokeCircle(center, size * (0.15f + 0.12f * static_cast<float>(item)), static_cast<float>(item + 1), theme.text);
      }
      break;
    case 5:
      for (int item = 0; item < 4; ++item)
      {
        const float width = std::array<float, 4>{1.0f, 2.0f, 3.0f, 5.0f}[static_cast<std::size_t>(item)];
        const float y = stage.top + stage.Height() / 4.0f * (static_cast<float>(item) + 0.5f);
        draw.Line({stage.left + spacing, y + step * 0.3f}, {stage.right - spacing, y - step * 0.3f}, width,
                  colors[static_cast<std::size_t>(item)]);
      }
      break;
    case 6:
      for (int item = 0; item <= 12; ++item)
      {
        const double angle = std::numbers::pi * static_cast<double>(item) / 12.0;
        const float reach = size * 0.45f;
        const Point end = {center.x + reach * static_cast<float>(std::cos(angle)), center.y - reach * static_cast<float>(std::sin(angle))};
        draw.Line({center.x, center.y + size * 0.2f}, {end.x, end.y + size * 0.2f}, 1.0f, theme.text);
      }
      break;
    default:
    {
      const float radius = size * 0.25f;
      draw.FillCircle({center.x - radius * 0.6f, center.y}, radius, colors[1].WithAlpha(0.5f));
      draw.FillCircle({center.x + radius * 0.6f, center.y}, radius, colors[2].WithAlpha(0.5f));
      draw.FillRect({center.x - radius, center.y - radius * 0.3f, center.x + radius, center.y + radius * 0.3f}, colors[3].WithAlpha(0.5f),
                    4.0f);
      break;
    }
    }
  }
}

} // namespace GameApp
