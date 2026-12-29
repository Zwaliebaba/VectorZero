#include "pch.h"

#include "BaseFeed.h"
#include "BaseFixture.h"
#include "BaseModel.h"
#include "BaseScreen.h"
#include "DrawList.h"
#include "Input.h"
#include "Layout.h"
#include "Module.h"
#include "Order.h"
#include "OutpostReport.h"
#include "PlaceView.h"
#include "ResearchReport.h"
#include "ResearchTree.h"
#include "SeatFeed.h"
#include "SeatText.h"
#include "ShipKind.h"
#include "SimTime.h"
#include "StationTable.h"
#include "Tuning.h"
#include "Ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::ResearchItem;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameApp::ModuleKind;

namespace GameAppTests
{

namespace
{

constexpr double LAB_PIXELS_PER_MILLIMETER = 10.0;
// A 13-inch tablet and an upright phone, at ten pixels to the millimetre.
constexpr NeuronClient::Size LAB_TABLET = {2'750.0f, 1'830.0f};
constexpr NeuronClient::Size LAB_PHONE = {700.0f, 1'500.0f};
constexpr NeuronClient::Size LAB_PHONE_TALL = {780.0f, 1'688.0f}; // the review's phone, 70 mm wide (C-04)
constexpr double LAB_PHONE_TALL_PIXELS_PER_MILLIMETER = 780.0 / 70.0;
constexpr NeuronClient::Size LAB_PHONE_SHORT = {780.0f, 1'150.0f}; // the same phone's width, a short screen: the tab pages
// The site the Lab stands on in these tests: one of D94's three free sites.
constexpr std::int32_t LAB_SITE = 3;

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size LabMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = _style.singleLine ? 1.0f : std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

/// One item of the Lab's queue as the report gives it: under way since _startedAgo, or waiting.
[[nodiscard]] CommonLogic::QueuedResearchReport Queued(ResearchItem _item, SimTime _now, std::optional<SimDuration> _startedAgo,
                                                       SimTime _after = SimTime{})
{
  CommonLogic::QueuedResearchReport queued;
  queued.item = _item;
  if (_startedAgo.has_value())
  {
    queued.done = _now - *_startedAgo + CommonLogic::ResearchDuration(_item);
  }
  queued.finishes = queued.done.value_or(_after + CommonLogic::ResearchDuration(_item));
  queued.refund = CommonLogic::ResearchRefund(_item, queued.done.has_value());
  return queued;
}

/// The base view of D94's start with a Lab at _labLevel on LAB_SITE, fed through the client's own
/// path: the outpost's report and the research report, as the seat's view holds them, then the screen
/// inside the system screen (D180). Its orders are recorded, not sent.
class LabHarness
{
public:
  LabHarness(NeuronClient::Size _viewport, std::int32_t _labLevel, std::vector<CommonLogic::QueuedResearchReport> _queue = {},
             CommonLogic::ResearchedItems _researched = {})
    : m_ui(LabMeasure),
      m_viewport(_viewport)
  {
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.state.levels[static_cast<std::size_t>(ModuleKind::Lab)] = _labLevel;
    report.state.queuedLevels[static_cast<std::size_t>(ModuleKind::Lab)] = _labLevel;
    report.state.sites[static_cast<std::size_t>(ModuleKind::Lab)] = LAB_SITE;
    report.state.researched = _researched;
    m_now = report.asOf;
    m_feed.Read(report, report.asOf);
    CommonLogic::ResearchReading reading;
    reading.report.outpost = report.outpost;
    reading.report.asOf = report.asOf;
    reading.report.researched = _researched;
    reading.report.queue = std::move(_queue);
    reading.received = report.asOf;
    m_feed.ReadResearch(&reading);
    m_region = report.region;
    m_seat.submit = [this](const CommonLogic::OrderRequest& _request, CommonLogic::OrderOrigin /*_origin*/)
    {
      sent.push_back(_request);
      return std::optional<std::uint64_t>{sent.size()};
    };
    m_screen.OfferSystem(true);
    m_screen.SetStation(&StationTable());
  }

  GameApp::BaseScreenResult Frame(const std::vector<NeuronClient::InputEvent>& _input = {})
  {
    m_draw.Clear();
    m_ui.Begin({m_viewport, {m_pixelsPerMillimeter, true}, _input}, m_draw);
    const GameApp::BaseScreenResult result = m_screen.Show(m_ui, m_ui.Bounds(), Snapshot(), m_feed.Orders(m_seat, m_now));
    m_ui.End();
    return result;
  }

  /// A tap at _point, and the frame after it, which shows what it did.
  GameApp::BaseScreenResult TapAt(NeuronClient::Point _point)
  {
    NeuronClient::InputEvent tap;
    tap.kind = NeuronClient::InputKind::Tap;
    tap.position = _point;
    const GameApp::BaseScreenResult result = Frame({tap});
    static_cast<void>(Frame());
    return result;
  }

  /// A tap on the last text drawn as exactly _text.
  GameApp::BaseScreenResult Tap(std::wstring_view _text)
  {
    const NeuronClient::TextItem* found = nullptr;
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text == _text)
      {
        found = &item;
      }
    }
    if (found == nullptr)
    {
      throw std::logic_error("Nothing with that text was drawn.");
    }
    return TapAt(found->bounds.Center());
  }

  /// A tap on the button labelled _button that stands on the row of the text _beside, below it or
  /// level with it.
  GameApp::BaseScreenResult TapBeside(std::wstring_view _beside, std::wstring_view _button)
  {
    const NeuronClient::TextItem* label = Find(_beside);
    const NeuronClient::TextItem* best = nullptr;
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text == _button && item.bounds.left > label->bounds.left &&
          (best == nullptr ||
           std::fabs(item.bounds.Center().y - label->bounds.Center().y) < std::fabs(best->bounds.Center().y - label->bounds.Center().y)))
      {
        best = &item;
      }
    }
    if (best == nullptr)
    {
      throw std::logic_error("No such button beside that text.");
    }
    return TapAt(best->bounds.Center());
  }

