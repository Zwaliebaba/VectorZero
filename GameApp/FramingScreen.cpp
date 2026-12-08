#include "pch.h"

#include "FramingScreen.h"

#include "Arden.h"
#include "MapLabels.h"
#include "Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace GameApp
{

namespace
{

constexpr std::array<std::wstring_view, 3> FRAMING_NAMES = {L"Home", L"Home and Vesper", L"Whole system"};
constexpr std::array<FramingKind, 3> FRAMING_KINDS = {FramingKind::Neighborhood, FramingKind::TwoRegions, FramingKind::WholeSystem};
constexpr double BODY_RADIUS_MILLIMETERS = 1.2;
constexpr double STAR_RADIUS_MILLIMETERS = 2.5;

/// Names in the system are plain ASCII.
[[nodiscard]] std::wstring Widen(std::string_view _text)
{
  return {_text.begin(), _text.end()};
}

} // namespace

FramingScreen::FramingScreen()
  : m_system(CommonLogic::MakeArden())
{
}

double FramingScreen::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, CommonLogic::SimTime _now)
{
  const NeuronClient::Theme& theme = _ui.Colors();
  NeuronClient::DrawList& draw = _ui.Draw();
  const float spacing = _ui.SpacingPixels();
  const double seconds = _now.InSeconds();

  const NeuronClient::Rect choice = {_area.left, _area.top, _area.right, _area.top + _ui.TargetPixels()};
  _ui.Choice(NeuronClient::MakeId("framing"), choice, FRAMING_NAMES, m_kind);
  const NeuronClient::Rect map = {_area.left, choice.bottom + spacing, _area.right, _area.bottom};
  const NeuronClient::Size mapSize = {map.Width(), map.Height()};

  if (m_framedKind != m_kind || mapSize.width != m_framedSize.width || mapSize.height != m_framedSize.height)
  {
    m_framing = FrameFor(FRAMING_KINDS[m_kind], m_system, seconds, static_cast<double>(mapSize.width) / std::max(1.0f, mapSize.height));
    m_framedKind = m_kind;
    m_framedSize = mapSize;
  }
  m_camera.Frame(m_framing.center, m_framing.widthMeters, mapSize);
  const auto toScreen = [&](CommonLogic::Vec2 _position)
  {
    const NeuronClient::Point point = m_camera.ToScreen({_position.x, _position.y});
    return NeuronClient::Point{point.x + map.left, point.y + map.top};
  };

  // Orbits, then Arden, then the bodies, then their names above everything.
  for (std::size_t index = 0; index < m_system.GroupCount(); ++index)
  {
    const CommonLogic::BoundGroup& group = m_system.GroupAt(CommonLogic::GroupId{static_cast<std::uint16_t>(index)});
    const CommonLogic::Vec2 around = group.parent.has_value() ? m_system.GroupCenterAt(*group.parent, seconds) : CommonLogic::Vec2{};
    draw.StrokeCircle(toScreen(around), m_camera.ToPixels(group.orbit.radiusMeters), 1.0f, theme.mutedText.WithAlpha(0.6f));
  }
  draw.FillCircle(toScreen({}), _ui.Pixels(STAR_RADIUS_MILLIMETERS), NeuronClient::Color{1.0f, 0.85f, 0.45f, 1.0f});

  const float bodyRadius = _ui.Pixels(BODY_RADIUS_MILLIMETERS);
  std::vector<std::optional<NeuronClient::Point>> points(m_system.BodyCount());
  for (std::size_t index = 0; index < m_system.BodyCount(); ++index)
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(index)};
    const NeuronClient::Point point = toScreen(m_system.BodyPositionAt(body, seconds));
    if (!map.Inflated(_ui.TargetPixels()).Contains(point))
    {
      continue;
    }
    points[index] = point;
    const bool selected = m_selectedBody == index;
    if (_ui.Mark(NeuronClient::MakeId("body", index), point, bodyRadius, selected ? theme.focus : theme.accent))
    {
      m_selectedBody = index;
    }
  }

  // Marks closer than a touch target share a name, since a finger cannot tell them apart either:
  // at the whole system's scale, a bound group is one name.
  const std::vector<MapLabel> labels = LabelBodies(m_system, points, bodyRadius, _ui.TargetPixels());
  std::vector<std::wstring> texts;
  std::vector<NeuronClient::Size> sizes;
  texts.reserve(labels.size());
  sizes.reserve(labels.size());
  for (const MapLabel& label : labels)
  {
    texts.push_back(Widen(label.text));
    const NeuronClient::Size measured = _ui.Measure(texts.back(), _ui.Body(), map.Width());
    // A pixel to spare, so that the layout does not wrap a line measured to fit exactly.
    sizes.push_back({std::ceil(measured.width) + 1.0f, measured.height});
  }
  // No name over a mark, Arden's among them, nor past the edge of the map.
  std::vector<NeuronClient::Rect> marks;
  marks.reserve(points.size() + 1);
  for (const std::optional<NeuronClient::Point>& point : points)
  {
    if (point.has_value())
    {
      marks.push_back(NeuronClient::Rect{point->x, point->y, point->x, point->y}.Inflated(bodyRadius));
    }
  }
  const NeuronClient::Point star = toScreen({});
  marks.push_back(NeuronClient::Rect{star.x, star.y, star.x, star.y}.Inflated(_ui.Pixels(STAR_RADIUS_MILLIMETERS)));
  const NeuronClient::LabelPlacement placed = NeuronClient::PlaceLabels(marks, labels, sizes, bodyRadius, map);
  for (std::size_t index = 0; index < labels.size(); ++index)
  {
    const std::optional<NeuronClient::Rect>& rect = placed.rects[index];
    if (!rect.has_value())
    {
      continue;
    }
    const bool selected =
      m_selectedBody.has_value() && std::ranges::find(labels[index].bodies, *m_selectedBody) != labels[index].bodies.end();
    draw.Text(texts[index], _ui.Body(), *rect, selected ? theme.text : theme.mutedText);
  }

  // A scale bar of at most a quarter of the map, and the time.
  const ScaleBar bar = ScaleBarFor(m_framing.widthMeters);
  const float barPixels = m_camera.ToPixels(bar.meters);
  const float barY = map.bottom - spacing * 2.0f;
  draw.Line({map.left + spacing, barY}, {map.left + spacing + barPixels, barY}, 2.0f, theme.text);
  draw.Line({map.left + spacing, barY - spacing}, {map.left + spacing, barY}, 2.0f, theme.text);
  draw.Line({map.left + spacing + barPixels, barY - spacing}, {map.left + spacing + barPixels, barY}, 2.0f, theme.text);
  const float textHeight = _ui.Measure(bar.label, _ui.Body(), map.Width()).height;
  draw.Text(bar.label, _ui.Body(), {map.left + spacing, barY - spacing - textHeight, map.right, barY - spacing}, theme.text);

  std::wstring status = std::format(L"Since launch: {}", Widen(CommonLogic::FormatDuration(_now - CommonLogic::SimTime::Start())));
  if (m_selectedBody.has_value())
  {
    const CommonLogic::BodyId body{static_cast<std::uint16_t>(*m_selectedBody)};
    const double fromArden = m_system.BodyPositionAt(body, seconds).Length() / CommonLogic::METERS_PER_AU;
    status += std::format(L" · {} is {:.4f} AU from Arden", Widen(m_system.BodyAt(body).name), fromArden);
  }
  _ui.Label({map.left + spacing, map.top + spacing, map.right - spacing, map.bottom}, status, _ui.Body(), theme.text);

  return RedrawIntervalSeconds(m_system, m_camera.PixelsPerUnit());
}

} // namespace GameApp
