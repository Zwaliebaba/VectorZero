#include "pch.h"

#include "GovernorRequest.h"

#include "SaveArchive.h"

namespace CommonLogic
{

void GovernorRequest::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(kind);
  _archive.Value(region.index);
  _archive.Value(seat.index);
  drafted.Serialize(_archive);
  heard.Serialize(_archive);
  _archive.Value(state);
  _archive.Value(answer);
  _archive.Value(contact.index);
  _archive.Value(raidPoints);
  raidArrives.Serialize(_archive);
  _archive.Value(module);
  _archive.Value(level);
  _archive.Value(good);
  _archive.Value(cleared);
  if (static_cast<std::uint8_t>(kind) >= REQUEST_KIND_COUNT || static_cast<std::uint8_t>(state) >= REQUEST_STATE_COUNT ||
      static_cast<std::uint8_t>(answer) >= REQUEST_ANSWER_COUNT || static_cast<std::uint8_t>(module) >= MODULE_KIND_COUNT ||
      static_cast<std::uint8_t>(good) > static_cast<std::uint8_t>(Resource::Propellant) || heard < drafted ||
      (state == RequestState::OnItsWay || state == RequestState::Open) != (answer == RequestAnswer::None))
  {
    _archive.Fail();
  }
}

void RequestReport::Serialize(NeuronCore::SaveArchive& _archive)
{
  _archive.Value(request);
  about.Serialize(_archive);
  _archive.Value(body.index);
  _archive.Value(plan.dial);
  _archive.Value(plan.project);
  _archive.Value(plan.projectLevel);
  _archive.Value(plan.keepDays);
  _archive.Value(plan.sendTo.index);
  if (about.state != RequestState::OnItsWay || !IsValidPlan(plan))
  {
    _archive.Fail();
  }
}

} // namespace CommonLogic
