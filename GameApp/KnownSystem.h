#pragma once

#include "PlaceView.h"
#include "SimTime.h"
#include "StarSystem.h"

#include <cstddef>

namespace GameApp
{

/// The system the client draws: the one the run's brief names, and from stage B the bodies raiders were
/// seen to fly from, which no brief names (D418, ADR-090). Each takes the id the run gives it, so a ship
/// sent there goes there. It is called a raid source until a survey says it is the raiders' base.
class KnownSystem
{
public:
  /// The system at _now, made again only when it changes. _view is what the seat was told, when it was
  /// told anything. The reference holds while this object does.
  [[nodiscard]] const CommonLogic::StarSystem& Of(CommonLogic::SystemKind _kind, const CommonLogic::PlaceView* _view,
                                                  CommonLogic::SimTime _now);

private:
  CommonLogic::SystemKind m_kind = CommonLogic::SystemKind::Arden;
  std::size_t m_sources = 0;  // the raid sources it holds
  std::size_t m_surveyed = 0; // and how many of them a survey has named
  CommonLogic::StarSystem m_system = CommonLogic::MakeSystem(CommonLogic::SystemKind::Arden);
};

} // namespace GameApp
