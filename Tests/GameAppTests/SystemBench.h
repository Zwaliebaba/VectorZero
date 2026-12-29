#pragma once

#include "BaseFixture.h"
#include "DrawList.h"
#include "Input.h"
#include "MapMarks.h"
#include "Message.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "SeatBrief.h"
#include "SeatFeed.h"
#include "SimTime.h"
#include "Situation.h"
#include "StarSystem.h"
#include "StationTable.h"
#include "SystemScene.h"
#include "SystemScreen.h"
#include "SystemZoom.h"
#include "Track.h"
#include "Tuning.h"
#include "Units.h"
#include "Ui.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

// The system screen's test bench, shared by the suites that drive the screen whole (Game/System-Map.md 2.19, PR 2).

namespace GameAppTests
{

inline constexpr double PIXELS_PER_MILLIMETER = 10.0;
inline constexpr NeuronClient::Size SYSTEM_PHONE = {700.0f, 1'500.0f};
inline constexpr NeuronClient::Size SYSTEM_TABLET = {2'750.0f, 1'830.0f};
inline constexpr NeuronClient::Size SYSTEM_DESKTOP = {5'080.0f, 2'860.0f};
/// A held key's first repeat comes this long after the press, and the rest this far apart: Windows'
/// defaults, a quarter of the way along its range of delays and at its fastest rate.
inline constexpr std::int64_t HOLD_REPEAT_DELAY_MILLISECONDS = 500;
inline constexpr std::int64_t HOLD_REPEAT_MILLISECONDS = 33;

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] inline NeuronClient::Size HalfEmMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = _style.singleLine ? 1.0f : std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// A first week's seat at Cradle, with D94's base there as the fixture reports it, and, when asked, a
/// second base on Veil: what the system screen reads, as the client hands it over.
class SystemBench
{
public:
  /// With _noBase, the seat has heard of no outpost, and the screen opens on the map.
  explicit SystemBench(NeuronClient::Size _viewport, bool _baseOnVeil = false, bool _noBase = false)
    : valen(CommonLogic::MakeSystem(CommonLogic::SystemKind::Valen)),
      cradle(valen.FindBody("Cradle").value_or(CommonLogic::BodyId{})),
      veil(valen.FindBody("Veil").value_or(CommonLogic::BodyId{})),
      marrow(valen.FindBody("Marrow").value_or(CommonLogic::BodyId{})),
      m_ui(HalfEmMeasure),
      m_viewport(_viewport)
  {
    // Every base drawn as its station (D296), as the game draws it where the mesh pipeline stands.
    screen.SetStation(&StationTable());
    brief.system = CommonLogic::SystemKind::Valen;
    CommonLogic::BriefRegion region;
    region.region = REGION;
    region.name = "Cradle";
    region.governor = cradle;
    region.settlements = {{cradle, CommonLogic::SettlementKind::Home}};
    brief.regions = {region};

    const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.body = cradle;
    report.region = REGION;
    report.outpost = 0;
    now = report.asOf + CommonLogic::SimDuration::Minutes(1);
    if (_noBase)
    {
      return;
    }
    Hear(report, report.asOf);
    if (_baseOnVeil)
    {
      report.body = veil;
      report.outpost = 1;
      Hear(report, report.asOf);
    }
  }

  template <class Payload> void Hear(const Payload& _payload, CommonLogic::SimTime _received)
  {
    CommonLogic::Message message;
    message.recipient = SEAT;
    message.payload = _payload;
    view.Receive(message, _received);
  }

  [[nodiscard]] GameApp::SeatFeed Feed() const
  {
    GameApp::SeatFeed feed;
    feed.view = &view;
    feed.brief = &brief;
    feed.system = &valen;
    feed.now = now;
    feed.absence = absence;
    feed.location = {cradle, std::nullopt};
    feed.delayScaleHundredths = delayScaleHundredths;
    return feed;
  }