  [[nodiscard]] bool Shows(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; });
  }
  [[nodiscard]] bool ShowsStarting(std::wstring_view _text) const
  {
    return std::ranges::any_of(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text.starts_with(_text); });
  }
  [[nodiscard]] std::size_t Count(std::wstring_view _text) const
  {
    return static_cast<std::size_t>(
      std::ranges::count_if(m_draw.Texts(), [_text](const NeuronClient::TextItem& _item) { return _item.text == _text; }));
  }

  /// Opens the Lab's site sheet, by its mark, as a player taps it.
  void OpenLab()
  {
    static_cast<void>(Frame());
    static_cast<void>(TapAt(m_screen.Layout().siteMarks.at(static_cast<std::size_t>(LAB_SITE)).Center()));
  }

  [[nodiscard]] GameApp::BaseSnapshot Snapshot() const
  {
    return m_feed.Snapshot(m_now);
  }
  [[nodiscard]] std::vector<GameApp::ResearchOffer> Offers() const
  {
    return m_feed.ResearchOffers(m_now);
  }
  [[nodiscard]] const NeuronClient::Ui& Interface() const noexcept
  {
    return m_ui;
  }

  [[nodiscard]] const GameApp::BaseScreen& Screen() const noexcept
  {
    return m_screen;
  }
  [[nodiscard]] GameApp::BaseScreen& EditScreen() noexcept
  {
    return m_screen;
  }
  /// The screen's density, from the next frame on.
  void SetDensity(double _pixelsPerMillimeter) noexcept
  {
    m_pixelsPerMillimeter = _pixelsPerMillimeter;
  }
  /// The text drawn last frame that starts with _start and ends with _end, if any.
  [[nodiscard]] std::optional<std::wstring> Text(std::wstring_view _start, std::wstring_view _end) const
  {
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text.starts_with(_start) && item.text.ends_with(_end))
      {
        return item.text;
      }
    }
    return std::nullopt;
  }
  [[nodiscard]] SimTime Now() const noexcept
  {
    return m_now;
  }
  [[nodiscard]] CommonLogic::PlaceId Region() const noexcept
  {
    return m_region;
  }

  std::vector<CommonLogic::OrderRequest> sent;

private:
  [[nodiscard]] const NeuronClient::TextItem* Find(std::wstring_view _text) const
  {
    for (const NeuronClient::TextItem& item : m_draw.Texts())
    {
      if (item.text == _text)
      {
        return &item;
      }
    }
    throw std::logic_error("Nothing with that text was drawn.");
  }

  NeuronClient::Ui m_ui;
  NeuronClient::DrawList m_draw;
  NeuronClient::Size m_viewport;
  double m_pixelsPerMillimeter = LAB_PIXELS_PER_MILLIMETER;
  GameApp::BaseFeed m_feed;
  GameApp::SeatOrders m_seat;
  GameApp::BaseScreen m_screen;
  SimTime m_now;
  CommonLogic::PlaceId m_region;
};

