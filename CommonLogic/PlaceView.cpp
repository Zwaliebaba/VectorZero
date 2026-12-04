#include "pch.h"

#include "PlaceView.h"

#include "SaveArchive.h"

#include <algorithm>

namespace CommonLogic
{

namespace
{

// The least a track takes on disk: its contact and the count of its readings.
constexpr std::size_t TRACK_BYTES = 2 + 8;

// A sensor's cover: its body and its three reaches.
constexpr std::size_t COVER_BYTES = 2 + 3 * 8;

} // namespace

void PlaceView::Receive(const TrackReport& _report, SimTime _received)
{
  auto track = std::ranges::lower_bound(m_tracks, _report.contact, {}, &Track::contact);
  if (track == m_tracks.end() || track->contact != _report.contact)
  {
    track = m_tracks.insert(track, Track{_report.contact, {}});
  }

  std::vector<TrackReading>& readings = track->readings;
  const auto bySensor = [](const TrackReading& _reading) { return _reading.report.sensor; };
  auto reading = std::ranges::lower_bound(readings, _report.sensor, {}, bySensor);
  if (reading == readings.end() || reading->report.sensor != _report.sensor)
  {
    readings.insert(reading, TrackReading{_report, _received});
    return;
  }
  if (reading->report.lightLeft <= _report.lightLeft)
  {
    *reading = TrackReading{_report, _received};
  }
}

const Track* PlaceView::Find(ForceId _contact) const noexcept
{
  const auto track = std::ranges::lower_bound(m_tracks, _contact, {}, &Track::contact);
  return track != m_tracks.end() && track->contact == _contact ? &*track : nullptr;
}

TrackAssessment PlaceView::Assess(const Track& _track, SimTime _at, const StarSystem& _system) const
{
  return AssessTrack(_track.Current().report, _at, _system, m_cover);
}

void PlaceView::Serialize(NeuronCore::SaveArchive& _archive)
{
  std::uint64_t coverCount = m_cover.size();
  _archive.Count(coverCount, COVER_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_cover.assign(static_cast<std::size_t>(coverCount), SensorCover{});
  }
  for (SensorCover& sensor : m_cover)
  {
    _archive.Value(sensor.body.index);
    _archive.Value(sensor.reach.hardBurnMeters);
    _archive.Value(sensor.reach.lowBurnMeters);
    _archive.Value(sensor.reach.coastingMeters);
  }

  std::uint64_t trackCount = m_tracks.size();
  _archive.Count(trackCount, TRACK_BYTES);
  if (_archive.IsReading())
  {
    if (!_archive.IsGood())
    {
      return;
    }
    m_tracks.assign(static_cast<std::size_t>(trackCount), Track{});
  }
  for (Track& track : m_tracks)
  {
    track.Serialize(_archive);
  }

  // A view this code saved holds its tracks in the order of their contacts, each with at least one
  // reading, in the order of their sensors and each about that contact.
  if (_archive.IsReading() && _archive.IsGood())
  {
    const bool ordered =
      std::ranges::adjacent_find(m_tracks, [](const Track& _a, const Track& _b) { return _a.contact >= _b.contact; }) == m_tracks.end();
    const bool wellFormed = std::ranges::all_of(
      m_tracks,
      [](const Track& _track)
      {
        const auto& readings = _track.readings;
        const auto outOfOrder = [](const TrackReading& _a, const TrackReading& _b) { return _a.report.sensor >= _b.report.sensor; };
        return !readings.empty() && std::ranges::adjacent_find(readings, outOfOrder) == readings.end() &&
               std::ranges::all_of(readings, [&_track](const TrackReading& _reading) { return _reading.report.contact == _track.contact; });
      });
    if (!ordered || !wellFormed)
    {
      _archive.Fail();
    }
  }
}

} // namespace CommonLogic
