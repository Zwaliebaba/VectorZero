#pragma once

#include "MapMarks.h"
#include "PlaceView.h"
#include "SeatBrief.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

enum class TransmissionPhase : std::uint8_t
{
  InTransit,
  AwaitingConfirmation
};

/// A sent command read exclusively from the seat's persisted record (ADR-025).
struct MapTransmission
{
  std::uint32_t record = 0;
  std::uint64_t order = 0;
  std::wstring title;
  std::wstring recipient;
  CommonLogic::SimTime sent;
  CommonLogic::SimTime arrival;
  CommonLogic::SimTime confirmation;
  std::optional<CommonLogic::OrderPath> path;
  CommonLogic::Vec2 positionMeters;
  double progress = 0.0;
  TransmissionPhase phase = TransmissionPhase::InTransit;
  bool estimated = false;
};

/// A journey from the last received force plan, not an omniscient position feed.
struct MapJourney
{
  CommonLogic::ForceId force;
  std::wstring name;
  std::wstring destination;
  CommonLogic::Flight flight;
  FlightEnds ends;
  CommonLogic::Vec2 positionMeters;
  CommonLogic::Vec2 reportedMeters;
  CommonLogic::SimTime asOf;
  double progress = 0.0;
  bool estimated = false;
};

[[nodiscard]] std::vector<MapTransmission> ReadMapTransmissions(const CommonLogic::PlaceView& _view, const CommonLogic::SeatBrief& _brief,
                                                                CommonLogic::SimTime _now);
[[nodiscard]] std::vector<MapJourney> ReadMapJourneys(const CommonLogic::PlaceView& _view, const CommonLogic::SeatBrief& _brief,
                                                      const CommonLogic::StarSystem& _system, CommonLogic::SimTime _now);

} // namespace GameApp
