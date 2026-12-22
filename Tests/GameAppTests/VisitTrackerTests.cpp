#include "pch.h"

#include "DrawList.h"
#include "SimTime.h"
#include "Tuning.h"
#include "Ui.h"
#include "VisitQuestionsScreen.h"
#include "VisitTracker.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <span>
#include <string_view>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using GameApp::Answer;
using GameApp::Moment;
using GameApp::Visit;
using GameApp::VisitEnd;
using GameApp::VisitTracker;

namespace GameAppTests
{

namespace
{

/// The value a test expects to be there; a test that finds none fails here.
template <typename T> [[nodiscard]] const T& Held(const std::optional<T>& _value)
{
  if (!_value.has_value())
  {
    throw std::logic_error("A value was expected and there was none.");
  }
  return *_value;
}

constexpr std::int64_t WALL_START_MILLISECONDS = 1'800'000'000'000; // an arbitrary wall time, in 2027
constexpr std::int64_t AWAY_MINUTES = CommonLogic::VISIT_AWAY_MINUTES;
constexpr std::int64_t IDLE_MINUTES = CommonLogic::VISIT_IDLE_MINUTES;

/// _minutes and _seconds after the start of the test, at 1 : 1.
[[nodiscard]] Moment At(std::int64_t _minutes, std::int64_t _seconds = 0)
{
  const std::int64_t sinceStart = _minutes * CommonLogic::MILLISECONDS_PER_MINUTE + _seconds * CommonLogic::MILLISECONDS_PER_SECOND;
  return {WALL_START_MILLISECONDS + sinceStart, CommonLogic::SimTime::Milliseconds(sinceStart)};
}

void AssertAt(const Moment& _expected, const Moment& _actual)
{
  Assert::AreEqual(_expected.wallMilliseconds, _actual.wallMilliseconds);
  Assert::AreEqual(_expected.sim.InMilliseconds(), _actual.sim.InMilliseconds());
}

/// Stands in for DirectWrite: every character is half an em wide and a line is 1.2 em tall.
[[nodiscard]] NeuronClient::Size FakeMeasure(std::wstring_view _text, const NeuronClient::TextStyle& _style, float _maxWidth)
{
  const float width = static_cast<float>(_text.size()) * _style.emPixels * 0.5f;
  const float lines = std::max(1.0f, std::ceil(width / std::max(1.0f, _maxWidth)));
  return {std::min(width, _maxWidth), lines * _style.emPixels * 1.2f};
}

[[nodiscard]] NeuronClient::InputEvent Press(NeuronClient::Key _key)
{
  NeuronClient::InputEvent event;
  event.kind = NeuronClient::InputKind::KeyDown;
  event.key = _key;
  return event;
}

/// One frame of the questions screen on a tablet-sized view, with _input.
void QuestionsFrame(NeuronClient::Ui& _ui, NeuronClient::DrawList& _draw, GameApp::VisitQuestionsScreen& _screen, VisitTracker& _visits,
                    std::span<const NeuronClient::InputEvent> _input)
{
  _draw.Clear();
  _ui.Begin({{2'750.0f, 1'830.0f}, {10.0, true}, _input}, _draw);
  _screen.Show(_ui, _ui.Bounds(), _visits);
  _ui.End();
}

} // namespace

// MvpPlan 3.8: when a visit begins and ends, and the two questions at its end.
TEST_CLASS(VisitTrackerTests)
{
public:
  TEST_METHOD(GainingFocusBeginsAVisit)
  {
    VisitTracker visits;
    Assert::IsFalse(visits.InVisit());
    visits.Attend(At(0));
    Assert::IsTrue(visits.InVisit());
    Assert::IsFalse(visits.Asking().has_value());
  }

  TEST_METHOD(LosingFocusForTheAwayTimeEndsTheVisitWhenFocusWasLost)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Activity(At(2));
    visits.Leave(At(3));
    Assert::IsTrue(visits.InVisit(), L"it can still come back");
    visits.Tick(At(3 + AWAY_MINUTES, -1));
    Assert::IsTrue(visits.InVisit());

    visits.Tick(At(3 + AWAY_MINUTES));
    Assert::IsFalse(visits.InVisit());
    Assert::IsTrue(visits.Asking().has_value());
    AssertAt(At(0), Held(visits.Asking()).start);
    AssertAt(At(3), Held(visits.Asking()).end);
    Assert::IsTrue(Held(visits.Asking()).endedBy == VisitEnd::LostFocus);
  }

