#include "pch.h"

#include "OrderComposer.h"

#include "ResponseBudget.h"
#include "SeatReading.h"
#include "SeatText.h"
#include "Tuning.h"

#include <algorithm>
#include <cstddef>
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

constexpr double STEP_BUTTON_MILLIMETERS = 14.0;
constexpr std::int64_t RETURN_DAYS_MOST = 30;
constexpr std::uint32_t CONVOYS_MOST = 16;

/// "‹ label ›": steps _index through _count choices. True when it changed.
bool Stepper(NeuronClient::Ui& _ui, const char* _name, const NeuronClient::Rect& _row, std::wstring_view _label, std::size_t& _index,
             std::size_t _count)
{
  if (_count == 0)
  {
    return false;
  }
  const float button = std::min(_ui.Pixels(STEP_BUTTON_MILLIMETERS), _row.Width() / 3.0f);
  bool changed = false;
  if (_ui.Button(NeuronClient::MakeId(_name, 0), {_row.left, _row.top, _row.left + button, _row.bottom}, L"‹"))
  {
    _index = (_index + _count - 1) % _count;
    changed = true;
  }
  if (_ui.Button(NeuronClient::MakeId(_name, 1), {_row.right - button, _row.top, _row.right, _row.bottom}, L"›"))
  {
    _index = (_index + 1) % _count;
    changed = true;
  }
  NeuronClient::TextStyle style = _ui.Body();
  style.align = NeuronClient::TextAlign::Center;
  const float width = _row.Width() - button * 2.0f;
  const float height = _ui.Measure(_label, style, width).height;
  _ui.Label({_row.left + button, _row.top + std::max(0.0f, (_row.Height() - height) * 0.5f), _row.right - button, _row.bottom}, _label,
            style, _ui.Colors().text);
  return changed;
}

/// From how far the raiders' sensors, of Pale Harbor's class (section 14), see a drive at this thrust.
[[nodiscard]] double SeenFromAu(std::int32_t _thrustMilliG) noexcept
{
  return _thrustMilliG > CommonLogic::LOW_BURN_CEILING_MILLI_G ? CommonLogic::PALE_HARBOR_HARD_BURN_REACH_AU
                                                               : CommonLogic::PALE_HARBOR_LOW_BURN_REACH_AU;
}

[[nodiscard]] std::optional<CommonLogic::SimTime> ArrivalOf(const CommonLogic::OperationPreview& _preview)
{
  for (const CommonLogic::Expectation& mark : _preview.expected)
  {
    if (mark.moment == CommonLogic::OperationMoment::Arrives)
    {
      return mark.at;
    }
  }
  return std::nullopt;
}

} // namespace

void OrderComposer::Open(std::optional<CommonLogic::ForceId> _force, std::optional<CommonLogic::BodyId> _target,
                         const CommonLogic::SeatBrief& _brief)
{
  m_aim = 0;
  m_thrust = 0;
  m_end = 0;
  m_returnDays = 3;
  m_convoy = 0;
  m_status.clear();
  if (_force.has_value())
  {
    for (std::size_t index = 0; index < _brief.forces.size(); ++index)
    {
      if (_brief.forces[index].force == *_force)
      {
        m_force = index;
      }
    }
  }
  if (_target.has_value())
  {
    m_target = _target->index;
  }
}

CommonLogic::OrderRequest OrderComposer::Request(const SeatFeed& _feed, std::size_t _thrust) const
{
  CommonLogic::OrderRequest request;
  request.kind = CommonLogic::OrderKind::Operation;
  request.operation.aim = static_cast<CommonLogic::Aim>(m_aim);
  request.operation.target = CommonLogic::BodyId{static_cast<std::uint16_t>(m_target)};
  request.operation.thrustMilliG =
    CommonLogic::OPERATION_THRUSTS_MILLI_G[std::min(_thrust, CommonLogic::OPERATION_THRUSTS_MILLI_G.size() - 1)];
  request.operation.end = static_cast<CommonLogic::EndCondition>(m_end);
  request.operation.returnBy = _feed.now + CommonLogic::SimDuration::Days(m_returnDays);
  request.operation.convoy = m_convoy;
  if (_feed.brief == nullptr)
  {
    return request;
  }
  if (request.operation.aim == CommonLogic::Aim::Found)
  {
    if (m_region < _feed.brief->regions.size())
    {
      request.recipient = _feed.brief->regions[m_region].region;
    }
  }
  else if (m_force < _feed.brief->forces.size())
  {
    request.recipient = _feed.brief->forces[m_force].command;
  }
  return request;
}

