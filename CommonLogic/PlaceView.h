#pragma once

#include "Ids.h"
#include "Message.h"
#include "Sensing.h"
#include "SimTime.h"
#include "Track.h"

#include <span>
#include <utility>
#include <vector>

namespace NeuronCore
{
class SaveArchive;
}

namespace CommonLogic
{

/// What one place knows: a region's, or a seat's (MvpPlan 3.5). It changes only when a message
/// reaches the place, so it holds what has reached it and nothing more. Its tracks are kept in the
/// order of their contacts, so that two views that heard the same things are the same bytes.
class PlaceView
{
public:
  /// The sensors of the place's empire, against which its tracks are assessed.
  void SetCover(std::vector<SensorCover> _cover)
  {
    m_cover = std::move(_cover);
  }
  [[nodiscard]] std::span<const SensorCover> Cover() const noexcept
  {
    return m_cover;
  }

  /// A report that reached the place at _received. It replaces what the same sensor said of the
  /// same contact before, unless that was seen later: two reports can arrive out of the order in
  /// which they were seen, when they came by different paths.
  void Receive(const TrackReport& _report, SimTime _received);

  [[nodiscard]] std::span<const Track> Tracks() const noexcept
  {
    return m_tracks;
  }

  /// The track of _contact, or nothing when no report of it has reached the place.
  [[nodiscard]] const Track* Find(ForceId _contact) const noexcept;

  /// Where _track puts its contact at _at, by the one rule, against the place's cover.
  [[nodiscard]] TrackAssessment Assess(const Track& _track, SimTime _at, const StarSystem& _system) const;

  void Serialize(NeuronCore::SaveArchive& _archive);

private:
  std::vector<Track> m_tracks;
  std::vector<SensorCover> m_cover;
};

} // namespace CommonLogic
