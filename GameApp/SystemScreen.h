#pragma once

#include "BaseFeed.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "BodyCard.h"
#include "Cues.h"
#include "SendSheet.h"
#include "StrikeSheet.h"
#include "ChronicleSheet.h"
#include "DiscoverySheet.h"
#include "EventRail.h"
#include "Framing.h"
#include "SystemView.h"
#include "SeatFeed.h"
#include "SettingsPage.h"
#include "SimTime.h"
#include "StarSystem.h"
#include "StrikeReport.h"
#include "SystemZoom.h"
#include "TopBar.h"
#include "Ui.h"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace GameApp
{

/// While the star is on the map, its surface boils at four frames a second, for a minute after the
/// player last did anything; then it stands still and the map idles again (D189, ADR-043).
inline constexpr std::int64_t STAR_FRAME_MILLISECONDS = 250;
inline constexpr std::int64_t STAR_AWAKE_MILLISECONDS = 60'000;

/// What the system screen asks of the client after a frame.
struct SystemScreenResult
{
  bool queued = false; // an order was sent; what the screen read is out of date
  // A glide is under way, or the map eases: the next frame is due this many milliseconds on, whatever the sim time.
  std::optional<std::int64_t> redrawAfterWallMilliseconds;
  double redrawAfterSimSeconds = LONGEST_REDRAW_SECONDS; // how much sim time may pass before it must be drawn again
  bool settingsKeep = false;                             // the settings stand after a change: CurrentSettings() is to be written
  bool settingsChanged = false; // a setting moved on the Settings page: CurrentSettings() holds it, to be heard and kept
  bool quit = false;            // Quit game chosen in the gear's menu (D439): the game is to close, as its window closed closes it
};

/// Where the system screen put things on its last frame.
struct SystemLayout
{
  bool landscape = false;
  NeuronClient::Rect topBar;
  // The rest is the map's, while it is on screen.
  NeuronClient::Rect map;
  NeuronClient::Rect rail;
  NeuronClient::Rect footer;
  NeuronClient::Rect title;
  NeuronClient::Rect readout;  // the scale bar, at the map's foot (Game/System-Map.md 2.19, M48)
  NeuronClient::Rect controls; // +, −, Recenter and Level
  bool controlsRow = false;    // they stand in a row, on a map too short for a column, with the scale bar over them (M47)
  NeuronClient::Rect legend;
  NeuronClient::Rect light;                   // the light layer's button, beside Legend (M56)
  std::optional<NeuronClient::Rect> card;     // the body card (D177)
  bool cardSheet = false;                     // the card is a sheet up from the foot, and the title, Legend and Light stand aside (D229)
  std::optional<NeuronClient::Rect> sheet;    // the send sheet, opened from the card (D166)
  std::optional<NeuronClient::Rect> settings; // the Settings page, opened from the top bar's gear (D332, D439)
};

/// The system screen (SA.8, D100, ADR-037, ADR-040): the system map, which is the 3D system view of
/// D200 (ADR-045), and a planet screen (D85, D102) for each outpost the seat has heard of, under one
/// top bar whose two tabs, "Outpost" and "System map", switch between them, as the keys 1 and 2 do
/// (D175). The map opens on the inner system; a far place is inspected but not acted on in stage A
/// (D176). Tapping a body selects it and shows its card; "View base" glides the camera onto
/// the base and opens its planet screen, as a second tap on the selected base does (D177). A pinch out
/// past the base's widest glides back out (D165). It opens on the home base, the first outpost the seat
/// heard of, while the empire is one bound group, and on the map at band N once a far colony is held
/// (D91, D249, ADR-067).
///
/// A card of the rail lands where it concerns: a site, the queue or an answer on its outpost's planet
/// screen, gliding there first when another is on screen, and a place on its body.
///
/// It reads what the seat was told, through SeatFeed, and orders through SeatOrders, and knows nothing
/// else (ADR-016, ADR-034). Its clock, for the glides, the map's ease and the star, is the monotonic
/// clock the client hands it, WallClock::MonotonicNow (Game/System-Map.md 2.19, M33); the parameters keep
/// their older name, "wall", until the handoff's rework (PR 4 of 2.19).
class SystemScreen
{
public:
  SystemScreenResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const SeatFeed& _feed, const SeatOrders& _orders,
                          std::int64_t _wallMilliseconds);

  /// Forgets what the seat was told in the run before: every outpost's pane, with its feed, and the
  /// seat's items. A new run's reports start again at sim time 0, which a feed holding the old run's
  /// later reports would refuse as older; the next Show reads the new run's view afresh and opens on
  /// its home outpost.
  void ForgetRun() noexcept;

  /// The next frame selects _body on the map and shows its card, as a tap on its mark does (D177),
  /// going out to the map first from a planet screen. The card's "View base" glides onto a base.
  void ChooseBody(CommonLogic::BodyId _body) noexcept
  {
    m_asked = Ask{Ask::Kind::Body, {}, _body};
  }

  /// Selects _mark on the map and moves nothing, as a chip of a card does (Game/System-Map.md 2.19, M18).
  void ChooseMark(const MapMark& _mark) noexcept
  {
    m_map.SelectMark(_mark);
  }

  /// The next frame glides back out to the map, as the "System map" tab does.
  void ZoomOut() noexcept
  {
    m_asked = Ask{Ask::Kind::Out, {}, {}};
  }

  /// The tab the top bar shows as open: the outpost's while a planet screen is on or being glided
  /// onto, the map's otherwise.
  [[nodiscard]] SystemTab Tab() const noexcept;
  [[nodiscard]] const TopBar& Bar() const noexcept
  {
    return m_bar;
  }

  /// The settings the Settings page shows and edits: the client's, as read at the launch.
  void SetSettings(const Settings& _settings) noexcept
  {
    m_settings = _settings;
  }
  [[nodiscard]] const Settings& CurrentSettings() const noexcept
  {
    return m_settings;
  }
  [[nodiscard]] bool SettingsOpen() const noexcept
  {
    return m_settingsPage.IsOpen();
  }

  /// The cards the last frame read that the report and alert cues hear (D329): what the seat was told, as it is shown.
  [[nodiscard]] const std::vector<CueCard>& CueCards() const noexcept
  {
    return m_cueCards;
  }
  /// What the outpost's screen on show let the player hear on the last frame (D329); nothing on the map.
  [[nodiscard]] const std::optional<BaseHearing>& BaseHearingNow() const noexcept
  {
    return m_baseHearing;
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
  [[nodiscard]] const SystemView& Map() const noexcept
  {
    return m_map;
  }
  [[nodiscard]] const SystemLayout& Layout() const noexcept
  {
    return m_layout;
  }
  /// The baked table of the station's parts (ADR-072), handed to every planet screen, which draws its base as a station
  /// (D296, D308).
  void SetStation(const NeuronClient::ModelTable* _table) noexcept
  {
    m_station = _table;
  }

  /// The planet screen of the outpost on _body, once the seat has heard of it.
  [[nodiscard]] const BaseScreen* PlanetScreen(CommonLogic::BodyId _body) const noexcept;
  /// Where a hint's Place jump landed, while it holds (C-01, D280): a base's planet screen it glided to,
  /// until the player leaves it, and a body it selected on the map, while it stays selected.
  [[nodiscard]] std::optional<CommonLogic::BodyId> HintPlanet() const noexcept
  {
    return m_hintPlanet;
  }
  [[nodiscard]] std::optional<CommonLogic::BodyId> HintBody() const noexcept
  {
    return m_hintBody;
  }
  /// The bodies of the outposts the seat has heard of, the home first.
  [[nodiscard]] std::vector<CommonLogic::BodyId> Outposts() const;
  /// What the body card showed on the last frame, while a body was selected on the map (D177).
  [[nodiscard]] const std::optional<BodyCard>& ShownCard() const noexcept
  {
    return m_card;
  }
  /// What the send sheet, opened from a body card, was opened on (D166).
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
  /// The map's part of _area, the content under the top bar, as ShowMap lays it out.
  [[nodiscard]] NeuronClient::Rect MapAreaIn(const NeuronClient::Ui& _ui, const NeuronClient::Rect& _area) const;
  void ShowMap(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame, CommonLogic::SimDuration _startSinceMonday,
               SystemScreenResult& _result);
  /// The large title at the map's upper left: where the map is, the system's name, and what it is.
  void ShowTitle(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame);
  /// The cluster at the map's upper right (Game/System-Map.md 2.19, M47): zoom in, zoom out and Recenter on one
  /// panel, and Level below Recenter while the view is turned or tilted (M24).
  void ShowControls(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _row);
  /// The body card at the map's lower left (D177); a far place's has no actions in stage A (D176).
  void ShowCard(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame, const BodyCard& _card);
  /// The card's sky look over _row (C-63): "Point the Array here", or that it holds no look.
  /// Beside "Plan a strike": opens the report of the last one (D420).
  void ShowLastStrike(NeuronClient::Ui& _ui, const NeuronClient::Rect& _row, const BodyCard& _card);
  /// Under the card's actions: what the missing radio left at the body (D423).
  void ShowLook(NeuronClient::Ui& _ui, const NeuronClient::Rect& _row, const BodyCard& _card);
  void ShowSkyLook(NeuronClient::Ui& _ui, const NeuronClient::Rect& _row, const BodyCard& _card);
  /// The line along the foot of either tab: what a touch does there, and the tabs' keys, which a tap
  /// switches to as the tabs do. Returns the tab tapped.
  std::optional<SystemTab> ShowFooter(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, bool _outpost, bool _ground);
  /// The send sheet over the map, opened from the card on _body (D166).
  /// Opens what the card's button asks for: the send sheet, or on the raiders' base the strike sheet.
  void OpenOrders(const BodyCard& _card);
  /// Whether the send or the strike sheet is open over the map.
  [[nodiscard]] bool HasOrderSheet() const noexcept
  {
    return m_send.Request().has_value() || m_strike.Target().has_value() || m_strikeReport.Order().has_value() ||
           m_discovery.Body().has_value() || m_chronicle.IsOpen();
  }
  void ShowStrikeReport(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame,
                        CommonLogic::SimDuration _startSinceMonday);
  void ShowDiscovery(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame,
                     CommonLogic::SimDuration _startSinceMonday, SystemScreenResult& _result);
  void ShowChronicle(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame,
                     CommonLogic::SimDuration _startSinceMonday);
  void ShowStrike(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame, CommonLogic::SimDuration _startSinceMonday,
                  SystemScreenResult& _result);
  void ShowSend(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const Frame& _frame, CommonLogic::SimDuration _startSinceMonday,
                SystemScreenResult& _result);
  [[nodiscard]] float CardHeight(const NeuronClient::Ui& _ui, const BodyCard& _card, float _width) const;
  /// The map's tags and edge pointers as targets of the keys (M52).
  void ShowKeyTargets(NeuronClient::Ui& _ui, SystemScreenResult& _result);
  /// The scale readout in _area: the distance, the bar true at the middle, the light time (M48).
  void ShowReadout(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const ScaleReadout& _readout);
  /// A cluster's members as 9 mm chips along _row, or, where they do not all fit, one button that
  /// opens them in a popover (M18). A chip selects its member and moves nothing.
  void ShowMembers(NeuronClient::Ui& _ui, const NeuronClient::Rect& _row, const BodyCard& _card);

  HandoffLegs m_legs;                                  // where this frame's glide is, by leg (C-20)
  std::deque<Pane> m_foundings;                        // a body a settler founds on, where no outpost stands yet (C-20)
  std::vector<CommonLogic::BodyId> m_climbed;          // the outposts whose screen this launch has drawn: their light climbs once (C-20)
  std::deque<Pane> m_panes;                            // a deque, so that a pane's BaseFeed, which its orders point at, never moves
  const NeuronClient::ModelTable* m_station = nullptr; // the station's parts, handed to every planet screen
  // The seat's own items of the rail: the raids', and the opportunities' (ADR-033).
  std::vector<RailItem> m_raids;
  SystemView m_map;
  EventRail m_rail; // the map's; each planet screen has its own
  TopBar m_bar;
  SettingsPage m_settingsPage;
  Settings m_settings;
  std::vector<CueCard> m_cueCards;
  std::optional<BaseHearing> m_baseHearing;
  ChronicleSheet m_chronicle;           // over the map, opened by the Log's card (D426)
  std::optional<Absence> m_readAbsence; // the absence whose entries the player has opened
  DiscoverySheet m_discovery;           // over the map, opened by the story's news or a body's card (D423)
  StrikeReportSheet m_strikeReport;     // over the map, opened by a strike's news or its body's card (D420)
  StrikeSheet m_strike;                 // over the map, opened by the raiders' base's "Plan a strike" (D419)
  SendSheet m_send;                     // over the map, opened by the card's "Send a ship here" (D166)
  SystemZoom m_zoom;
  SystemLayout m_layout;
  std::optional<BodyCard> m_card;
  std::optional<CommonLogic::BodyId> m_lastOutpost; // the planet screen the "Outpost" tab goes back to
  std::optional<SystemTab> m_footerTab;             // a tab chosen in the footer on this frame
  std::optional<std::int64_t> m_noticeAt;
  std::vector<std::uint64_t> m_refusals;
  bool m_readOrders = false;
  bool m_reported = false;
  bool m_stroke = false;
  std::optional<std::uint64_t> m_queuedOrder;
  std::optional<std::uint64_t> m_submitted;
  bool m_refused = false;
  std::optional<CommonLogic::BodyId> m_storeBody;
  bool m_stripCollapsed = false;
  bool m_railOpen = false;                         // in portrait, the rail's sheet is open over the map
  bool m_railCollapsed = false;                    // in landscape, the Operations panel is folded, on every tab (ADR-047)
  bool m_viewBase = false;                         // the card's "View base" was pressed on this frame
  std::optional<RailJump> m_cardJump;              // the card's "Answer" was pressed on this frame
  std::optional<CommonLogic::BodyId> m_hintPlanet; // the planet screen a hint's Place jump glided to (C-01)
  std::optional<CommonLogic::BodyId> m_hintBody;   // the body a hint's Place jump selected on the map (C-01)
  std::optional<MapMark> m_chosenMember;           // a chip of the card was pressed on this frame
  std::optional<CommonLogic::GroupId> m_homeGroup;
  std::optional<MapPose> m_mapPose; // where the player left the map, exactly (Game/System-Map.md 2.19, M27, M29)
  std::optional<PendingJump> m_pendingJump;
  std::optional<Ask> m_asked;
  bool m_opened = false;
  std::optional<std::int64_t> m_starAwakeUntil; // the wall clock until which the star animates (ADR-043)
};

} // namespace GameApp
