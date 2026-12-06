#include "pch.h"

#include "AnswerComparison.h"

#include "Ledger.h"
#include "Track.h"
#include "Tuning.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace CommonLogic
{

namespace
{

constexpr std::int64_t MATERIAL_TENTHS = 10;

/// The rows of an answer that fights: _points counted, dug in or not, against the contact's band
/// at the region's limit.
void Fights(AnswerComparison& _answer, const CompareInputs& _inputs, std::optional<std::int32_t> _points, bool _dugIn)
{
  if (!_points.has_value() || *_points <= 0)
  {
    return;
  }
  _answer.dugIn = _dugIn;
  _answer.ownPoints = EffectivePoints(*_points, _dugIn);
  if (_inputs.enemyLowPoints.has_value() && _inputs.enemyHighPoints.has_value())
  {
    _answer.wouldFight = Accepts(_inputs.limit, *_answer.ownPoints, BandPointsOf(*_inputs.enemyLowPoints, *_inputs.enemyHighPoints));
  }
}

[[nodiscard]] AnswerComparison Compare(Response _response, const CompareInputs& _inputs)
{
  AnswerComparison answer;
  answer.response = _response;
  const std::int32_t guard = _inputs.guardPoints.value_or(0);
  switch (_response)
  {
  case Response::StandTo:
    answer.outputPercent = STAND_TO_OUTPUT_PERCENT;
    Fights(answer, _inputs, _inputs.guardPoints, true);
    break;
  case Response::Shadow:
    // One point splits off the guard and is away; what stays is still behind its walls.
    if (guard > 0)
    {
      answer.leavingPoints = SHADOW_POINTS;
      Fights(answer, _inputs, guard - SHADOW_POINTS, true);
    }
    break;
  case Response::CoverTheApproach:
    // The guard goes out and fights without its walls, as the governor counts it.
    Fights(answer, _inputs, _inputs.guardPoints, false);
    break;
  case Response::Hold:
  case Response::EvacuateAndScuttle:
    Fights(answer, _inputs, _inputs.guardPoints, true);
    break;
  case Response::BuyThemOff:
    // The price as it stands, not the least first price (D63, D75).
    if (_inputs.buyOffPriceTenths.has_value())
    {
      answer.priceMaterials = (*_inputs.buyOffPriceTenths + MATERIAL_TENTHS - 1) / MATERIAL_TENTHS;
    }
    break;
  case Response::RelieveWhenTheClockStarts:
    // The reserve arrives after the raiders and fights without being dug in.
    answer.leavingPoints = _inputs.reservePoints.value_or(0);
    Fights(answer, _inputs, _inputs.reservePoints, false);
    break;
  case Response::RelieveAtOnce:
    // If it gets there first, it fights dug in.
    answer.leavingPoints = _inputs.reservePoints.value_or(0);
    Fights(answer, _inputs, _inputs.reservePoints, true);
    break;
  case Response::Ration:
    answer.outputPercent = RATION_PERCENT;
    break;
  case Response::EmergencyRun:
    answer.deliveredUnits = CONVOY_LOAD_UNITS - CONVOY_LOAD_UNITS * EMERGENCY_RUN_BURNED_THIRDS / 3;
    break;
  case Response::Buy:
    answer.deliveredUnits = CONVOY_LOAD_UNITS;
    answer.priceMaterials = CONVOY_LOAD_UNITS * TRADER_MATERIALS_PER_PROPELLANT;
    break;
  case Response::Stay:
  case Response::PressOn:
  case Response::StandOff:
  case Response::TurnBack:
    break;
  }
  return answer;
}

/// The points of the player's own forces last reported docked at _body.
[[nodiscard]] std::optional<std::int32_t> DockedPoints(const PlaceView& _view, BodyId _body)
{
  std::optional<std::int32_t> points;
  for (const ForceReading& reading : _view.OwnForces())
  {
    if (reading.report.body == _body && !reading.report.flight.has_value())
    {
      points = points.value_or(0) + reading.report.strengthPoints;
    }
  }
  return points;
}

} // namespace

std::array<AnswerComparison, RESPONSES_PER_SITUATION> CompareAnswers(const CompareInputs& _inputs)
{
  const std::array<Response, RESPONSES_PER_SITUATION> responses = ResponsesTo(_inputs.situation);
  std::array<AnswerComparison, RESPONSES_PER_SITUATION> answers{};
  for (std::size_t index = 0; index < responses.size(); ++index)
  {
    answers[index] = Compare(responses[index], _inputs);
  }
  return answers;
}

CompareInputs CompareInputsFor(const PlaceView& _view, const Situation& _situation, BodyId _governor, AcceptedOdds _limit)
{
  CompareInputs inputs;
  inputs.situation = _situation.about.kind;
  inputs.limit = _limit;
  inputs.buyOffPriceTenths = _situation.buyOffPriceTenths;
  inputs.reservePoints = DockedPoints(_view, _governor);
  if (IsAboutSettlement(_situation.about.kind))
  {
    inputs.guardPoints = DockedPoints(_view, BodyId{static_cast<std::uint16_t>(_situation.about.subject)});
  }
  if (const Track* track = _situation.contact.has_value() ? _view.Find(*_situation.contact) : nullptr; track != nullptr)
  {
    const TrackReport& report = track->Current().report;
    if (report.brightness != Brightness::Coasting)
    {
      inputs.enemyLowPoints = report.strengthLowPoints;
      inputs.enemyHighPoints = report.strengthHighPoints;
    }
  }
  return inputs;
}

} // namespace CommonLogic