std::vector<std::wstring> OrderComposer::LeftWithoutRelief(const SeatFeed& _feed) const
{
  std::vector<std::wstring> left;
  if (!_feed.Ready() || m_force >= _feed.brief->forces.size() || static_cast<CommonLogic::Aim>(m_aim) == CommonLogic::Aim::Found)
  {
    return left;
  }
  const std::vector<CommonLogic::BodyId> with = DockedHelpers(*_feed.view);
  const std::vector<CommonLogic::BodyId> without = DockedHelpers(*_feed.view, _feed.brief->forces[m_force].force);
  if (with.size() == without.size())
  {
    return left; // the force is not docked anywhere the seat knows of, so sending it takes nothing away
  }
  for (const CommonLogic::BriefRegion& region : _feed.brief->regions)
  {
    for (const CommonLogic::BriefSettlement& settlement : region.settlements)
    {
      const CommonLogic::ResponseLine before = BudgetOf(_feed, region, settlement, with).line;
      const CommonLogic::ResponseLine after = BudgetOf(_feed, region, settlement, without).line;
      if (static_cast<std::uint8_t>(after) > static_cast<std::uint8_t>(before))
      {
        left.push_back(BodyName(*_feed.system, settlement.body));
      }
    }
  }
  return left;
}

ComposerResult OrderComposer::Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders)
{
  ComposerResult result;
  const NeuronClient::Theme& theme = _ui.Colors();
  const float spacing = _ui.SpacingPixels();
  const float target = _ui.TargetPixels();
  _ui.Panel(_area);
  const NeuronClient::Rect inside = _area.Inflated(-spacing);
  float top = inside.top;
  if (!_feed.Ready())
  {
    return result;
  }
  const CommonLogic::SeatBrief& brief = *_feed.brief;
  const CommonLogic::StarSystem& system = *_feed.system;
  const auto row = [&]() { return NeuronClient::Rect{inside.left, top, inside.right, top + target}; };
  const auto label = [&](std::wstring_view _text, NeuronClient::Color _color)
  { top += _ui.Label({inside.left, top, inside.right, inside.bottom}, _text, _ui.Body(), _color) + spacing * 0.5f; };

  top += _ui.Label({inside.left, top, inside.right, inside.bottom}, L"An operation", _ui.Heading(), theme.text) + spacing;

  static_cast<void>(Stepper(_ui, "compose-aim", row(), AimName(static_cast<CommonLogic::Aim>(m_aim)), m_aim, CommonLogic::AIM_COUNT));
  top += target + spacing * 0.5f;
  const bool found = static_cast<CommonLogic::Aim>(m_aim) == CommonLogic::Aim::Found;
  if (found)
  {
    const std::wstring from =
      m_region < brief.regions.size() ? L"Paid for by " + Widen(brief.regions[m_region].name) : std::wstring(L"No region");
    static_cast<void>(Stepper(_ui, "compose-region", row(), from, m_region, brief.regions.size()));
  }
  else
  {
    const std::wstring force = m_force < brief.forces.size() ? Capitalized(Widen(brief.forces[m_force].name)) : std::wstring(L"No force");
    static_cast<void>(Stepper(_ui, "compose-force", row(), force, m_force, brief.forces.size()));
  }
  top += target + spacing * 0.5f;
  static_cast<void>(Stepper(_ui, "compose-target", row(),
                            L"To " + BodyName(system, CommonLogic::BodyId{static_cast<std::uint16_t>(m_target)}), m_target,
                            system.BodyCount()));
  top += target + spacing * 0.5f;
  if (static_cast<CommonLogic::Aim>(m_aim) == CommonLogic::Aim::Escort)
  {
    std::size_t convoy = m_convoy;
    static_cast<void>(Stepper(_ui, "compose-convoy", row(), L"With " + ConvoyName(*_feed.view, system, m_convoy), convoy, CONVOYS_MOST));
    m_convoy = static_cast<std::uint32_t>(convoy);
    top += target + spacing * 0.5f;
  }

  // The three thrusts, each with what it costs (MvpPlan 3.10).
  std::optional<CommonLogic::OperationPreview> chosen;
  for (std::size_t index = 0; index < CommonLogic::OPERATION_THRUSTS_MILLI_G.size(); ++index)
  {
    const std::int32_t thrust = CommonLogic::OPERATION_THRUSTS_MILLI_G[index];
    const std::optional<CommonLogic::OperationPreview> preview = _orders.Preview(Request(_feed, index));
    std::wstring text = std::format(L"{}{}", index == m_thrust ? L"▸ " : L"", ThrustText(thrust));
    if (preview.has_value())
    {
      const std::optional<CommonLogic::SimTime> arrives = ArrivalOf(*preview);
      text +=
        std::format(L" · {} · {} propellant · seen from {:g} AU",
                    arrives.has_value() ? std::format(L"arrives {}", ClockText(*arrives, _feed.now)) : std::wstring(L"passes and returns"),
                    TenthsText(preview->propellantTenths), SeenFromAu(thrust));
    }
    else
    {
      text += L" · cannot be flown";
    }
    if (_ui.Button(NeuronClient::MakeId("compose-thrust", index), row(), text))
    {
      m_thrust = index;
    }
    if (index == m_thrust)
    {
      chosen = preview;
    }
    top += target + spacing * 0.5f;
  }

  static_cast<void>(
    Stepper(_ui, "compose-end", row(), EndName(static_cast<CommonLogic::EndCondition>(m_end)), m_end, CommonLogic::END_CONDITION_COUNT));
  top += target + spacing * 0.5f;
  if (static_cast<CommonLogic::EndCondition>(m_end) == CommonLogic::EndCondition::ReturnByDate)
  {
    std::size_t days = static_cast<std::size_t>(m_returnDays - 1);
    static_cast<void>(Stepper(_ui, "compose-return", row(),
                              L"Back by " + DayClockText(_feed.now + CommonLogic::SimDuration::Days(m_returnDays)), days,
                              static_cast<std::size_t>(RETURN_DAYS_MOST)));
    m_returnDays = static_cast<std::int64_t>(days) + 1;
    top += target + spacing * 0.5f;
  }

  // What it will report, and when the word is due.
  top += spacing * 0.5f;
  if (chosen.has_value())
  {
    label(L"It will report:", theme.mutedText);
    for (const CommonLogic::Expectation& mark : chosen->expected)
    {
      label(std::format(L"It {}: there {}, word here {}", MomentName(mark.moment), ClockText(mark.at, _feed.now),
                        ClockText(mark.due, _feed.now)),
            theme.text);
    }
  }
  else
  {
    label(L"This operation cannot be sent as it stands.", theme.mutedText);
  }
  const std::vector<std::wstring> left = LeftWithoutRelief(_feed);
  std::wstring absence = L"Its absence leaves no settlement without relief.";
  if (!left.empty())
  {
    absence = L"Its absence leaves without relief: ";
    for (std::size_t index = 0; index < left.size(); ++index)
    {
      if (index > 0)
      {
        absence += L", ";
      }
      absence += left[index];
    }
    absence += L".";
  }
  label(absence, theme.text);
  top += spacing * 0.5f;

  const float half = (inside.Width() - spacing) * 0.5f;
  if (_ui.Button(NeuronClient::MakeId("compose-send"), {inside.left, top, inside.left + half, top + target}, L"Send"))
  {
    const CommonLogic::OrderRequest request = Request(_feed, m_thrust);
    const std::optional<CommonLogic::OrderMoments> moments = _orders.Draft(request);
    if (chosen.has_value() && _orders.Submit(request).has_value())
    {
      result.sent = true;
      m_status = moments.has_value() ? std::format(L"Sent: it lands {}, and is acknowledged here {}.", ClockText(moments->lands, _feed.now),
                                                   ClockText(moments->acknowledged, _feed.now))
                                     : std::wstring(L"Sent.");
    }
    else
    {
      m_status = L"The operation could not be sent.";
    }
  }
  if (_ui.Button(NeuronClient::MakeId("compose-close"), {inside.right - half, top, inside.right, top + target}, L"Close") ||
      _ui.EscapePressed())
  {
    result.close = true;
  }
  top += target + spacing;
  if (!m_status.empty())
  {
    label(m_status, theme.text);
  }
  return result;
}

} // namespace GameApp
