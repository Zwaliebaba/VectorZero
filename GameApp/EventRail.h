#pragma once

#include "BaseModel.h"
#include "Ui.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace GameApp
{

/// The rail's sections as it shows them: those of RailSection, then the one "next news" card. The
/// Operations panel (ADR-047) groups them under its own words: what needs the player is "Requires
/// attention", the stream's offers "Offers" (D265), what is in flight "Active", what is coming up
/// "Upcoming", and news "Log".
enum class RailHeading : std::uint8_t
{
  NeedsYou,
  News,
  InFlight,
  ComingUp,
  NextNews,
  Hint, // D182: a nudge with no clock, in a style of its own and outside the count of decisions
  Offer // D265: an open offer, under what needs the player and outside its count
};

/// The group of the Operations panel a heading is shown under, in the order the panel shows them.
enum class OperationsGroup : std::uint8_t
{
  Attention, // decisions, and stores losing what they make
  Offers,    // the stream's open offers, uncounted (D265)
  Guidance,  // hints (D182)
  Active,    // in flight, and the one line that stands for the build queue
  Upcoming,  // coming up
  Log,       // news, the newest first
  Next       // the next news, drawn as the panel's last line
};

[[nodiscard]] OperationsGroup GroupOf(RailHeading _heading) noexcept;

/// "REQUIRES ATTENTION", "ACTIVE", "UPCOMING", "LOG": a group's heading on the panel.
[[nodiscard]] std::wstring_view GroupName(OperationsGroup _group) noexcept;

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
  std::wstring lead; // a block of its own above the title, muted (C-11); not part of the card's key

  /// The same card from one frame to the next, for its mark as new (ADR-047): its kind, words and time.
  [[nodiscard]] std::uint64_t Key() const noexcept;
};

/// The rail's cards for _base, grouped as the Operations panel shows them (ADR-047): decisions first, the
/// nearest decide-by first and those with none after, then a warning for each store that is full while
/// it still fills (D127: what passes its limit is lost); then hints; then what is in flight, the soonest
/// first, and one card for the build queue and the Lab's while either holds a job, which jumps to the
/// queue's panel, the one place that lists them (D180); then what is coming up, the soonest first; then
/// news, the newest first; and last the one card that says when the next news comes, which is the
/// soonest of everything in flight, coming up, building or being researched. At most _newsShown news
/// cards are kept, and a card that says the same as one before it is dropped.
[[nodiscard]] std::vector<RailCard> RailCards(const BaseSnapshot& _base, std::size_t _newsShown = 3);

/// How many of _cards require attention (D208): what the panel's header and the phone's strip both count,
/// so a store losing its output is counted beside the decisions and a hint is not (D182).
[[nodiscard]] std::size_t AttentionCount(std::span<const RailCard> _cards) noexcept;

/// "ALL CLEAR", "1 NEEDS YOU", "3 NEED YOU".
[[nodiscard]] std::wstring AttentionText(std::size_t _attention);

/// How many open offers the cards hold (D265), and the line that says so under "All clear": "1 offer is
/// open.", "2 offers are open.".
[[nodiscard]] std::size_t OfferCount(std::span<const RailCard> _cards) noexcept;
[[nodiscard]] std::wstring OffersOpenText(std::size_t _offers);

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

  /// The strip's height for the cards Prepare last read, on a screen _widthPixels wide: StripHeight,
  /// or taller while a card carries a lead (C-11), so that the lead and its card are drawn whole. The
  /// view the strip stands over gives up that height until the lead retires.
  [[nodiscard]] float StripHeight(const NeuronClient::Ui& _ui, float _widthPixels) const;

  /// The widest a column is: about a third of a landscape screen, and never wider than this.
  [[nodiscard]] static float ColumnWidth(const NeuronClient::Ui& _ui, float _screenWidthPixels) noexcept;

  /// The column's width or the strip's height as the panel stands: collapsed, only its heading.
  [[nodiscard]] float Width(const NeuronClient::Ui& _ui, float _screenWidthPixels) const noexcept;
  [[nodiscard]] float Height(const NeuronClient::Ui& _ui, float _widthPixels) const;

  /// Whether the panel is folded to its heading (ADR-047). It opens by itself when something new
  /// requires the player's attention, so folding it never hides a decision that comes after.
  [[nodiscard]] bool Collapsed() const noexcept
  {
    return m_collapsed;
  }
  void SetCollapsed(bool _collapsed) noexcept
  {
    m_collapsed = _collapsed;
  }

  /// Reads _base before the frame is laid out: the panel opens if more now requires attention than when
  /// it was last read. Show reads it too; call this first where the layout depends on Width or Height.
  void Prepare(const BaseSnapshot& _base);

  /// The wall clock, in seconds, while the screen is awake: a card first seen less than
  /// MOTION_NEW_ITEM_SECONDS ago is marked new. Without it no card is marked, and none is remembered as seen.
  void SetClock(std::optional<double> _seconds) noexcept
  {
    m_clock = _seconds;
  }

  /// Whether the card with _key is marked new on the last frame drawn.
  [[nodiscard]] bool MarkedNew(std::uint64_t _key) const noexcept;

  /// Whether a card was marked new on the last frame drawn: worth a redraw at the pulse's cadence.
  [[nodiscard]] bool Marking() const noexcept
  {
    return m_marking;
  }

private:
  [[nodiscard]] float CardHeight(const NeuronClient::Ui& _ui, const RailCard& _card, float _widthPixels) const;
  /// Draws one card; _tagged puts its section's word on a line of its own, as a decision always has.
  bool DrawCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const RailCard& _card, std::size_t _index, bool _tagged);

  /// The folded panel: in a column, a narrow strip of each group's count; in a strip, the heading alone.
  bool ShowCollapsed(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const std::vector<RailCard>& _cards, RailForm _form);

  std::size_t m_first = 0; // the first card shown, when they do not all fit
  bool m_collapsed = false;
  std::optional<std::size_t> m_attention; // how much required attention when last read
  std::optional<double> m_clock;          // the wall clock while awake
  std::optional<RailCard> m_leadCard;     // the card that carries a lead, as Prepare last read the cards (C-11)
  // When each card shown was first seen, by its key. A vector rather than a map: a page of cards is a
  // handful, and MSVC's hashed and ordered maps do not move without throwing, which a screen must.
  std::vector<std::pair<std::uint64_t, double>> m_seenAt;
  bool m_marking = false; // a card is marked new on the last frame
};

} // namespace GameApp
