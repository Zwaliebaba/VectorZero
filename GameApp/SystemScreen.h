#pragma once

#include "BaseFeed.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "BodySheet.h"
#include "SendSheet.h"
#include "EventRail.h"
#include "Framing.h"
#include "MapScreen.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "SystemZoom.h"
#include "Ui.h"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace GameApp
{

/// What the system screen asks of the client after a frame.
struct SystemScreenResult
{
  bool briefing = false; // "Briefing": to the seat screens, where they are offered
  bool queued = false;   // an order was sent; what the screen read is out of date
  // A glide is under way: the next frame is due this many wall milliseconds on, whatever the sim time.
  std::optional<std::int64_t> redrawAfterWallMilliseconds;
  double redrawAfterSimSeconds = LONGEST_REDRAW_SECONDS; // how much sim time may pass before it must be drawn again
};

/// Where the system screen put things on its last frame, when the map was on screen.
struct SystemLayout
{
  bool landscape = false;
  NeuronClient::Rect topBar;
  NeuronClient::Rect map;
  NeuronClient::Rect rail;
  std::optional<NeuronClient::Rect> sheet; // the body sheet (D164)
};

/// The system screen (SA.8, D100, ADR-037): the system map of D59, confined in stage A to the home
/// group, and a planet screen (D85, D102) for each outpost the seat has heard of, with the event rail
/// (D92) across both. Tapping a body glides the map's camera onto it; at the end of the glide a body
/// with a base of the player's opens its planet screen, any other its body sheet over the map (D164).
/// "System", or a pinch out past the base's widest, glides back out (D165). It opens on the home base,
/// the first outpost the seat heard of (D91).
///
/// A card of the rail lands where it concerns: a site, the queue or an answer on its outpost's planet
/// screen, gliding there first when another is on screen, and a place on its body.
///
/// It reads what the seat was told, through SeatFeed, and orders through SeatOrders, and knows nothing
/// else (ADR-016, ADR-034). The zoom's clock is the wall clock the client hands it.
class SystemScreen
{
public:
  SystemScreenResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders,
                          std::int64_t _wallMilliseconds);

  /// Whether the planet screens and the map offer "Briefing", the way to the seat screens (ADR-035).
  void OfferBriefing(bool _offered) noexcept
  {
    m_offersBriefing = _offered;
  }

  /// The next frame glides onto _body, as a tap on its mark does: its planet screen if it has a base
  /// of the player's, its body sheet otherwise. Nothing happens while a glide is under way, or when the
  /// zoom is already on it.
  void ChooseBody(CommonLogic::BodyId _body) noexcept
  {
    m_asked = Ask{Ask::Kind::Body, {}, _body};
  }

  /// The next frame glides back out to the map, as "System" does on a planet screen and "Close" on a
  /// body sheet.
  void ZoomOut() noexcept
  {
    m_asked = Ask{Ask::Kind::Out, {}, {}};
  }

  /// The next frame does what a card of the rail asks, as a tap on the card does.
  void Jump(const RailJump& _jump) noexcept
  {
    m_asked = Ask{Ask::Kind::Jump, _jump, {}};
  }

  [[nodiscard]] const SystemZoom& Zoom() const noexcept
  {
    return m_zoom;
  }
  [[nodiscard]] const MapScreen& Map() const noexcept
  {
    return m_map;
  }
  [[nodiscard]] const SystemLayout& Layout() const noexcept
  {
    return m_layout;
  }
  /// The planet screen of the outpost on _body, once the seat has heard of it.
  [[nodiscard]] const BaseScreen* PlanetScreen(CommonLogic::BodyId _body) const noexcept;
  /// The bodies of the outposts the seat has heard of, the home first.
  [[nodiscard]] std::vector<CommonLogic::BodyId> Outposts() const;
  /// What the body sheet showed on the last frame, while it was open.
  [[nodiscard]] const std::optional<BodyFacts>& ShownFacts() const noexcept
  {
    return m_facts;
  }
  /// What the send sheet, opened from a body sheet, was opened on (D166).
  [[nodiscard]] const std::optional<SendRequest>& Sending() const noexcept
  {
    return m_send.Request();
  }

private:
  /// One outpost's planet screen and what it read this frame.
  struct Pane
  {
    CommonLogic::BodyId body;
    BaseFeed feed;
    BaseScreen screen;
    BaseSnapshot snapshot;
    BaseOrders orders;
  };

  /// A jump waiting for the glide that takes it to its outpost.
  struct PendingJump
  {
    RailJump jump;
    CommonLogic::BodyId body;
  };

  /// What was asked from outside between frames.
  struct Ask
  {
    enum class Kind : std::uint8_t
    {
      Body,
      Out,
      Jump
    };
    Kind kind = Kind::Body;
    RailJump jump;
    CommonLogic::BodyId body;
  };

  /// What one frame reads, for the steps that need it.
  struct Frame
  {
    const SeatFeed& feed;
    const CommonLogic::StarSystem& system;
    double seconds = 0.0;
    std::int64_t wallMilliseconds = 0;
  };

  [[nodiscard]] Pane* PaneFor(CommonLogic::BodyId _body) noexcept;
  void Glide(const Frame& _frame, CommonLogic::BodyId _body);
  void GlideOut(const Frame& _frame);
  /// Does what a card of the rail asks, shown over _owner's planet screen, or the map's.
  void Route(const Frame& _frame, const RailJump& _jump, std::optional<CommonLogic::BodyId> _owner);
  void ReadPanes(const SeatFeed& _feed, const SeatOrders& _orders, CommonLogic::SimDuration _startSinceMonday);
  /// What the rail shows over _owner's screen, or the map's when it is the home's: the owner's own
  /// items, every other outpost's under its name, and the raids'.
  [[nodiscard]] BaseSnapshot RailOver(const Pane* _owner, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday) const;
  /// The view the camera ends a glide onto _body with, and the group's own framing.
  [[nodiscard]] Framing BodyView(CommonLogic::BodyId _body, const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  [[nodiscard]] Framing GroupView(CommonLogic::GroupId _group, const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  [[nodiscard]] Framing MapViewNow(const CommonLogic::StarSystem& _system, double _timeSeconds) const;
  void ShowMap(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame, CommonLogic::SimDuration _startSinceMonday,
               SystemScreenResult& _result);
  void ShowTopBar(NeuronClient::Ui& _ui, const NeuronClient::Rect& _bar, const SeatFeed& _feed, CommonLogic::SimDuration _startSinceMonday,
                  SystemScreenResult& _result);

  std::deque<Pane> m_panes; // a deque, so that a pane's BaseFeed, which its orders point at, never moves
  // The seat's own items of the rail: the raids', and the opportunities' (ADR-033).
  std::vector<RailItem> m_raids;
  MapScreen m_map;
  EventRail m_rail; // the map's; each planet screen has its own
  BodySheet m_bodySheet;
  SendSheet m_send; // over the body sheet, opened by "Send a ship here" (D166)
  SystemZoom m_zoom;
  SystemLayout m_layout;
  std::optional<BodyFacts> m_facts;
  std::optional<CommonLogic::GroupId> m_homeGroup;
  std::optional<Framing> m_mapView;   // where the player left the map, to glide back out to
  std::optional<Framing> m_glideFrom; // where the glide under way began
  std::optional<PendingJump> m_pendingJump;
  std::optional<Ask> m_asked;
  bool m_offersBriefing = false;
  bool m_opened = false;
};

} // namespace GameApp
