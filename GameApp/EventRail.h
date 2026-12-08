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

/// The rail's sections as it shows them: the four of RailSection, then the one "next news" card.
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
  std::wstring when; // "No deadline", "Decide by Fri 10:31", "18:02", "Due 22:45"
  std::wstring age;  // "Seen 4 min ago": every fact that came from somewhere else has one
  bool loss = false; // something is being lost now, such as output over a full store: drawn as a warning
  RailJump jump;
};

/// The rail's cards for _base in the order D92 gives them: decisions first, the nearest decide-by
/// first and those with none after, then a warning for each store that is full while it still fills
/// (D127: what passes its limit is lost); then news, the newest first; then what is in flight and what
/// is coming up, each the soonest first; and last the one card that says when the next news comes,
/// which is the soonest of everything in flight, coming up or building. A build of the queue is
/// coming up when it ends. At most _newsShown news cards are kept.
[[nodiscard]] std::vector<RailCard> RailCards(const BaseSnapshot& _base, std::size_t _newsShown = 3);

/// The Lab's queue as the rail's "coming up": each item, when it is researched, and a jump to the Lab
/// (ADR-031, ADR-042). Empty where no Lab stands.
[[nodiscard]] std::vector<RailItem> ResearchRailItems(const BaseSnapshot& _base);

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

  /// The height a strip needs at _ui's sizes: its heading row and one row of cards.
  [[nodiscard]] static float StripHeight(const NeuronClient::Ui& _ui) noexcept;

  /// The widest a column is: about a third of a landscape screen, and never wider than this.
  [[nodiscard]] static float ColumnWidth(const NeuronClient::Ui& _ui, float _screenWidthPixels) noexcept;

private:
  [[nodiscard]] float CardHeight(const NeuronClient::Ui& _ui, const RailCard& _card, float _widthPixels) const;
  /// Draws one card; _tagged puts its section's word on a line of its own, as a decision always has.
  bool DrawCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const RailCard& _card, std::size_t _index, bool _tagged);

  std::size_t m_first = 0; // the first card shown, when they do not all fit
};

} // namespace GameApp
