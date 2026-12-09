#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// Semantic categories of Operations. NextNews is retained as a presentation enum value for compatibility;
/// the panel shows its earliest due time once in a summary, never as a duplicate card.
enum class RailHeading : std::uint8_t
{
  NeedsYou,
  News,
  InFlight,
  ComingUp,
  NextNews,
  Hint // D182: a nudge with no clock, in a style of its own and outside the count of decisions
};

/// One card of the rail, in words, ready to draw. Every time on it is one the rules computed; the
/// rail adds none of its own.
struct RailCard
{
  RailHeading heading = RailHeading::News;
  std::wstring tag; // the word beside the shape: "Your choice", "News", "In flight", "Coming up", "Next news"
  std::wstring title;
  std::wstring detail;
  std::wstring when;                      // "No deadline", "Decide by Fri 10:31", "18:02", "Due 22:45"
  std::optional<CommonLogic::SimTime> at; // exact source moment, for ordering and deduplication
  std::optional<float> progress;          // active construction/research only; derived from the reported start and finish
  std::wstring age;                       // "Seen 4 min ago": every fact that came from somewhere else has one
  bool critical = false;                  // a reported, presently depleted store; distinct from forecast capacity cautions
  bool loss = false;                      // something is being lost now, such as output over a full store: drawn as a warning
  RailJump jump;
};

/// Operations from the received snapshot: attention by deadline, active operations, queued operations,
/// guidance and newest intelligence. Queue entries are shown once; there is no duplicate next-news
/// card. Exact repeated reports are coalesced, retaining distinct times and destinations.
[[nodiscard]] std::vector<RailCard> RailCards(const BaseSnapshot& _base, std::size_t _newsShown = 3);

/// The Lab's active and queued research, with its projected finish and navigation to the Lab
/// (ADR-031, ADR-042). Compatibility wrapper over the shared operation source.
[[nodiscard]] std::vector<RailItem> ResearchRailItems(const BaseSnapshot& _base);

/// The same construction, research and ship queues on the local view and on another outpost's rail.
/// Progress uses the received duration; report age travels with it. No independent job state is held.
[[nodiscard]] std::vector<RailItem> OperationRailItems(const BaseSnapshot& _base);

/// How the rail is laid out (D103): a column of cards on the right edge of a landscape tablet or
/// the desktop, a strip along the bottom of a phone or a portrait tablet.
enum class RailForm : std::uint8_t
{
  Column,
  Strip
};

/// The event rail (SA.6, D92, D103): the answer to "what needs me, and by when?", along the edge
/// of the view that is open. A card that is tapped hands back where it jumps to.
class EventRail
{
public:
  /// Draws the rail in _area and returns the jump of a card tapped in this frame.
  std::optional<RailJump> Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, RailForm _form);

  /// Observe new attention before layout, so revealing a decision has room on the same frame.
  void Prepare(const BaseSnapshot& _base);

  /// After an issued order, reveal its operation without changing or acknowledging gameplay state.
  void Reveal() noexcept
  {
    m_first = 0;
    m_collapsed = false;
  }

  /// Presentation state only: collapsing never removes or acknowledges a simulation event.
  [[nodiscard]] bool Collapsed() const noexcept
  {
    return m_collapsed;
  }
  [[nodiscard]] static float HeaderHeight(const NeuronClient::Ui& _ui) noexcept;
  /// Content-bounded height; the caller can leave the rest of the world unobscured.
  [[nodiscard]] float Height(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, RailForm _form, float _widthPixels,
                             float _availableHeightPixels) const;

  /// The height a strip needs at _ui's sizes: its heading row and one row of cards.
  [[nodiscard]] static float StripHeight(const NeuronClient::Ui& _ui) noexcept;

  /// The column takes at most a quarter of the screen and retains a physical width cap.
  [[nodiscard]] static float ColumnWidth(const NeuronClient::Ui& _ui, float _screenWidthPixels) noexcept;

private:
  [[nodiscard]] float CardHeight(const NeuronClient::Ui& _ui, const RailCard& _card, float _widthPixels) const;
  /// Draws one card; _tagged puts its section's word on a line of its own, as a decision always has.
  bool DrawCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const RailCard& _card, std::size_t _index, bool _tagged);

  // A transient presentation projection, rebuilt on every explicit Prepare call, never keyed by time.
  // Show consumes the prepared flag so standalone callers also receive a fresh snapshot projection.
  std::vector<RailCard> m_cards;
  bool m_prepared = false;
  bool m_collapsed = false;
  std::vector<std::uint64_t> m_attention; // identities last seen, so a new decision reveals itself once
  std::size_t m_first = 0;                // the first card shown, when they do not all fit
};

} // namespace GameApp
