#pragma once

#include "BaseModel.h"
#include "Chronicle.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "Ui.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// An entry of the chronicle in the client's words (D426): the engine keeps only what happened.
struct ChronicleText
{
  std::wstring title; // "Mine 3 finished", "Veil surveyed"
  std::wstring place; // where, when the title does not say
};

[[nodiscard]] ChronicleText ChronicleTextOf(const CommonLogic::ChronicleEntry& _entry, const CommonLogic::StarSystem& _system);

/// What the seat's chronicle holds, in the order heard, but for what happened at a place that is not on its
/// map yet, as a raid's source is not before the raiders' week (D418). Empty where it keeps none.
[[nodiscard]] std::vector<CommonLogic::ChronicleEntry> ShownEntries(const SeatFeed& _feed);

/// Whether _entry's word came while the player was last away; never in a run's first visit.
[[nodiscard]] bool HeardWhileAway(const CommonLogic::ChronicleEntry& _entry, const SeatFeed& _feed) noexcept;

/// The Log's one way into the chronicle: what came while the player was away, as a headline until _read, and
/// otherwise the chronicle itself. Nothing where the seat keeps none, or it holds nothing yet.
void AppendChronicleCard(std::vector<RailItem>& _items, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday, bool _read);

/// What the sheet asks for in one frame.
struct ChronicleSheetResult
{
  std::optional<CommonLogic::ChronicleEntry> show; // what this tells of, and the sheet closes
  bool close = false;
};

/// The chronicle over the map (D426): everything the seat has heard happen, by the day its word came, the
/// newest first. What came while the player was away is marked.
class ChronicleSheet
{
public:
  void Open()
  {
    m_open = true;
    m_pages.clear();
  }
  void Close() noexcept
  {
    m_open = false;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_open;
  }

  [[nodiscard]] ChronicleSheetResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed,
                                          CommonLogic::SimDuration _startSinceMonday);

private:
  bool m_open = false;
  // Where each page turned to begins, as how many entries are at or under its first. The newest page has none, and so
  // follows what comes; the others stay where they were read.
  std::vector<std::size_t> m_pages;
};

} // namespace GameApp
