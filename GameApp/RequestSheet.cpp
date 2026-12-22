#include "pch.h"

#include "RequestSheet.h"

#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <array>
#include <format>
#include <string>

namespace GameApp
{

namespace
{

using NeuronClient::Rect;
using NeuronClient::TextStyle;

constexpr double PADDING_MILLIMETERS = 3.0;
constexpr std::int64_t STEP_TENTHS = CommonLogic::TENTHS_PER_UNIT; // the split moves a unit at a time

[[nodiscard]] TextStyle SmallBold(const NeuronClient::Ui& _ui)
{
  // Never smaller than body text (MvpPlan 3.9): set apart by weight and case only.
  TextStyle style = _ui.Body();
  style.weight = NeuronClient::FontWeight::Bold;
  style.singleLine = true;
  return style;
}

} // namespace

CommonLogic::OrderRequest RequestSheet::Split(const RequestCard& _card, std::int64_t _materialsTenths, std::int64_t _propellantTenths)
{
  CommonLogic::OrderRequest order = _card.drafted.value_or(CommonLogic::OrderRequest{});
  const std::int64_t hold = CommonLogic::CONVOY_LOAD_UNITS * CommonLogic::TENTHS_PER_UNIT;
  const std::int64_t materials = std::clamp<std::int64_t>(_materialsTenths, 0, std::min(_card.mostMaterialsTenths, hold));
  const std::int64_t propellant = std::clamp<std::int64_t>(_propellantTenths, 0, std::min(_card.mostPropellantTenths, hold - materials));
  order.cargoMaterialsTenths = static_cast<std::uint32_t>(materials);
  order.cargoPropellantTenths = static_cast<std::uint32_t>(propellant);
  return order;
}

RequestSheetResult RequestSheet::Show(NeuronClient::Ui& _ui, const Rect& _area, const BaseSnapshot& _base, const RequestCard& _card)
{
  static_cast<void>(_base);
  RequestSheetResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  _ui.Sheet(NeuronClient::MakeId("order-sheet"), _area, _ui.Colors().panel, _ui.Pixels(0.5));
  const float padding = _ui.Pixels(PADDING_MILLIMETERS);
  const float spacing = _ui.SpacingPixels();
  // The footer holds the answers, and only while one can be given; the cross closes (D234).
  const Rect inner = _area.Inflated(-padding);
  // One its governor took can be changed where the colony's plan sheet is (D431).
  const bool changeable = _card.taken && _card.alterable && _card.drafted.has_value();
  const NeuronClient::FooterLayout footer =
    _card.answerable || changeable ? _ui.PinnedFooter(inner, 1) : NeuronClient::FooterLayout{inner, {}};
  const Rect page = footer.page;
  const float target = _ui.TargetPixels();
  const TextStyle small = SmallBold(_ui);
  const float smallHeight = _ui.Measure(L"0", small, page.Width()).height;
  float y = page.top;

  // The heading: who asks and for what, and whether it is still to answer.
  y += _ui.Label({page.left, y, page.right - target - spacing, page.bottom}, _card.title, _ui.Heading(), theme.text);
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, _card.standing, small, _card.answerable ? theme.needs : theme.mutedText);
  y += smallHeight + spacing;