  GameApp::SystemScreenResult Frame(const std::vector<NeuronClient::InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport,
                {PIXELS_PER_MILLIMETER, true, interaction},
                _input,
                motion ? std::optional<std::int64_t>{wallMilliseconds} : std::nullopt,
                reduced},
               m_draw);
    const GameApp::SystemScreenResult result = screen.Show(m_ui, m_ui.Bounds(), Feed(), orders, wallMilliseconds);
    m_ui.End();
    if (m_ui.PrimaryCount() > 1)
    {
      throw std::logic_error("More than one Primary button on the page (UIDesignSystem.md 6.6).");
    }
    return result;
  }

  /// A scout seen now, half an AU out from Cradle and burning hard for it, and the situation Cradle's
  /// governor raised about it, to be answered within a day.
  void HearScout(CommonLogic::ForceId _scout)
  {
    const CommonLogic::Vec2 cradleAt = valen.BodyPositionAt(cradle, now.InSeconds());
    const CommonLogic::Vec2 out = {CommonLogic::METERS_PER_AU * 0.5, 0.0};
    CommonLogic::TrackReport track;
    track.contact = _scout;
    track.inView = true;
    track.lightLeft = now;
    track.positionMeters = cradleAt + out;
    track.accelerationMetersPerSecondSquared = out * (-9.81 / out.Length());
    track.brightness = CommonLogic::Brightness::HardBurn;
    track.strengthLowPoints = 1;
    track.strengthHighPoints = 2;
    view.Receive(track, now);
    CommonLogic::Situation situation;
    situation.about = {CommonLogic::SituationKind::UnknownContactInbound, cradle.index};
    situation.contact = _scout;
    situation.observation = CommonLogic::Observation{now, track.positionMeters, CommonLogic::Brightness::HardBurn, false};
    situation.opened = now;
    situation.actBy = now + CommonLogic::SimDuration::Hours(24);
    Hear(CommonLogic::SituationReport{REGION, situation}, now);
  }

  /// A later report of Cradle, with a Lab standing on site 4 beside D94's start.
  void HearLabStands()
  {
    const GameApp::BaseFixture fixture(GameApp::BaseFixture::Moment::Start);
    CommonLogic::OutpostReport report = fixture.Report();
    report.body = cradle;
    report.region = REGION;
    report.outpost = 0;
    const auto lab = static_cast<std::size_t>(CommonLogic::ModuleKind::Lab);
    report.state.levels[lab] = 1;
    report.state.queuedLevels[lab] = 1;
    report.state.sites[lab] = 3;
    report.asOf = now;
    Hear(report, now);
  }

  /// The seat's record of an order it sent now, as the run host keeps it.
  void Sent(CommonLogic::OrderKind _kind, CommonLogic::ModuleKind _module = CommonLogic::ModuleKind::Command)
  {
    CommonLogic::Order order;
    order.id = ++m_sentOrders;
    order.kind = _kind;
    order.recipient = REGION;
    order.module = _module;
    order.sent = now;
    view.Record(order, CommonLogic::OrderMoments{});
  }

  [[nodiscard]] const NeuronClient::Ui& Interface() const noexcept
  {
    return m_ui;
  }

  [[nodiscard]] const NeuronClient::DrawList& Drawn() const noexcept
  {
    return m_draw;
  }

  /// The wall clock moves on by _milliseconds, and a frame is drawn at it.
  GameApp::SystemScreenResult Wait(std::int64_t _milliseconds)
  {
    wallMilliseconds += _milliseconds;
    return Frame();
  }

  /// Frames 16 ms apart for as long as the screen asks for them that often: until the map's ease and
  /// any glide have ended (Game/System-Map.md 2.19, M34), at most ten seconds of them.
  GameApp::SystemScreenResult Settle()
  {
    GameApp::SystemScreenResult result = Frame();
    for (int frame = 0; frame < 625 && result.redrawAfterWallMilliseconds.has_value() && *result.redrawAfterWallMilliseconds <= 16; ++frame)
    {
      result = Wait(16);
    }
    return result;
  }

  /// A tap on what was drawn with exactly _text in the last frame, and the frame after it.
  GameApp::SystemScreenResult Tap(std::wstring_view _text)
  {
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text == _text)
      {
        NeuronClient::InputEvent tap;
        tap.kind = NeuronClient::InputKind::Tap;
        tap.position = item.bounds.Center();
        const GameApp::SystemScreenResult result = Frame({tap});
        static_cast<void>(Frame());
        return result;
      }
    }
    throw std::logic_error("Nothing with that text was drawn.");
  }

  /// A tap on the cross of the sheet open in the last frame (D234), and the frame after it.
  GameApp::SystemScreenResult TapClose(std::string_view _sheet)
  {
    const std::optional<NeuronClient::Rect> cross = m_ui.TargetRect(NeuronClient::MakeId(std::string(_sheet) + "-close"));
    if (!cross.has_value())
    {
      throw std::logic_error("No sheet with that cross was drawn.");
    }
    return TapAt(cross->Center());
  }

  /// A tap at _point of the window, and the frame after it.
  GameApp::SystemScreenResult TapAt(NeuronClient::Point _point)
  {
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = _point;
    const GameApp::SystemScreenResult result = Frame({tap});
    static_cast<void>(Frame());
    return result;
  }

  /// A key pressed and let go, and the map settled after it.
  void Press(NeuronClient::Key _key)
  {
    NeuronClient::InputEvent key;
    key.kind = NeuronClient::InputKind::KeyDown;
    key.key = _key;
    NeuronClient::InputEvent up = key;
    up.kind = NeuronClient::InputKind::KeyUp;
    static_cast<void>(Frame({key, up}));
    static_cast<void>(Settle());
  }

  /// A key held down for _milliseconds, with the system's repeats unless told not, a frame each 16 ms,
  /// and let go: each event stamped with the wall clock it happened at (M5).
  void Hold(NeuronClient::Key _key, std::int64_t _milliseconds, bool _repeats = true)
  {
    NeuronClient::InputEvent key;
    key.kind = NeuronClient::InputKind::KeyDown;
    key.key = _key;
    key.timeMilliseconds = wallMilliseconds;
    static_cast<void>(Frame({key}));
    const std::int64_t from = wallMilliseconds;
    std::int64_t nextRepeat = from + HOLD_REPEAT_DELAY_MILLISECONDS;
    while (wallMilliseconds + 16 < from + _milliseconds)
    {
      wallMilliseconds += 16;
      std::vector<NeuronClient::InputEvent> events;
      while (_repeats && nextRepeat <= wallMilliseconds)
      {
        NeuronClient::InputEvent repeat = key;
        repeat.repeat = true;
        repeat.timeMilliseconds = nextRepeat;
        events.push_back(repeat);
        nextRepeat += HOLD_REPEAT_MILLISECONDS;
      }
      static_cast<void>(Frame(events));
    }
    wallMilliseconds = from + _milliseconds;
    NeuronClient::InputEvent up = key;
    up.kind = NeuronClient::InputKind::KeyUp;
    up.timeMilliseconds = wallMilliseconds;
    static_cast<void>(Frame({up}));
  }

  /// The map zoomed out with − until it is at its widest, and settled there (Game/System-Map.md 2.19, M7).
  void Widest()
  {
    for (int press = 0; press < 40 && screen.Map().Camera().Target().logScale < std::log(screen.Map().Camera().WidestMetersPerMillimeter());
         ++press)
    {
      Press(NeuronClient::Key::Minus);
    }
  }

  /// Two fingers that close to _share of how far apart they started, in one step.
  void Pinch(float _share)
  {
    NeuronClient::InputEvent press;
    press.kind = NeuronClient::InputKind::Press;
    press.position = {m_viewport.width * 0.5f, m_viewport.height * 0.5f};
    NeuronClient::InputEvent pinch;
    pinch.kind = NeuronClient::InputKind::Pinch;
    pinch.position = press.position;
    pinch.pinchScale = _share;
    static_cast<void>(Frame({press, pinch}));
  }

  /// A key of the top row: 1 or 2.
  GameApp::SystemScreenResult Key(int _number)
  {
    NeuronClient::InputEvent key;
    key.kind = NeuronClient::InputKind::KeyDown;
    key.key = NeuronClient::Key::Number;
    key.number = static_cast<std::uint8_t>(_number);
    const GameApp::SystemScreenResult result = Frame({key});
    static_cast<void>(Frame());
    return result;
  }

  /// Out to the map, past the glide, and a frame drawn there.
  void OnTheMap()
  {
    static_cast<void>(Frame());
    screen.ZoomOut();
    static_cast<void>(Frame());
    static_cast<void>(Wait(GameApp::HANDOFF_MILLISECONDS));
    static_cast<void>(Frame());
  }

  /// On the map, centred on the star: out to the widest, the star tapped and Home pressed, which
  /// centres the selection (D219), and three steps in.
  void OnTheStar()
  {
    OnTheMap();
    Widest();
    for (const GameApp::SceneDisc& disc : screen.Map().Scene().discs)
    {
      if (disc.kind == GameApp::SceneDiscKind::Star)
      {
        static_cast<void>(TapAt({disc.pixel.x + screen.Layout().map.left, disc.pixel.y + screen.Layout().map.top}));
        break;
      }
    }
    Press(NeuronClient::Key::Home);
    for (int step = 0; step < 3; ++step)
    {
      Press(NeuronClient::Key::Plus);
    }
  }

  [[nodiscard]] bool ShowsStarting(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text.starts_with(_text); });
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
  }

  static constexpr CommonLogic::PlaceId REGION{0};
  static constexpr CommonLogic::PlaceId SEAT{1};

  CommonLogic::StarSystem valen;
  CommonLogic::BodyId cradle;
  CommonLogic::BodyId veil;
  CommonLogic::BodyId marrow;
  CommonLogic::SeatBrief brief;
  CommonLogic::PlaceView view;
  CommonLogic::SimTime now;
  std::optional<GameApp::Absence> absence;
  std::int32_t delayScaleHundredths = CommonLogic::LIGHT_DELAY_SCALE_HUNDREDTHS; // the run's (Game/System-Map.md 2.19, "the three figures")
  GameApp::SystemScreen screen;
  bool motion = false;
  bool reduced = false;
  std::int64_t wallMilliseconds = 1'000'000;
  NeuronClient::InteractionMode interaction = NeuronClient::InteractionMode::Touch; // how the screen is used (ADR-048)
  GameApp::SeatOrders orders;

private:
  std::uint64_t m_sentOrders = 0;
  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  NeuronClient::Size m_viewport;
};

} // namespace GameAppTests
