#pragma once

#include "AnswerSheet.h"
#include "BaseModel.h"
#include "BaseStation.h"
#include "BoardSheet.h"
#include "GroundSheet.h"
#include "EventRail.h"
#include "GuardSheet.h"
#include "OfferSheet.h"
#include "PlanSheet.h"
#include "SupplySheet.h"
#include "RequestSheet.h"
#include "SendSheet.h"
#include "ShieldGlow.h"
#include "SiteSheet.h"
#include "StationTags.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace GameApp
{

/// The gesture that took the base view out to the system map, for the map to swallow the rest of
/// (Game/System-Map.md 2.19, M31).
enum class OutGesture : std::uint8_t
{
  Pinch,
  Wheel
};

struct OutToSystem
{
  OutGesture gesture = OutGesture::Pinch;
  std::int64_t atMilliseconds = 0; // Wheel: when the notch that went out turned, on MonotonicMilliseconds; 0 when not known
};

/// What the base view asks of the client after a frame.
struct BaseScreenResult
{
  bool refused = false;
  bool queued = false;               // a build was queued, an answer or a ship sent, or an offer answered; the snapshot is out of date
  bool sheetOpen = false;            // the site, answer, offer or send sheet is on screen
  std::optional<OutToSystem> system; // a pinch or the wheel out past the base's widest: out to the system map (D165)
  std::optional<RailJump> jump;      // a card of the rail, for the system screen to route (SA.8); see RouteJumps
  bool pulsing = false;              // LIVE or a job's head pulses on screen (D201): worth a redraw at the star's cadence
  // The station holds a turn, eases back or settles (Design/Game/Station.md section 3): the next frame is due this many
  // milliseconds on, on the clock SetClock gives. Nothing once it rests.
  std::optional<std::int64_t> redrawAfterMilliseconds;
};

/// Where the base view put things on its last frame, for tests and for whoever must point at them.
struct BaseLayout
{
  bool landscape = false;
  NeuronClient::Rect topBar;
  NeuronClient::Rect body;                      // its limb's disc below the station (D296); leaning, the ground's part of the area
  std::optional<NeuronClient::Rect> station;    // while the base is drawn as a station: the box it stands in at rest
  std::vector<NeuronClient::Point> siteTargets; // by site, while drawn as a station: where each callout's hairline ends
  NeuronClient::Rect queue;
  std::optional<NeuronClient::Rect> ships;  // the ships strip, while the base has a ship
  std::vector<NeuronClient::Rect> shipRows; // by ship, those the strip has room for
  /// A ship of the base's waiting at the station, and the touch round it that opens its send sheet (C-18).
  struct DockShip
  {
    std::uint32_t ship = 0;
    NeuronClient::Rect touch;
  };
  std::vector<DockShip> dockShips;
  /// A raid on its way here, seen in the station's sky, the touch round its star, and its label (D427).
  struct InboundMark
  {
    std::uint32_t contact = 0;
    NeuronClient::Point at;
    NeuronClient::Rect touch;
    NeuronClient::Rect label;
  };
  std::vector<InboundMark> inbound;
  std::optional<NeuronClient::Rect> shipsHeading; // the Ships panel's heading, which opens and closes the Dock's view
  NeuronClient::Rect rail;
  std::optional<NeuronClient::Rect> sheet;
  std::vector<NeuronClient::Rect> siteMarks;           // by site: its mark, or its tag's plate in the leaning view (D455)
  std::vector<NeuronClient::Rect> siteLabels;          // by site
  NeuronClient::Rect walls;                            // the walls' badge on the rim (D131), or their callout beside the station
  NeuronClient::Point wallsTarget;                     // where the Shield's hairline ends: a built Shield's coil rim (D313)
  std::optional<NeuronClient::Rect> title;             // inside the system screen: the name and its stats (D179)
  std::optional<NeuronClient::Rect> budgets;           // of the title: the sites and the staff, which open the board (D459)
  std::optional<NeuronClient::Rect> power;             // of the title: the power, which opens the ground (C-61)
  std::optional<NeuronClient::Rect> queueConstruction; // inside the system screen: "+ Queue construction" (D180)
  std::optional<NeuronClient::Rect> queueResearch;     // inside the system screen: "+ Queue research", to the Lab's sheet (D313)
  std::optional<NeuronClient::Rect> lightNote;         // the title's "Light to" row, which opens its note when tapped (D313)
  std::optional<NeuronClient::Rect> plan;              // a governed colony's plan, in its place (SB.9)
  std::optional<NeuronClient::Rect> supplyRule;        // home's supply rule, under its ships (SB.4)
  std::optional<NeuronClient::Rect> guardOrders;       // what its guard ships do by themselves, under that (D433)
};

/// How far the fingers of one pinch must close, as a share of how far apart they started, before the
/// base view goes out to the system map (D165). The base has one zoom, so its widest is where it
/// stands, and the pinch is a discrete step: it does not scale the base on the way. A guess.
inline constexpr float PINCH_OUT_TO_SYSTEM_SHARE = 0.75f;

/// How many notches of the wheel towards the player, in one turn of it, go out to the system map, as
/// the pinch does on a touch screen (D165). A guess.
inline constexpr float WHEEL_OUT_TO_SYSTEM_NOTCHES = 1.0f;

/// The base view, or planet screen (SA.5, D85, D102, D103): the base's station in orbit over its body's limb (D296,
/// D303), each site's mark and label beside the station joined by a hairline to the section, collar or work on the
/// surface it names (ADR-047); the top bar with the pool and its age, the build queue,
/// and the event rail (SA.6) on the right in landscape or along the bottom in portrait. A tapped site
/// opens its sheet; a tapped card of the rail jumps to the place it concerns. It reads a BaseSnapshot
/// and asks the base model through BaseOrders, and knows nothing else (ADR-030).
class BaseScreen
{
public:
  BaseScreen() = default;
  /// The planet screen of the outpost on _outpost (SA.8). Each outpost has its own, with its own
  /// sheet, selection and rail.
  explicit BaseScreen(CommonLogic::BodyId _outpost) noexcept
    : m_outpost(_outpost)
  {
  }

  /// The body whose outpost this screen shows; nothing for the fixture's base, which stands nowhere.
  [[nodiscard]] std::optional<CommonLogic::BodyId> Outpost() const noexcept
  {
    return m_outpost;
  }

  BaseScreenResult Show(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const BaseOrders& _orders);

  [[nodiscard]] const BaseLayout& Layout() const noexcept
  {
    return m_layout;
  }
  /// What the last frame let the player hear (D329): its ships leaving and arriving, and a strike on its Shield.
  [[nodiscard]] const BaseHearing& Hearing() const noexcept
  {
    return m_hearing;
  }

  /// Whether the ground is open, over the whole of the screen below the top bar (D442).
  [[nodiscard]] bool GroundOpen() const noexcept
  {
    return m_ground.IsOpen();
  }
  /// Goes back to the station from the ground.
  void CloseGround() noexcept
  {
    m_ground.Close();
  }
  [[nodiscard]] std::optional<std::uint32_t> SheetSite() const noexcept
  {
    return m_sheet.Site();
  }
  /// The kind of situation whose standing answer the answer sheet shows alone, while it does (SA.7).
  [[nodiscard]] std::optional<CommonLogic::SituationKind> StandingSheet() const noexcept
  {
    return m_answer.StandingKind();
  }

  /// Opens the send sheet on _request (SA.3, D166), in the place the site sheet takes: the ships strip
  /// opens it with a ship, and the system map's "Send a ship here" with a body.
  void OpenSend(const SendRequest& _request) noexcept;
  [[nodiscard]] const std::optional<SendRequest>& Sending() const noexcept
  {
    return m_send.Request();
  }
  /// Whether the sheet on screen is the one a chamberlain's hint opened, still open on what the hint named:
  /// what is sent from it was prompted by the hint (C-01, D280). A sheet closed, or opened another way,
  /// is not.
  [[nodiscard]] bool HintPrompts() const noexcept;
  /// Whether the governed colony's plan sheet is open (SB.9).
  [[nodiscard]] bool PlanOpen() const noexcept
  {
    return m_plan.IsOpen();
  }
  /// The plan as edited on the plan sheet (SB.9).
  [[nodiscard]] const CommonLogic::GovernorPlan& PlanEdit() const noexcept
  {
    return m_plan.Edit();
  }
  /// Whether home's supply-rule sheet is open (SB.4, ADR-057).
  [[nodiscard]] bool SupplyOpen() const noexcept
  {
    return m_supply.IsOpen();
  }
  /// The rule as edited on the supply-rule sheet: its keepDays and sendTo.
  [[nodiscard]] const CommonLogic::GovernorPlan& SupplyEdit() const noexcept
  {
    return m_supply.Edit();
  }
  /// Whether the sheet of home's guard orders is open, and the orders as edited on it (D433, ADR-100).
  [[nodiscard]] bool GuardsOpen() const noexcept
  {
    return m_guards.IsOpen();
  }
  [[nodiscard]] const CommonLogic::GuardOrders& GuardsEdit() const noexcept
  {
    return m_guards.Edit();
  }
  /// The request whose sheet is open, while one is (SB.6).
  [[nodiscard]] std::optional<std::uint32_t> Requesting() const noexcept
  {
    return m_request.Request();
  }

  /// Does what a card of the rail asks: a site opens its sheet, the queue is marked, a place is marked.
  void Jump(const RailJump& _jump) noexcept;

  /// Whether the base view is one of the system screen's planet screens (SA.8, D165, D175): it has no
  /// top bar of its own, since the system screen's is shared by both tabs, a pinch out past its widest
  /// goes out to the map, and its rail's jumps are handed to the system screen in the result rather
  /// than done here, since a jump may land on another outpost or the map.
  void OfferSystem(bool _offered) noexcept
  {
    m_offersSystem = _offered;
  }

  /// The direction from the body to the star, as the system map sees it: right, up and towards the
  /// viewer (D189, D193, ADR-043). The body is lit from there exactly as the map lights it. Until it
  /// is called the light is a fixed key from the upper left.
  void FaceStar(float _right, float _up, float _toward) noexcept;
  /// Where the station stands in the map's world (C-20, ADR-050): the sky is the map's, seen from it, and the star
  /// stands where it is over it, in place of FaceStar's bearing. Without one, the sky is laid on the station's own axes.
  void SetStationFrame(std::optional<StationFrame> _frame) noexcept
  {
    m_stationFrame = _frame;
  }
  /// On a glide from the map, or back out to it, the map's view of the body and how far the station's camera has come
  /// from it (C-20): the sky, the body and the station seen from there, and the marks only as it comes to rest.
  void SetHandoff(std::optional<MapHandoff> _handoff) noexcept
  {
    m_handoff = _handoff;
  }
  /// The station's light climbs from Command both ways, from _wallMilliseconds on the screen's clock, as the arrival's
  /// does (C-19): a base founded less than a day ago, the first time this launch draws it (C-20).
  void ClimbLight(std::int64_t _wallMilliseconds) noexcept
  {
    m_climbFrom = _wallMilliseconds;
  }
  /// How far the station's camera stood from its middle at rest when it was last drawn: nothing until it has been.
  [[nodiscard]] std::optional<double> RestDistanceMeters() const noexcept
  {
    return m_restDistance;
  }

  /// The baked table of the station's parts (ADR-072): the base is drawn as its station (D296), and there is no other
  /// base screen (D308). The client does not start without one; until it is given, nothing of the base is drawn. The
  /// table must outlive the screen.
  void SetStation(const NeuronClient::ModelTable* _table) noexcept
  {
    m_station = _table;
  }

  /// The monotonic clock, in milliseconds, by which the station eases back after a drag (MonotonicMilliseconds).
  /// Without it the station comes back to rest as soon as it is let go.
  void SetClock(std::optional<std::int64_t> _monotonicMilliseconds) noexcept
  {
    m_clockMilliseconds = _monotonicMilliseconds;
  }
  /// How far the station is turned from its rest by a drag.
  [[nodiscard]] double StationTurnRadians() const noexcept
  {
    return m_turn.Radians();
  }

  /// Opens or closes the Ships panel (C-18, D302): open, the camera glides to the Dock, where the ships wait large
  /// enough to tell apart and to tap; closed, it glides back to the station. A tap on the panel's heading does the same.
  /// The camera is at the Dock too while the send sheet is open on a ship.
  void OpenDock(bool _open) noexcept
  {
    m_dockOpen = _open;
  }
  [[nodiscard]] bool DockOpen() const noexcept
  {
    return m_dockOpen;
  }
  /// How far the camera has gone to the Dock, eased, 0 at rest and 1 there.
  [[nodiscard]] float DockShare() const noexcept;

  /// The Shield was struck at _atMilliseconds on the clock SetClock gives, _aroundRadians round the axis from +X toward
  /// +Z and _heightShare of the way up its capsule (C-21): its glow brightens there and along the field's line, and is
  /// gone in SHIELD_STRIKE_SECONDS. A siege's fire is to call it (Design/Game/Station.md section 3).
  void StrikeShield(double _aroundRadians, float _heightShare, std::int64_t _atMilliseconds) noexcept
  {
    m_strike = ShieldStrikeAt{_aroundRadians, _heightShare, _atMilliseconds};
  }
  /// Whether a built Shield's glow was in the view in the last frame: while it is, the screen asks for
  /// SHIELD_DRIFT_FRAMES_PER_SECOND for its drift (D306).
  [[nodiscard]] bool ShieldOnScreen() const noexcept
  {
    return m_shieldOnScreen;
  }

  /// The wall clock, in seconds, for the slow pulses of LIVE and of the head of the job being built
  /// (D201, ADR-041). Without it the screen is at rest: nothing pulses, and both stand at full.
  void SetPulseClock(std::optional<double> _seconds) noexcept
  {
    m_pulseSeconds = _seconds;
  }

  /// Whether the Operations panel is folded (ADR-047), so that the system screen keeps it folded or open
  /// on every planet screen and the map alike.
  [[nodiscard]] bool RailCollapsed() const noexcept
  {
    return m_rail.Collapsed();
  }
  void SetRailCollapsed(bool _collapsed) noexcept
  {
    m_rail.SetCollapsed(_collapsed);
  }

  /// One row of the build-queue panel (D180): a build, or an item of the Lab's queue (ADR-031).
  struct QueueRow
  {
    ModuleKind sign = ModuleKind::Command;
    std::wstring title;
    std::wstring state;
    bool underWay = false;
    CommonLogic::SimTime finishes;
    float progress = 0.0f;
    std::optional<std::uint32_t> site; // the sheet a tap opens: the build's site, or the Lab's
    bool research = false;
    bool sent = false; // an order on its way, which no slot holds yet (D464): finishes is when its result is heard
  };
  [[nodiscard]] static NeuronClient::WidgetId JobId(const QueueRow& _row) noexcept;
  /// The build-queue panel's rows: up to three builds, then the Lab's queue, in landscape; the one
  /// that finishes first in portrait (D180, ADR-031).
  [[nodiscard]] static std::vector<QueueRow> QueueRows(const BaseSnapshot& _base, bool _landscape);

private:
  /// A small badge on a site's mark while an order for it is on its way, or once one was refused (D464).
  void DrawOrderBadge(NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, NeuronClient::Point _at, float _mark) const;
  void ShowTopBar(NeuronClient::Ui& _ui, const NeuronClient::Rect& _bar, const BaseSnapshot& _base);
  // Inside the system screen (D179, D180): the large name and its stats, and the queue and the ships
  // as panels of the mockup's style.
  [[nodiscard]] float TitleHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base) const;
  /// The base's figures in one row: Command's level, the sites, the staff, and the power where it has any (D459).
  void ShowFigures(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  void ShowTitle(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  /// The standing orders' line at rest (P-12, C-09): "Standing orders · Raise the alert ›". True when tapped.
  bool ShowStandingLine(NeuronClient::Ui& _ui, const NeuronClient::Rect& _row, std::wstring_view _answer);
  [[nodiscard]] float QueuePanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const;
  void ShowQueuePanel(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  [[nodiscard]] float ShipsPanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const;
  /// Whether the ships panel ends in home's supply rule: at home, once the seat knows a colony.
  [[nodiscard]] static bool SupplyRow(const BaseSnapshot& _base) noexcept;
  /// Whether it ends in home's guard orders: the same, once a half of them is researched (D433).
  [[nodiscard]] static bool GuardsRow(const BaseSnapshot& _base) noexcept;
  /// Opens the board in the sheet's place, closing any other sheet.
  void OpenBoard() noexcept;
  /// The ground below the home station (C-61), in the sheet's place, every other sheet closed.
  void OpenGround() noexcept;
  /// The ground on the field the works on _site stands on (D440). False, and nothing opened, where it stands on none.
  bool OpenGroundAt(std::uint32_t _site, const BaseOrders& _orders);
  /// The ground over _area, and what it asks for: its orders sent, a works' own sheet opened, or the way back taken.
  void ShowGround(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, const GroundView& _ground,
                  const BaseOrders& _orders, BaseScreenResult& _result);
  void ShowShipsPanel(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  /// "+ Queue construction" (D180): the site sheet on the first free site, or, with none free, a
  /// picker of the upgrades the built sites offer.
  void QueueConstruction(NeuronClient::Ui& _ui, const BaseSnapshot& _base);
  void ShowPool(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  void ShowSummary(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, bool _oneLine);
  /// The base as its station (D296, D303): the system map's sky over _sky, laid on the station's camera (D307), the body's
  /// limb across the foot of _area, the station over it, and each site's callout beside it. _clearRight is where the
  /// panels at the left end in landscape; the station and its callouts stand to the right of it where there is room.
  /// Returns where a tap on a raid in the station's sky leads (D427).
  std::optional<RailJump> ShowStation(NeuronClient::Ui& _ui, const NeuronClient::Rect& _sky, const NeuronClient::Rect& _area,
                                      float _clearRight, const BaseSnapshot& _base);
  /// The shade of the leaning view (D455) under the words at the sides, which stand over lit ground there: from _sky's left
  /// to _leftUntil, fading out, and from _rightFrom on, under the rail; at _share of its strength.
  static void ShadeSides(NeuronClient::Ui& _ui, const NeuronClient::Rect& _sky, float _leftUntil, float _rightFrom, float _share);
  /// What the leaning view's tags keep off: the station's sections and the ships at it, as _camera sees them at rest.
  [[nodiscard]] static std::vector<TagObstacle> StationObstacles(const StationPlan& _plan, std::span<const ShipBerth> _ships,
                                                                 const StationCamera& _camera, double _turnRadians);
  /// Where the leaning view's tags stand (PlaceStationTags), kept from the last frame while nothing they stand by changes.
  [[nodiscard]] const std::vector<StationTagPlace>& TagPlaces(std::span<const StationTag> _tags, const NeuronClient::Rect& _region,
                                                              std::span<const TagObstacle> _obstacles, const NeuronClient::Ui& _ui);
  /// The Shield round the station, once built (C-21): its parts added to _instances, turned as the station is, and its
  /// glow to _scene. Notes whether it is in the view and struck, for the pace of D306.
  /// A siege's raiders standing off beyond the station, and their fire landing on a built Shield (C-17).
  void ShowSiege(const BaseSnapshot& _base, const NeuronClient::Rect& _box, bool _leaning, const StationCamera& _camera,
                 double _turnRadians, std::vector<NeuronClient::MeshInstance>& _instances);
  /// The raids on their way here, each a star high beside the station that closes on it as its hour nears, with its
  /// name and that hour (D427), drawn at _seen of their strength. Returns where a tap on one leads: to it on the map.
  /// Its label keeps inside _region, clear of _marks and, where there is room, beside the station in _box.
  std::optional<RailJump> ShowInbound(NeuronClient::Ui& _ui, const BaseSnapshot& _base, const NeuronClient::Rect& _region, float _areaTop,
                                      const NeuronClient::Rect& _box, bool _leaning, std::span<const NeuronClient::Rect> _marks,
                                      float _seen);
  /// What this frame lets the player hear (D329): Hearing(), from what ShowDockedShips and ShowShield drew.
  void Hear(const StationPlan& _plan, const StationCamera& _camera, double _turnRadians);
  void ShowShield(const BaseSnapshot& _base, const StationPlan& _plan, const StationCamera& _camera, double _turnRadians,
                  NeuronClient::MeshScene& _scene, std::vector<NeuronClient::MeshInstance>& _instances);
  /// The ships waiting at the station of _plan (C-18): the base's docked here and the trader's while it calls, kept in
  /// the berths they had, a ship newly flying from here leaving its berth and one newly docked from a flight arriving.
  [[nodiscard]] std::vector<ShipBerth> ReadBerths(const BaseSnapshot& _base, const StationPlan& _plan);
  /// The drum of the ships framed at rest, eased from the last to _target over DOCK_GLIDE_MILLISECONDS when it changes, so
  /// that the frame never jumps as a ship comes or goes (C-18).
  [[nodiscard]] std::optional<StationReach> EaseShipsReach(std::optional<StationReach> _target, const StationPlan& _plan) noexcept;
  /// Whether the camera goes to the Dock: while the Ships panel or a ship's send sheet is open.
  [[nodiscard]] bool AtDock() const noexcept;
  /// Moves the glide to the Dock on, toward the Dock while the Ships panel or a ship's send sheet is open.
  void AdvanceGlide() noexcept;
  /// The ships at their berths, leaving and arriving, and the seat's at Command's lock, added to _instances turned as
  /// the station is; a tap on one of the base's own opens its send sheet.
  void ShowDockedShips(NeuronClient::Ui& _ui, const BaseSnapshot& _base, const StationPlan& _plan, std::span<const ShipBerth> _berths,
                       const StationCamera& _camera, double _turnRadians, std::vector<NeuronClient::MeshInstance>& _instances);
  /// What a site's label says: its name, and the line under it with its colour (empty when there is none).
  struct SiteWords
  {
    std::wstring name;
    std::wstring status;
    NeuronClient::Color statusColor;
  };
  [[nodiscard]] SiteWords WordsOf(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site) const;
  /// _words' status, where an order for _site is on its way or was refused and nothing is in the queue there (D464).
  static void AddOrderWords(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, SiteWords& _words);
  /// A site's mark at _at, _mark its half-size: its shape or disc, its selection, and its queue's ring or place; with
  /// _badge, its level in a badge on the Outpost tab's shapes too, where no label says it (D304).
  void DrawSiteMark(NeuronClient::Ui& _ui, const BaseSnapshot& _base, std::uint32_t _site, NeuronClient::Point _at, float _mark,
                    float _lineHeight, bool _badge);
  /// The walls' badge at _at, before its label; and the ring or place of its build, after.
  void DrawWallsMark(NeuronClient::Ui& _ui, const BaseSnapshot& _base, NeuronClient::Point _at, float _mark, float _lineHeight,
                     bool _badge);
  void DrawWallsQueue(NeuronClient::Ui& _ui, const BaseSnapshot& _base, NeuronClient::Point _at, float _mark);
  /// What the walls' label says.
  [[nodiscard]] std::wstring WallsName(const BaseSnapshot& _base) const;
  /// The Shield's callout: its name, and under it the time left or "queued" while its job is in the queue (D313).
  [[nodiscard]] SiteWords WallsWords(const NeuronClient::Ui& _ui, const BaseSnapshot& _base) const;
  /// A drag across the station turns it (Design/Game/Station.md section 3): one that starts on _region and not on a panel.
  void ReadStationDrag(const NeuronClient::Ui& _ui, const NeuronClient::Rect& _region);
  void ShowQueue(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  void ShowShips(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  /// Whether this frame's input pinched or wheeled out past the base's widest (D165).
  [[nodiscard]] std::optional<OutToSystem> WentOut(const NeuronClient::Ui& _ui) noexcept;

  SiteSheet m_sheet;
  AnswerSheet m_answer;
  OfferSheet m_offer;
  RequestSheet m_request;
  PlanSheet m_plan;     // a governed colony's plan (SB.9)
  SupplySheet m_supply; // home's supply rule (SB.4)
  GuardSheet m_guards;  // what home's guard ships do by themselves (D433)
  BoardSheet m_board;   // every module and level (Game/Station-Work.md, "The board")
  GroundSheet m_ground; // the ground below the home station (Game/Station-Work.md, "The ground")
  SendSheet m_send;
  std::optional<std::uint32_t> m_sendAnswers; // the request the send sheet's send answers, opened by its Alter (D243)
  bool m_offersSystem = false;
  std::optional<std::array<float, 3>> m_starLight; // right, up and toward, of unit length
  std::optional<StationFrame> m_stationFrame;      // where the station stands in the map's world (C-20)
  std::optional<MapHandoff> m_handoff;             // on a glide from the map or back to it (C-20)
  std::optional<std::int64_t> m_climbFrom;         // when the light started to climb (C-20)
  bool m_climbing = false;                         // the light is still climbing
  std::vector<StationTagPlace> m_tagPlaces;        // the leaning view's tags, by callout, and what they were placed by
  std::vector<float> m_tagsPlacedBy;
  std::optional<double> m_restDistance; // the rest camera's distance from the station, as last drawn
  std::optional<double> m_pulseSeconds; // the wall clock of the pulses, while the screen is awake (D201)
  bool m_pulsing = false;               // something pulsed on this frame
  std::optional<CommonLogic::BodyId> m_outpost;
  float m_pinchShare = 1.0f;            // how far the pinch under way has closed, of where it started
  float m_wheelNotches = 0.0f;          // the wheel towards the player in this turn of it (M32)
  std::int64_t m_wheelMilliseconds = 0; // when the wheel last turned, on MonotonicMilliseconds; 0 when not known
  bool m_wentOut = false;               // this pinch has already gone out to the map
  EventRail m_rail;
  std::optional<std::uint32_t> m_selected;             // the site whose sheet is open, ringed on the body
  std::optional<std::uint32_t> m_tappedWorks;          // the works at home whose mark was tapped on this frame (D440)
  std::optional<std::uint32_t> m_groundSite;           // the works whose sheet the ground opened, and which goes back to it
  bool m_markQueue = false;                            // a card jumped to the queue
  std::optional<RailJump> m_hintSheet;                 // the hint's jump that opened the sheet on screen (C-01)
  std::optional<std::uint32_t> m_markPlace;            // a card jumped to another place of the group
  const NeuronClient::ModelTable* m_station = nullptr; // the station's parts, while the mesh pipeline stands (ADR-072)
  std::optional<std::int64_t> m_clockMilliseconds;     // the monotonic clock, for the station's ease
  StationTurn m_turn;                                  // the station's turn under a drag
  StationSky m_sky;                                    // the sky the station was last drawn on (D307)
  bool m_stationDrag = false;                          // the drag under way started on the station
  struct ShieldStrikeAt
  {
    double aroundRadians = 0.0;
    float heightShare = 0.0f;
    std::int64_t atMilliseconds = 0;
  };
  std::optional<ShieldStrikeAt> m_strike; // the Shield's last strike (C-21)
  bool m_shieldOnScreen = false;          // a built Shield's glow was in the view in the last frame (D306)
  bool m_shieldStruck = false;            // and a strike on it was still to be seen
  std::size_t m_siegeStrikes = 0;         // how many times a siege's fire has landed, which picks the next raider and height
  bool m_reducedMotion = false;
  std::vector<BaseSite> m_previousSites;
  std::optional<std::size_t> m_completedSite;
  std::int64_t m_completedAt = 0;
  bool m_dockOpen = false;               // the Ships panel is open, and the camera at the Dock (C-18)
  double m_glide = 0.0;                  // how far the glide to the Dock has gone, not eased: 0 at rest, 1 there
  std::optional<std::int64_t> m_glideAt; // the clock when the glide was last moved on
  // A ship leaving its berth, or arriving at it, on the clock (C-18).
  struct ShipMove
  {
    ShipBerth berth;
    std::int64_t startMilliseconds = 0;
    bool arriving = false;
  };
  std::vector<ShipMove> m_shipMoves;
  BaseHearing m_hearing;                           // what the last frame let the player hear
  std::vector<ShipBerth> m_berths;                 // the berths of the last frame, in their order
  std::vector<std::uint32_t> m_flyingHere;         // the base's ships flying here in the last frame
  std::optional<CommonLogic::SimTime> m_berthsNow; // the game's time of the last frame's berths
  // The ships' drum framed at rest, and its ease when they change (C-18).
  bool m_reachKnown = false;
  std::optional<StationReach> m_reachFrom;
  std::optional<StationReach> m_reachTo;
  std::optional<StationReach> m_reachShown;
  std::optional<std::int64_t> m_reachSince;
  BaseLayout m_layout;
};

} // namespace GameApp