  TEST_METHOD(FocusBackWithinTheAwayTimeIsTheSameVisit)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Leave(At(3));
    visits.Attend(At(3 + AWAY_MINUTES, -1));
    visits.Tick(At(10));
    Assert::IsTrue(visits.InVisit());
    Assert::IsFalse(visits.Asking().has_value());

    visits.Leave(At(10));
    visits.Tick(At(10 + AWAY_MINUTES));
    Assert::IsTrue(visits.Asking().has_value());
    AssertAt(At(0), Held(visits.Asking()).start);
    AssertAt(At(10), Held(visits.Asking()).end);
  }

  TEST_METHOD(FocusBackAfterTheAwayTimeEndsTheOldVisitAndBeginsANewOne)
  {
    // No tick in between: the end is found when focus comes back.
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Leave(At(4));
    visits.Attend(At(60));
    Assert::IsTrue(visits.InVisit());
    Assert::IsTrue(visits.Asking().has_value());
    AssertAt(At(4), Held(visits.Asking()).end);
    Assert::IsTrue(Held(visits.Asking()).endedBy == VisitEnd::LostFocus);

    visits.Activity(At(63));
    visits.Activity(At(67));
    visits.Leave(At(70));
    visits.Tick(At(70 + AWAY_MINUTES));
    const std::vector<Visit> finished = visits.TakeFinished();
    Assert::AreEqual(std::size_t{1}, finished.size(), L"the first visit's questions closed unanswered when the second ended");
    AssertAt(At(0), finished[0].start);
    Assert::IsTrue(finished[0].wantedThis == Answer::NotAnswered);
    AssertAt(At(60), Held(visits.Asking()).start);
  }

  // "Since {last visit}" counts from the end of the visit before this one (D426), through a launch between
  // them; none in a run's first visit.
  TEST_METHOD(TheTimeAwayIsKeptUntilANewRun)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    Assert::IsFalse(visits.LastAbsence().has_value(), L"the first visit of a run");
    visits.Leave(At(4));
    visits.Attend(At(5));
    Assert::IsFalse(visits.LastAbsence().has_value(), L"back so soon, the visit goes on");
    visits.Leave(At(6));
    visits.Attend(At(60));
    Assert::IsTrue(visits.LastAbsence() == GameApp::Absence{At(6).sim, At(60).sim});
    visits.ForgetLast();
    Assert::IsFalse(visits.LastAbsence().has_value());

    VisitTracker launched;
    launched.ResumeFrom(At(70).sim);
    launched.Attend(At(500));
    Assert::IsTrue(launched.LastAbsence() == GameApp::Absence{At(70).sim, At(500).sim});
  }

  TEST_METHOD(IdleEndsTheVisitAtItsLastInput)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Activity(At(1));
    visits.Activity(At(7));
    Assert::AreEqual(At(7 + IDLE_MINUTES).wallMilliseconds, Held(visits.NextCheckWallMilliseconds()));
    visits.Tick(At(7 + IDLE_MINUTES, -1));
    Assert::IsTrue(visits.InVisit());

    visits.Tick(At(7 + IDLE_MINUTES));
    Assert::IsFalse(visits.InVisit());
    Assert::IsFalse(visits.NextCheckWallMilliseconds().has_value());
    AssertAt(At(7), Held(visits.Asking()).end);
    Assert::IsTrue(Held(visits.Asking()).endedBy == VisitEnd::Idle);
  }

  TEST_METHOD(TheFirstInputAfterAnIdleEndBeginsANewVisit)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Activity(At(40));
    Assert::IsTrue(visits.InVisit(), L"the window kept its focus");
    Assert::IsTrue(visits.Asking().has_value());
    AssertAt(At(0), Held(visits.Asking()).end);
    Assert::IsTrue(Held(visits.Asking()).endedBy == VisitEnd::Idle);

    visits.Close(At(44));
    const std::vector<Visit> finished = visits.TakeFinished();
    Assert::AreEqual(std::size_t{2}, finished.size());
    AssertAt(At(40), finished[1].start);
    AssertAt(At(44), finished[1].end);
    Assert::IsTrue(finished[1].endedBy == VisitEnd::Closed);
  }

  TEST_METHOD(InputWithoutFocusBeginsNothing)
  {
    VisitTracker visits;
    visits.Activity(At(0));
    Assert::IsFalse(visits.InVisit());
    visits.Attend(At(1));
    visits.Leave(At(2));
    visits.Activity(At(20));
    Assert::IsFalse(visits.InVisit());
  }

  TEST_METHOD(ClosingWhileAwayEndsTheVisitWhenFocusWasLost)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Activity(At(4));
    visits.Activity(At(8));
    visits.Leave(At(10));
    visits.Close(At(12));
    const std::vector<Visit> finished = visits.TakeFinished();
    Assert::AreEqual(std::size_t{1}, finished.size());
    AssertAt(At(10), finished[0].end);
    Assert::IsTrue(finished[0].endedBy == VisitEnd::LostFocus);
    Assert::IsTrue(visits.TakeFinished().empty(), L"each visit is handed over once");
  }

  TEST_METHOD(BothAnswersCompleteTheRecord)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Activity(At(4));
    visits.Activity(At(8));
    visits.Leave(At(10));
    visits.Tick(At(20));
    visits.AnswerWantedThis(Answer::Yes);
    Assert::IsTrue(visits.Asking().has_value());
    Assert::IsTrue(visits.TakeFinished().empty());

    visits.AnswerWantsNext(Answer::No);
    Assert::IsFalse(visits.Asking().has_value());
    const std::vector<Visit> finished = visits.TakeFinished();
    Assert::AreEqual(std::size_t{1}, finished.size());
    Assert::IsTrue(finished[0].wantedThis == Answer::Yes);
    Assert::IsTrue(finished[0].wantsNext == Answer::No);
  }

  TEST_METHOD(NotNowCompletesTheRecordWithWhatWasAnswered)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Tick(At(IDLE_MINUTES));
    visits.AnswerWantsNext(Answer::Yes);
    visits.Dismiss();
    const std::vector<Visit> finished = visits.TakeFinished();
    Assert::AreEqual(std::size_t{1}, finished.size());
    Assert::IsTrue(finished[0].wantedThis == Answer::NotAnswered);
    Assert::IsTrue(finished[0].wantsNext == Answer::Yes);
  }

  TEST_METHOD(TheQuestionsAreAnsweredOneTapEach)
  {
    VisitTracker visits;
    visits.Attend(At(0));
    visits.Activity(At(4));
    visits.Activity(At(8));
    visits.Leave(At(10));
    visits.Tick(At(20));

    GameApp::VisitQuestionsScreen screen;
    NeuronClient::Ui ui(FakeMeasure);
    NeuronClient::DrawList draw;
    QuestionsFrame(ui, draw, screen, visits, {});
    Assert::IsTrue(draw.Texts().size() >= 5, L"the heading, the length, two questions and their buttons");

    // The first target is the first question's Yes.
    const std::vector<NeuronClient::InputEvent> yes = {Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Enter)};
    QuestionsFrame(ui, draw, screen, visits, yes);
    Assert::IsTrue(Held(visits.Asking()).wantedThis == Answer::Yes);
    Assert::IsTrue(Held(visits.Asking()).wantsNext == Answer::NotAnswered);

    // Focus moves on from the first Yes, through its No and the second Yes, to the second No.
    const std::vector<NeuronClient::InputEvent> no = {Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Tab),
                                                      Press(NeuronClient::Key::Tab), Press(NeuronClient::Key::Enter)};
    QuestionsFrame(ui, draw, screen, visits, no);
    Assert::IsFalse(visits.Asking().has_value());
    const std::vector<Visit> finished = visits.TakeFinished();
    Assert::AreEqual(std::size_t{1}, finished.size());
    Assert::IsTrue(finished[0].wantedThis == Answer::Yes);
    Assert::IsTrue(finished[0].wantsNext == Answer::No);
  }
};

} // namespace GameAppTests