[[nodiscard]] const GameApp::ResearchOffer& OfferOf(const std::vector<GameApp::ResearchOffer>& _offers, ResearchItem _item)
{
  const auto found = std::ranges::find(_offers, _item, &GameApp::ResearchOffer::item);
  if (found == _offers.end())
  {
    throw std::logic_error("The item is not offered.");
  }
  return *found;
}

} // namespace

// Research ordered from the seat (ADR-031, "research orders"): the Lab's site sheet lists the branches
// and what each may research next, with its cost and time or why it is locked, and the Lab's queue is
// a row of the build-queue panel (D180).
TEST_CLASS(ResearchViewTests)
{
public:
  TEST_METHOD(TheLabsSheetListsTheBranchesAndOrdersAnItem)
  {
    LabHarness harness(LAB_TABLET, 1);
    harness.OpenLab();
    Assert::IsTrue(harness.Screen().SheetSite() == static_cast<std::uint32_t>(LAB_SITE));
    // The Research tab, first, beside the Lab's next level.
    Assert::IsTrue(harness.Shows(L"Research") && harness.Shows(L"Upgrade"));
    Assert::IsTrue(harness.Shows(L"LAB 1 QUEUE · 0 OF 2"));
    Assert::IsTrue(harness.Shows(L"Nothing is being researched."));
    // Each branch of D108 with an item the Lab lists (D266), with its first item, its cost and its
    // time: Drive among them (D425, D434).
    for (const std::wstring_view branch :
         {L"REACH · 0 OF 3 RESEARCHED", L"SIGHT · 0 OF 3 RESEARCHED", L"DRIVE · 0 OF 3 RESEARCHED", L"GUARD · 0 OF 4 RESEARCHED"})
    {
      Assert::IsTrue(harness.Shows(branch), std::wstring(branch).c_str());
    }
    for (const std::wstring_view item : {L"Settler ship", L"Deep array", L"Low-thrust drive", L"Guard ship"})
    {
      Assert::IsTrue(harness.Shows(item), std::wstring(item).c_str());
    }
    Assert::IsTrue(harness.ShowsStarting(L"3 materials, 2 propellant · " + GameApp::DurationText(SimDuration::Hours(12)) + L" · ends "));
    Assert::AreEqual(std::size_t{4}, harness.Count(L"Research") - 1, L"A Research button for each branch, and the tab");
    Assert::IsTrue(harness.Interface().PrimaryCount() <= 1, L"A row's Research is not the screen's one Primary (UIDesignSystem.md 6.6)");

    // Research, beside the settler ship: the seat's order, to the home region.
    static_cast<void>(harness.TapBeside(L"Settler ship", L"Research"));
    Assert::AreEqual(std::size_t{1}, harness.sent.size());
    Assert::IsTrue(harness.sent[0].kind == CommonLogic::OrderKind::StartResearch && harness.sent[0].research == ResearchItem::SettlerShip);
    Assert::IsTrue(harness.sent[0].recipient == harness.Region());
  }

  TEST_METHOD(ALockedItemSaysWhyByTheSharedRules)
  {
    // The settler ship under way at Lab 1: Reach's next is the freighter, which needs Lab 2.
    const SimTime now = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report().asOf;
    LabHarness harness(LAB_TABLET, 1, {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(2))});
    harness.OpenLab();
    Assert::IsTrue(harness.Shows(L"Freighter"));
    Assert::IsTrue(harness.Shows(L"Needs Lab 2."));
    const std::vector<GameApp::ResearchOffer> offers = harness.Offers();
    Assert::AreEqual(std::size_t{13}, offers.size(), L"The thirteen items the Lab lists (D266, D434)");
    Assert::IsTrue(OfferOf(offers, ResearchItem::SettlerShip).refusal == CommonLogic::ResearchRefusal::AlreadyQueued);
    Assert::IsTrue(OfferOf(offers, ResearchItem::Freighter).refusal == CommonLogic::ResearchRefusal::LabTooLow);
    Assert::IsTrue(OfferOf(offers, ResearchItem::DugInDefenses).refusal == CommonLogic::ResearchRefusal::EarlierNeeded);
    Assert::AreEqual(std::wstring(L"Needs Guard ship first."),
                     GameApp::ResearchRefusalText(OfferOf(offers, ResearchItem::DugInDefenses), harness.Snapshot()));
    // A new item is done after the one under way.
    const GameApp::ResearchOffer& deep = OfferOf(offers, ResearchItem::DeepArray);
    Assert::IsTrue(deep.Allowed());
    Assert::IsTrue(deep.finishes == now + SimDuration::Hours(10) + CommonLogic::ResearchDuration(ResearchItem::DeepArray));

    // The Lab busy: two in its queue, and the next of every branch waits for a slot.
    LabHarness busy(LAB_TABLET, 1,
                    {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(2)),
                     Queued(ResearchItem::GuardShip, now, std::nullopt, now + SimDuration::Hours(10))});
    busy.OpenLab();
    Assert::IsTrue(busy.Shows(L"The Lab is busy: 2 of 2 in its queue."));
    Assert::IsTrue(OfferOf(busy.Offers(), ResearchItem::DeepArray).refusal == CommonLogic::ResearchRefusal::QueueFull);

    // No Lab: nothing may be researched; goods short: the stores' words.
    LabHarness none(LAB_TABLET, 0);
    Assert::IsTrue(OfferOf(none.Offers(), ResearchItem::SettlerShip).refusal == CommonLogic::ResearchRefusal::NoLab);
    GameApp::ResearchOffer dear;
    dear.item = ResearchItem::GovernorsCharter;
    dear.cost = CommonLogic::ResearchCost(ResearchItem::GovernorsCharter);
    dear.refusal = CommonLogic::ResearchRefusal::GoodsShort;
    GameApp::BaseSnapshot poor;
    poor.pool.materials = {35 * CommonLogic::TENTHS_PER_UNIT, 150 * CommonLogic::TENTHS_PER_UNIT, 30 * CommonLogic::TENTHS_PER_UNIT, 0};
    Assert::AreEqual(std::wstring(L"Needs 16 materials above the reserve; 5 spare."), GameApp::ResearchRefusalText(dear, poor));
  }

  TEST_METHOD(TheResearchIsARowOfTheQueuePanelWithItsProgressAndItsCancel)
  {
    const SimTime now = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report().asOf;
    LabHarness harness(LAB_TABLET, 1,
                       {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3)),
                        Queued(ResearchItem::GuardShip, now, std::nullopt, now + SimDuration::Hours(9))});
    // The rows: the research after the builds, a quarter of the settler ship's twelve hours done.
    const std::vector<GameApp::BaseScreen::QueueRow> rows = GameApp::BaseScreen::QueueRows(harness.Snapshot(), true);
    Assert::AreEqual(std::size_t{2}, rows.size());
    Assert::IsTrue(rows[0].research && rows[0].underWay && rows[0].sign == ModuleKind::Lab);
    Assert::AreEqual(0.25f, rows[0].progress, 0.001f);
    Assert::IsTrue(rows[0].site == static_cast<std::uint32_t>(LAB_SITE));
    Assert::IsTrue(rows[1].research && !rows[1].underWay && rows[1].progress == 0.0f);

    static_cast<void>(harness.Frame());
    // In the panel's Research section (D313): its own count, the item under way, and the one waiting its turn "queued".
    Assert::IsTrue(harness.Shows(L"RESEARCH") && harness.Shows(L"2 / 2"));
    Assert::IsTrue(harness.Shows(L"Settler ship") && harness.Shows(L"Research in progress"));
    Assert::IsTrue(harness.Shows(L"Guard ship") && harness.Shows(L"queued"));
    Assert::IsTrue(harness.Shows(GameApp::DurationText(SimDuration::Hours(9))), L"The time left on the item under way");

    // A tap on the row opens the Lab's sheet on its research, where each item has Cancel.
    static_cast<void>(harness.Tap(L"Settler ship"));
    Assert::IsTrue(harness.Screen().SheetSite() == static_cast<std::uint32_t>(LAB_SITE));
    Assert::IsTrue(harness.Shows(L"LAB 1 QUEUE · 2 OF 2"));
    Assert::AreEqual(std::size_t{2}, harness.Count(L"Cancel"));
    static_cast<void>(harness.TapBeside(
      L"Researching · ends " + GameApp::ClockText(rows[0].finishes, now, harness.Snapshot().startSinceMonday), L"Cancel"));
    Assert::AreEqual(std::size_t{1}, harness.sent.size());
    Assert::IsTrue(harness.sent[0].kind == CommonLogic::OrderKind::CancelResearch && harness.sent[0].research == ResearchItem::SettlerShip);

    // An item a later one waits on has no Cancel until that one goes (ADR-031).
    LabHarness chained(LAB_TABLET, 2,
                       {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3)),
                        Queued(ResearchItem::Freighter, now, std::nullopt, now + SimDuration::Hours(9))});
    chained.OpenLab();
    Assert::AreEqual(std::size_t{1}, chained.Count(L"Cancel"));
  }

  // A view that has heard nothing of the Lab is a run whose Lab has said nothing, as a run begun on the
  // developer page is: the feed drops what it held, rather than keep an item that counts down past zero.
  TEST_METHOD(AViewWithNoResearchReportShowsNoLabQueue)
  {
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.state.levels[static_cast<std::size_t>(ModuleKind::Lab)] = 1;
    report.state.queuedLevels[static_cast<std::size_t>(ModuleKind::Lab)] = 1;
    report.state.sites[static_cast<std::size_t>(ModuleKind::Lab)] = LAB_SITE;
    const SimTime now = report.asOf;
    GameApp::BaseFeed feed;
    feed.Read(report, now);
    CommonLogic::ResearchReading reading;
    reading.report.outpost = report.outpost;
    reading.report.asOf = now;
    reading.report.queue = {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3))};
    reading.received = now;
    feed.ReadResearch(&reading);
    Assert::AreEqual(std::size_t{1}, feed.Snapshot(now).research.size());

    feed.ReadResearch(nullptr);
    const SimTime later = now + SimDuration::Days(1);
    Assert::IsTrue(feed.Snapshot(later).research.empty());
    Assert::IsTrue(GameApp::BaseScreen::QueueRows(feed.Snapshot(later), true).empty());
  }

  TEST_METHOD(TheQueuesResearchSectionCountsTheLabsSlotsAndOpensItsSheet)
  {
    // D313: the Lab's research is a section of its own in the queue panel, with the Lab's slots and its own action, which
    // opens the Lab's sheet where research is ordered (ADR-031); full, it says so in the action's place.
    const SimTime now = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report().asOf;
    for (const NeuronClient::Size viewport : {LAB_PHONE, LAB_TABLET})
    {
      LabHarness one(viewport, 1, {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3))});
      static_cast<void>(one.Frame());
      Assert::IsTrue(one.Shows(L"RESEARCH"));
      Assert::IsTrue(one.ShowsStarting(std::format(L"1 / {}", CommonLogic::RESEARCH_QUEUE_SLOTS)), L"The Lab's slots, not the builds'");
      // D459: a phone's action has its own line and says what it queues; elsewhere it stands at the heading's line.
      const bool ownLine = viewport.width == LAB_PHONE.width;
      Assert::IsTrue(one.Shows(ownLine ? L"Queue research" : L"Queue") && !one.Shows(L"Research full"));
      const std::optional<NeuronClient::Rect> action = one.Screen().Layout().queueResearch;
      Assert::IsTrue(action.has_value());
      static_cast<void>(one.TapAt(action.value_or(NeuronClient::Rect{}).Center()));
      Assert::IsTrue(one.Screen().SheetSite() == static_cast<std::uint32_t>(LAB_SITE), L"The action opens the Lab's sheet");

      LabHarness full(viewport, 1,
                      {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3)),
                       Queued(ResearchItem::GuardShip, now, std::nullopt, now + SimDuration::Hours(9))});
      static_cast<void>(full.Frame());
      Assert::IsTrue(full.ShowsStarting(std::format(L"2 / {}", CommonLogic::RESEARCH_QUEUE_SLOTS)));
      Assert::IsTrue(full.Shows(ownLine ? L"Research full" : L"Full") && !full.Screen().Layout().queueResearch.has_value());
    }
    // With no Lab and nothing researched, there is no Research section.
    LabHarness none(LAB_TABLET, 0);
    static_cast<void>(none.Frame());
    Assert::IsFalse(none.Shows(L"RESEARCH") || none.Screen().Layout().queueResearch.has_value());
  }

  TEST_METHOD(OnAPhoneEachSectionShowsWhatFinishesFirst)
  {
    // A build that ends in minutes beside research that ends in hours: the phone lists one row a section, what ends first
    // in each (D313), the build's first.
    const SimTime now = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report().asOf;
    LabHarness harness(LAB_PHONE, 1, {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3))});
    GameApp::BaseSnapshot snapshot = harness.Snapshot();
    Assert::AreEqual(std::size_t{1}, GameApp::BaseScreen::QueueRows(snapshot, false).size());
    Assert::IsTrue(GameApp::BaseScreen::QueueRows(snapshot, false)[0].research);
    GameApp::BaseQueueEntry build;
    build.kind = ModuleKind::Mine;
    build.level = 2;
    build.duration = CommonLogic::BuildDuration(ModuleKind::Mine, 2);
    build.done = now + SimDuration::Minutes(5);
    build.finishes = now + SimDuration::Minutes(5);
    snapshot.queue.push_back(build);
    const std::vector<GameApp::BaseScreen::QueueRow> rows = GameApp::BaseScreen::QueueRows(snapshot, false);
    Assert::AreEqual(std::size_t{2}, rows.size());
    Assert::IsTrue(!rows[0].research && rows[1].research);
    Assert::AreEqual(std::size_t{2}, GameApp::BaseScreen::QueueRows(snapshot, true).size());
  }

  // C-04: a hint to raise the Lab opens its sheet on the Upgrade tab, the action it names; a jump that
  // names no module, as an event card's or a research hint's, still opens on its research.
  TEST_METHOD(AHintToRaiseTheLabOpensItsUpgradeTab)
  {
    LabHarness harness(LAB_TABLET, 1);
    static_cast<void>(harness.Frame());
    GameApp::RailJump raise{GameApp::RailJump::Kind::Site, static_cast<std::uint32_t>(LAB_SITE)};
    raise.module = ModuleKind::Lab;
    harness.EditScreen().Jump(raise);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Shows(L"Upgrade to Lab 2"), L"The Upgrade tab, its one action");
    Assert::IsFalse(harness.ShowsStarting(L"LAB 1 QUEUE"));

    harness.EditScreen().Jump({GameApp::RailJump::Kind::Site, static_cast<std::uint32_t>(LAB_SITE)});
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.ShowsStarting(L"LAB 1 QUEUE"), L"The Research tab");
  }

  // C-04: on a phone the Lab's research tab pages by branch: every branch can be reached, each keeps its
  // cost and its refusal, and the line under the last says how many are below (D205).
  TEST_METHOD(OnAPhoneEveryBranchCanBeReachedAndTheCueCountsTheRest)
  {
    const SimTime now = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report().asOf;
    // The review's phone holds the four branches the Lab lists (D266, D425) without a cue.
    {
      LabHarness tall(LAB_PHONE_TALL, 1);
      tall.SetDensity(LAB_PHONE_TALL_PIXELS_PER_MILLIMETER);
      static_cast<void>(tall.Frame());
      tall.OpenLab();
      Assert::IsTrue(tall.Shows(L"REACH · 0 OF 3 RESEARCHED") && tall.Shows(L"SIGHT · 0 OF 3 RESEARCHED") &&
                     tall.Shows(L"DRIVE · 0 OF 3 RESEARCHED") && tall.Shows(L"GUARD · 0 OF 4 RESEARCHED"));
      Assert::IsFalse(tall.Text(L"RESEARCH · ", L" MORE ▼").has_value());
    }
    // A shorter screen pages them, and the cue counts the rest.
    LabHarness harness(
      LAB_PHONE_SHORT, 1,
      {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(3)),
       Queued(ResearchItem::DeepArray, now, std::nullopt, now + CommonLogic::ResearchDuration(ResearchItem::SettlerShip))});
    harness.SetDensity(LAB_PHONE_TALL_PIXELS_PER_MILLIMETER);
    static_cast<void>(harness.Frame());
    Assert::IsTrue(harness.Interface().Class() == NeuronClient::SizeClass::OneColumn);
    harness.OpenLab();
    Assert::IsTrue(harness.Shows(L"Needs Lab 2."), L"Reach's next, the freighter, keeps its refusal");
    const std::array<std::wstring_view, 4> headings = {L"REACH · 0 OF 3 RESEARCHED", L"SIGHT · 0 OF 3 RESEARCHED",
                                                       L"DRIVE · 0 OF 3 RESEARCHED", L"GUARD · 0 OF 4 RESEARCHED"};
    std::size_t seen = 0;
    std::size_t pages = 0;
    for (; pages < headings.size() && seen < headings.size(); ++pages)
    {
      std::size_t onPage = 0;
      for (const std::wstring_view heading : headings)
      {
        onPage += harness.Shows(heading) ? 1 : 0;
      }
      Assert::IsTrue(onPage > 0, L"Each page shows a branch");
      seen += onPage;
      const std::optional<std::wstring> more = harness.Text(L"RESEARCH · ", L" MORE ▼");
      if (seen == headings.size())
      {
        Assert::IsFalse(more.has_value(), L"No cue under the last branch");
        break;
      }
      Assert::IsTrue(more == std::format(L"RESEARCH · {} MORE ▼", headings.size() - seen), L"The cue counts the branches below");
      static_cast<void>(harness.Tap(more.value_or(std::wstring())));
      Assert::IsTrue(harness.ShowsStarting(L"RESEARCH · ") && harness.ShowsStarting(L"LAB 1 QUEUE"), L"The queue stays above");
    }
    Assert::AreEqual(headings.size(), seen, L"Every branch reached");
    Assert::IsTrue(pages > 0, L"The phone does not fit all four at once");
    Assert::IsTrue(harness.Shows(L"Guard ship"), L"Guard's next, with its Research");
  }

  TEST_METHOD(TheLabListsOnlyTheItemsWhoseRuleExists)
  {
    // D266, P-02: the Lab lists the items a rule of the build needs, read from the rules themselves: a
    // ship's research, a module level's, and the charter's founding in another bound group (D90).
    std::array<bool, CommonLogic::RESEARCH_ITEM_COUNT> needed = {};
    for (std::uint8_t kind = 0; kind < CommonLogic::SHIP_KIND_COUNT; ++kind)
    {
      if (const std::optional<ResearchItem> item = CommonLogic::ResearchNeededFor(static_cast<CommonLogic::ShipKind>(kind));
          item.has_value())
      {
        needed[static_cast<std::size_t>(*item)] = true;
      }
    }
    for (std::uint8_t kind = 0; kind < CommonLogic::MODULE_KIND_COUNT; ++kind)
    {
      const auto module = static_cast<ModuleKind>(kind);
      for (std::int32_t level = 1; level <= CommonLogic::HighestLevel(module); ++level)
      {
        if (const std::optional<ResearchItem> item = CommonLogic::ResearchNeededFor(module, level); item.has_value())
        {
          needed[static_cast<std::size_t>(*item)] = true;
        }
      }
    }
    needed[static_cast<std::size_t>(ResearchItem::GovernorsCharter)] = true;
    // And what a thrust other than a ship's own needs (D425).
    for (const std::int32_t thrust : CommonLogic::OPERATION_THRUSTS_MILLI_G)
    {
      if (const std::optional<ResearchItem> drive = CommonLogic::DriveNeededFor(CommonLogic::ShipKind::Settler, thrust); drive.has_value())
      {
        needed[static_cast<std::size_t>(*drive)] = true;
      }
    }
    // And the two standing orders of home's guard ships (D433).
    needed[static_cast<std::size_t>(ResearchItem::ConvoyEscort)] = true;
    needed[static_cast<std::size_t>(ResearchItem::ReliefStandingOrder)] = true;
    // And a strike that runs dark (D434).
    needed[static_cast<std::size_t>(ResearchItem::RunningDark)] = true;
    for (std::uint8_t index = 0; index < CommonLogic::RESEARCH_ITEM_COUNT; ++index)
    {
      const auto item = static_cast<ResearchItem>(index);
      Assert::AreEqual(needed[index], GameApp::LabListsItem(item), GameApp::ResearchLabel(item).c_str());
    }
    Assert::AreEqual(std::ptrdiff_t{13}, std::ranges::count(needed, true));

    // The Lab's offers are all thirteen of the tree.
    LabHarness harness(LAB_TABLET, 1);
    const std::vector<GameApp::ResearchOffer> offers = harness.Offers();
    Assert::AreEqual(std::size_t{13}, offers.size());
    for (const GameApp::ResearchOffer& offer : offers)
    {
      Assert::IsTrue(needed[static_cast<std::size_t>(offer.item)]);
    }
  }

  TEST_METHOD(TheLabSaysResearchHasEndedWhenAllAreDone)
  {
    // Every item researched: the Lab says research has ended, and no branch is drawn (D109).
    CommonLogic::ResearchedItems researched = {};
    for (std::uint8_t index = 0; index < CommonLogic::RESEARCH_ITEM_COUNT; ++index)
    {
      researched[index] = GameApp::LabListsItem(static_cast<ResearchItem>(index));
    }
    LabHarness harness(LAB_TABLET, 3, {}, researched);
    Assert::IsTrue(CommonLogic::ResearchState{researched, {}}.IsTreeDone());
    Assert::IsTrue(GameApp::ResearchEnded(harness.Offers()));
    harness.OpenLab();
    Assert::IsTrue(harness.Shows(GameApp::RESEARCH_ENDED_TEXT));
    Assert::IsFalse(harness.ShowsStarting(L"REACH ·") || harness.ShowsStarting(L"GUARD ·"), L"No branch once research has ended");

    // One still to do: not ended, and the branches are drawn.
    researched[static_cast<std::size_t>(ResearchItem::DugInDefenses)] = false;
    LabHarness open(LAB_TABLET, 3, {}, researched);
    Assert::IsFalse(GameApp::ResearchEnded(open.Offers()));
    open.OpenLab();
    Assert::IsFalse(open.Shows(GameApp::RESEARCH_ENDED_TEXT));
    Assert::IsTrue(open.Shows(L"GUARD · 3 OF 4 RESEARCHED"));
    Assert::IsFalse(GameApp::ResearchEnded({}), L"A Lab with nothing listed has not ended");
  }

  TEST_METHOD(AnItemResearchedIsNewsAndARefusalSaysWhy)
  {
    const SimTime now = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report().asOf;
    CommonLogic::OutpostReport report = GameApp::BaseFixture(GameApp::BaseFixture::Moment::Start).Report();
    report.state.levels[static_cast<std::size_t>(ModuleKind::Lab)] = 1;
    report.state.sites[static_cast<std::size_t>(ModuleKind::Lab)] = LAB_SITE;
    GameApp::BaseFeed feed;
    feed.Read(report, now);
    CommonLogic::ResearchReading reading;
    reading.report.outpost = report.outpost;
    reading.report.asOf = now;
    reading.report.queue = {Queued(ResearchItem::SettlerShip, now, SimDuration::Hours(11))};
    feed.ReadResearch(&reading);
    Assert::AreEqual(std::size_t{1}, feed.Snapshot(now).research.size());

    // An hour later the item is researched: news, landing on the Lab, and the queue is empty.
    reading.report.asOf = now + SimDuration::Hours(1);
    reading.report.queue.clear();
    reading.report.researched[static_cast<std::size_t>(ResearchItem::SettlerShip)] = true;
    feed.ReadResearch(&reading);
    const GameApp::BaseSnapshot later = feed.Snapshot(now + SimDuration::Hours(1));
    Assert::IsTrue(later.research.empty());
    const auto news = std::ranges::find(later.rail, std::wstring(L"Settler ship researched"), &GameApp::RailItem::title);
    Assert::IsTrue(news != later.rail.end());
    Assert::IsTrue(news != later.rail.end() && news->jump.kind == GameApp::RailJump::Kind::Site &&
                   news->jump.index == static_cast<std::uint32_t>(LAB_SITE));

    // A start the Lab refused where it landed is news, with why.
    CommonLogic::OrderRecord record;
    record.order.id = 21;
    record.order.kind = CommonLogic::OrderKind::StartResearch;
    record.order.recipient = report.region;
    record.order.research = ResearchItem::GuardShip;
    record.resultKnown = now + SimDuration::Hours(2);
    record.lapsed = true;
    record.researchRefusal = CommonLogic::ResearchRefusal::QueueFull;
    const std::vector<CommonLogic::OrderRecord> records = {record};
    feed.ReadOrders(records);
    feed.ReadOrders(records); // heard once
    const GameApp::BaseSnapshot refused = feed.Snapshot(now + SimDuration::Hours(2));
    Assert::AreEqual(std::ptrdiff_t{1},
                     std::ranges::count(refused.rail, std::wstring(L"Guard ship was not researched"), &GameApp::RailItem::title));

    // Away from home there is no Lab, and so no research on the sheet.
    report.state.atHome = false;
    GameApp::BaseFeed away;
    away.Read(report, now);
    away.ReadResearch(&reading);
    Assert::IsTrue(away.ResearchOffers(now).empty() && away.Snapshot(now).research.empty());
  }
};

} // namespace GameAppTests
