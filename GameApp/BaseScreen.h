#pragma once

#include "AnswerSheet.h"
#include "BaseModel.h"
#include "EventRail.h"
#include "OfferSheet.h"
#include "PlanSheet.h"
#include "SupplySheet.h"
#include "RequestSheet.h"
#include "SendSheet.h"
#include "SiteSheet.h"
#include "Ui.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace GameApp
{

/// The gesture that took the base view out to the system map, for the map to swallow the rest of
/// (Overhaul 2.19, M31).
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
  bool queued = false;               // a build was queued, an answer or a ship sent, or an offer answered; the snapshot is out of date
  bool sheetOpen = false;            // the site, answer, offer or send sheet is on screen
  std::optional<OutToSystem> system; // a pinch or the wheel out past the base's widest: out to the system map (D165)
  std::optional<RailJump> jump;      // a card of the rail, for the system screen to route (SA.8); see RouteJumps
  bool pulsing = false;              // LIVE or a job's head pulses on screen (D201): worth a redraw at the star's cadence
};

/// Where the base view put things on its last frame, for tests and for whoever must point at them.
struct BaseLayout
{
  bool landscape = false;
  NeuronClient::Rect topBar;
  NeuronClient::Rect body; // the square the body is drawn in
  NeuronClient::Rect queue;
  std::optional<NeuronClient::Rect> ships;  // the ships strip, while the base has a ship
  std::vector<NeuronClient::Rect> shipRows; // by ship, those the strip has room for
  NeuronClient::Rect rail;
  std::optional<NeuronClient::Rect> sheet;
  std::vector<NeuronClient::Rect> siteMarks;           // by site
  std::vector<NeuronClient::Rect> siteLabels;          // by site
  NeuronClient::Rect walls;                            // the walls' badge on the rim (D131)
  std::optional<NeuronClient::Rect> title;             // inside the system screen: the name and its stats (D179)
  std::optional<NeuronClient::Rect> queueConstruction; // inside the system screen: "+ Queue construction" (D180)
  std::optional<NeuronClient::Rect> plan;              // a governed colony's plan, in its place (SB.9)
  std::optional<NeuronClient::Rect> supplyRule;        // home's supply rule, under its ships (SB.4)
};

/// How far the fingers of one pinch must close, as a share of how far apart they started, before the
/// base view goes out to the system map (D165). The base has one zoom, so its widest is where it
/// stands, and the pinch is a discrete step: it does not scale the base on the way. A guess.
inline constexpr float PINCH_OUT_TO_SYSTEM_SHARE = 0.75f;

/// How many notches of the wheel towards the player, in one turn of it, go out to the system map, as
/// the pinch does on a touch screen (D165). A guess.
inline constexpr float WHEEL_OUT_TO_SYSTEM_NOTCHES = 1.0f;

/// The base view, or planet screen (SA.5, D85, D102, D103): the body drawn large and lit with its build
/// sites on its surface and round its rim, the top bar with the pool and its age, the build queue,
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
  };
  /// The build-queue panel's rows: up to three builds, then the Lab's queue, in landscape; the one
  /// that finishes first in portrait (D180, ADR-031).
  [[nodiscard]] static std::vector<QueueRow> QueueRows(const BaseSnapshot& _base, bool _landscape);

private:
  void ShowTopBar(NeuronClient::Ui& _ui, const NeuronClient::Rect& _bar, const BaseSnapshot& _base);
  // Inside the system screen (D179, D180): the large name and its stats, and the queue and the ships
  // as panels of the mockup's style.
  [[nodiscard]] float TitleHeight(const NeuronClient::Ui& _ui) const;
  void ShowTitle(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  /// The standing orders' line at rest (P-12, C-09): "Standing orders · Raise the alert ›". True when tapped.
  bool ShowStandingLine(NeuronClient::Ui& _ui, const NeuronClient::Rect& _row, std::wstring_view _answer);
  [[nodiscard]] float QueuePanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const;
  void ShowQueuePanel(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  [[nodiscard]] float ShipsPanelHeight(const NeuronClient::Ui& _ui, const BaseSnapshot& _base, bool _landscape) const;
  /// Whether the ships panel ends in home's supply rule: at home, once the seat knows a colony.
  [[nodiscard]] static bool SupplyRow(const BaseSnapshot& _base) noexcept;
  void ShowShipsPanel(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  /// "+ Queue construction" (D180): the site sheet on the first free site, or, with none free, a
  /// picker of the upgrades the built sites offer.
  void QueueConstruction(NeuronClient::Ui& _ui, const BaseSnapshot& _base);
  void ShowPool(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
  void ShowSummary(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base, bool _oneLine);
  void ShowBody(NeuronClient::Ui& _ui, const NeuronClient::Rect& _area, const BaseSnapshot& _base);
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
  SendSheet m_send;
  std::optional<std::uint32_t> m_sendAnswers; // the request the send sheet's send answers, opened by its Alter (D243)
  bool m_offersSystem = false;
  std::optional<std::array<float, 3>> m_starLight; // right, up and toward, of unit length
  std::optional<double> m_pulseSeconds;            // the wall clock of the pulses, while the screen is awake (D201)
  bool m_pulsing = false;                          // something pulsed on this frame
  std::optional<CommonLogic::BodyId> m_outpost;
  float m_pinchShare = 1.0f;            // how far the pinch under way has closed, of where it started
  float m_wheelNotches = 0.0f;          // the wheel towards the player in this turn of it (M32)
  std::int64_t m_wheelMilliseconds = 0; // when the wheel last turned, on MonotonicMilliseconds; 0 when not known
  bool m_wentOut = false;               // this pinch has already gone out to the map
  EventRail m_rail;
  std::optional<std::uint32_t> m_selected;  // the site whose sheet is open, ringed on the body
  bool m_markQueue = false;                 // a card jumped to the queue
  std::optional<RailJump> m_hintSheet;      // the hint's jump that opened the sheet on screen (C-01)
  std::optional<std::uint32_t> m_markPlace; // a card jumped to another place of the group
  BaseLayout m_layout;
};

} // namespace GameApp
