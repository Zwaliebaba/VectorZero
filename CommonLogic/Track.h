#pragma once

#include "Catalogue.h"
#include "Ids.h"
#include "Message.h"
#include "Sensing.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Vec2.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// The four states of a track (D49, MvpPlan 3.5). The values are saved.
enum class TrackState : std::uint8_t
{
  Held = 0,    // in a sensor's view: its position and course
  OnRails = 1, // dark, on a line inside the low-burn reach of a sensor, which would see it burn
  Bounded = 2, // dark where only a hard burn would be seen: somewhere in a growing circle
  Lost = 3     // outside all cover: when and where it was last seen, and no geometry
};

/// What a place has heard from one sensor about one contact, and when it heard it.
struct TrackReading
{
  TrackReport report;
  SimTime received;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// What a place knows of one contact: the last report of each sensor that has seen it, changed
/// only by the messages that reach the place (MvpPlan 3.5).
struct Track
{
  ForceId contact;
  std::vector<TrackReading> readings; // one for each sensor, in the order of their ids

  /// The reading the track goes by. Of the sensors that still see the contact, the one whose light
  /// left it last; when none does, whichever saw it last. A track always has a reading.
  [[nodiscard]] const TrackReading& Current() const;

  void Serialize(NeuronCore::SaveArchive& _archive);
};

/// Where a track puts its contact at a moment, by the one rule of MvpPlan 3.5.
struct TrackAssessment
{
  TrackState state = TrackState::Lost;

  /// Held: where its course has taken it. On rails: where its line has. Bounded: the centre of its
  /// circle. Lost: where it was last seen.
  Vec2 positionMeters;

  /// On rails, half the width of the corridor round the line; bounded, the radius; otherwise zero.
  double uncertaintyMeters = 0.0;

  /// When the light it was last seen by left it. For a lost contact, "lost since".
  SimTime lastSeen;

  /// A held contact that has turned round: where and when it comes to rest, as its braking shows.
  std::optional<Vec2> stopMeters;
  std::optional<SimTime> stopTime;
};

/// The state of a contact last reported by _report, at _at, against the _cover of its empire's
/// sensors. A contact in view is held. A dark one is followed along its line from where it was last
/// seen, and its state is set by where the line has taken it: inside the low-burn reach of a sensor
/// it is on rails, in a corridor that widens with its age by the most it could have gained in the
/// sweep in which its drive cut; inside only the hard-burn reach of one it is bounded, by half the
/// low-burn ceiling times its age squared; outside all cover it is lost.
[[nodiscard]] TrackAssessment AssessTrack(const TrackReport& _report, SimTime _at, const StarSystem& _system,
                                          std::span<const SensorCover> _cover);

/// The earliest a contact last reported by _report can arrive at _settlement and stop there, at a
/// warship's thrust, from where it was seen: √(2d / g) for a contact of unknown speed, which is the
/// least time over every speed it could have, and 2·√(d / g) for one seen at rest (MvpPlan 3.5).
[[nodiscard]] SimTime EarliestArrival(const TrackReport& _report, const StarSystem& _system, BodyId _settlement);

/// The hour a player is told it could be there from (D428): EarliestArrival, or sooner where _settlement comes to
/// meet it, reckoned to where _settlement will then be. Over a day's flight that is close to an hour. The governors'
/// act-by and the raids they foresee keep to EarliestArrival.
[[nodiscard]] SimTime EarliestLanding(const TrackReport& _report, const StarSystem& _system, BodyId _settlement);

/// Whether the contact last reported by _report was moving away from _settlement when it was seen.
[[nodiscard]] bool MovingAway(const TrackReport& _report, const StarSystem& _system, BodyId _settlement);

/// Whether a burning contact's line of flight leads into _settlement's group: it passes within
/// COURSE_TOLERANCE_KILOMETERS of where the group's centre will be at some moment from _now, ahead
/// of the contact, or of where _settlement will be when it is on an orbit round that centre, as a
/// real moon millions of km out is (D195). Until it brakes, a contact's course is known only this
/// far (section 13).
[[nodiscard]] bool CourseLeadsInto(const TrackReport& _report, const StarSystem& _system, BodyId _settlement, SimTime _now);

/// Whether the contact last reported by _report was at _settlement when it was seen: docked there,
/// in the last seconds of its arrival, or in the first of its departure.
[[nodiscard]] bool IsAt(const TrackReport& _report, const StarSystem& _system, BodyId _settlement);

/// The contact last reported by _report as it would be reported at _now, by what its track allows:
/// held, its burn carried on, or its rest once its braking ends; out of view, on its line and as
/// near _settlement as its corridor or circle allows. The reach of situation 1 is measured from
/// here, so that a steady burn, which is reported once, is not measured from where it began.
[[nodiscard]] TrackReport ReportAt(const TrackReport& _report, SimTime _now, const StarSystem& _system, BodyId _settlement,
                                   std::span<const SensorCover> _cover);

/// Whether the contact of _track threatens _settlement at _now, by the rule of situation 1 (the
/// owner's answer of 5 December 2026): it is not at the settlement already, docked or leaving, it
/// is not moving away and is not lost, and either it could arrive within INBOUND_REACH_HOURS or it
/// is burning on a course that leads into the settlement's group. A bounded contact is taken where
/// its last seen line has carried it, not at the nearest point of its circle (C-08). One no sensor has
/// seen for INBOUND_UNSEEN_DAYS threatens nothing (D444).
[[nodiscard]] bool IsInbound(const Track& _track, SimTime _now, const StarSystem& _system, BodyId _settlement,
                             std::span<const SensorCover> _cover);

/// Why the contact of _track does not threaten _settlement at _now, by IsInbound's rule, or none while
/// it does (A-15): Lost out of all cover, or unseen too long; Arrived when it is at the settlement; TurnedAway when it is
/// moving away, or could no longer arrive within reach and is not burning on a course into the group,
/// as seen in view. A dark contact that no longer threatens by its last seen line is Lost.
[[nodiscard]] std::optional<SituationEnd> NotInboundBecause(const Track& _track, SimTime _now, const StarSystem& _system,
                                                            BodyId _settlement, std::span<const SensorCover> _cover);

} // namespace CommonLogic