  // Why it asks, and the order it drafted.
  _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"WHY", small, theme.mutedText);
  y += smallHeight;
  y += _ui.Label({page.left, y, page.right, page.bottom}, _card.asks, _ui.Body(), theme.text) + spacing * 0.5f;
  const bool cargo = _card.drafted.has_value() && _card.drafted->kind == CommonLogic::OrderKind::SendCargo;
  if (!_card.offers.empty())
  {
    _ui.LabelLine({page.left, y, page.right, y + smallHeight}, L"DRAFTED", small, theme.mutedText);
    y += smallHeight;
    std::wstring offers = _card.offers;
    if (cargo && m_splitting)
    {
      const CommonLogic::OrderRequest split = Split(_card, m_materialsTenths, m_propellantTenths);
      offers = std::format(L"Send a freighter with {} materials and {} propellant.", UnitsText(split.cargoMaterialsTenths),
                           UnitsText(split.cargoPropellantTenths));
    }
    y += _ui.Label({page.left, y, page.right, page.bottom}, offers, _ui.Body(), theme.text) + spacing * 0.5f;
  }

  // The load split (D243): a unit less or more of each good, held to what the base spares and a hold.
  if (cargo && m_splitting && _card.answerable)
  {
    const float row = target;
    const std::array<std::pair<const wchar_t*, std::int64_t*>, 2> goods{std::pair{L"Materials", &m_materialsTenths},
                                                                        std::pair{L"Propellant", &m_propellantTenths}};
    for (std::size_t index = 0; index < goods.size(); ++index)
    {
      const auto& [name, tenths] = goods[index];
      const Rect line = {page.left, y, page.right, y + row};
      const Rect less = {line.right - 2.0f * target - spacing, line.top, line.right - target - spacing, line.bottom};
      const Rect more = {line.right - target, line.top, line.right, line.bottom};
      _ui.LabelLine({line.left, line.top, less.left - spacing, line.bottom}, std::format(L"{} {}", name, UnitsText(*tenths)), _ui.Body(),
                    theme.text);
      if (_ui.Button(NeuronClient::MakeId("request-sheet-less", index), less, L"−", NeuronClient::Emphasis::Quiet))
      {
        *tenths -= STEP_TENTHS;
      }
      if (_ui.Button(NeuronClient::MakeId("request-sheet-more", index), more, L"+", NeuronClient::Emphasis::Quiet))
      {
        *tenths += STEP_TENTHS;
      }
      y += row + spacing * 0.5f;
    }
    const CommonLogic::OrderRequest split = Split(_card, m_materialsTenths, m_propellantTenths);
    m_materialsTenths = split.cargoMaterialsTenths;
    m_propellantTenths = split.cargoPropellantTenths;
  }
  y += spacing * 0.5f;
  y += _ui.Label({page.left, y, page.right, page.bottom}, _card.note, _ui.Body(), theme.mutedText) + spacing * 0.5f;
  if (_card.answerable && !_card.lands.empty())
  {
    _ui.Label({page.left, y, page.right, page.bottom}, _card.lands, _ui.Body(), theme.text);
  }

  // The footer: Send, Alter where the order has an editor, and Refuse; leave to found is granted or
  // refused (D243).
  if (_card.answerable)
  {
    const bool alterable = _card.drafted.has_value() && _card.alterable;
    const bool found = _card.kind == CommonLogic::RequestKind::Found;
    const std::size_t buttons = (_card.drafted.has_value() ? 1 : 0) + (alterable ? 1 : 0) + (found ? 1 : 0) + 1;
    const float width = (footer.footer.Width() - spacing * static_cast<float>(buttons - 1)) / static_cast<float>(buttons);
    Rect button = {footer.footer.left, footer.footer.top, footer.footer.left + width, footer.footer.bottom};
    const auto next = [&] { button = {button.right + spacing, button.top, button.right + spacing + width, button.bottom}; };
    if (_card.drafted.has_value() &&
        _ui.Button(NeuronClient::MakeId("request-sheet-send", m_request.value_or(0)), button, L"Send", NeuronClient::Emphasis::Primary))
    {
      const CommonLogic::OrderRequest order = cargo && m_splitting ? Split(_card, m_materialsTenths, m_propellantTenths) : *_card.drafted;
      if (!cargo || order.cargoMaterialsTenths + order.cargoPropellantTenths > 0)
      {
        result.send = order;
      }
    }
    if (_card.drafted.has_value())
    {
      next();
    }
    if (found)
    {
      if (_ui.Button(NeuronClient::MakeId("request-sheet-grant", m_request.value_or(0)), button, L"Grant", NeuronClient::Emphasis::Primary))
      {
        result.grant = true;
      }
      next();
    }
    if (alterable)
    {
      if (_ui.Button(NeuronClient::MakeId("request-sheet-alter", m_request.value_or(0)), button, L"Alter",
                     NeuronClient::Emphasis::Secondary))
      {
        if (cargo)
        {
          m_splitting = !m_splitting;
          m_materialsTenths = _card.drafted->cargoMaterialsTenths;
          m_propellantTenths = _card.drafted->cargoPropellantTenths;
        }
        else if (_card.drafted->kind == CommonLogic::OrderKind::SetPlan)
        {
          result.alterPlan = _card.drafted->plan;
        }
        else
        {
          result.alterShip = SendRequest{_card.drafted->ship, _card.drafted->site};
        }
      }
      next();
    }
    if (_ui.Button(NeuronClient::MakeId("request-sheet-refuse", m_request.value_or(0)), button, L"Refuse",
                   NeuronClient::Emphasis::Secondary))
    {
      result.refuse = true;
    }
  }
  else if (changeable && _ui.Button(NeuronClient::MakeId("request-sheet-change", m_request.value_or(0)), footer.footer, L"Change the plan",
                                    NeuronClient::Emphasis::Secondary))
  {
    result.alterPlan = _card.drafted->plan;
  }
  // The cross last, so that the keyboard reaches the answers first.
  if (_ui.CloseButton(NeuronClient::MakeId("request-sheet-close"), inner) || _ui.EscapePressed())
  {
    result.close = true;
  }
  return result;
}

} // namespace GameApp
