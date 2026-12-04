#include "pch.h"

#include "EventQueue.h"
#include "SaveArchive.h"
#include "SimTime.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using CommonLogic::SimDuration;
using CommonLogic::SimTime;
using GameLogic::EventKind;

namespace GameLogicTests
{

namespace
{

[[nodiscard]] std::vector<std::int64_t> DrainValues(GameLogic::EventQueue& _queue, SimTime _limit)
{
  std::vector<std::int64_t> values;
  while (const std::optional<GameLogic::Event> event = _queue.PopThrough(_limit))
  {
    values.push_back(event->value);
  }
  return values;
}

} // namespace

// MvpPlan S1.4: the order of events, ties broken by sequence, no event in the past, and a canceled
// event that does not fire.
TEST_CLASS(EventQueueTests)
{
public:
  TEST_METHOD(EventsFireInTimeOrder)
  {
    GameLogic::EventQueue queue;
    const SimTime now = SimTime::Start();
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(3), EventKind::PoolDelivery, 0, 3));
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(1), EventKind::PoolDelivery, 0, 1));
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(2), EventKind::PoolDelivery, 0, 2));

    Assert::IsTrue(DrainValues(queue, now + SimDuration::Days(1)) == std::vector<std::int64_t>{1, 2, 3});
    Assert::AreEqual(std::size_t{0}, queue.Size());
  }

  TEST_METHOD(TiesAreBrokenByTheOrderOfScheduling)
  {
    GameLogic::EventQueue queue;
    const SimTime now = SimTime::Start();
    const SimTime noon = now + SimDuration::Hours(12);
    for (std::int64_t value = 0; value < 5; ++value)
    {
      static_cast<void>(queue.Schedule(now, noon, EventKind::PoolDelivery, 0, value));
    }
    Assert::IsTrue(DrainValues(queue, noon) == std::vector<std::int64_t>{0, 1, 2, 3, 4});
  }

  TEST_METHOD(OnlyEventsDueByTheLimitArePopped)
  {
    GameLogic::EventQueue queue;
    const SimTime now = SimTime::Start();
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(1), EventKind::PoolDelivery, 0, 1));
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(2), EventKind::PoolDelivery, 0, 2));

    Assert::IsTrue(DrainValues(queue, now + SimDuration::Hours(1)) == std::vector<std::int64_t>{1});
    Assert::AreEqual(std::size_t{1}, queue.Size());
  }

  TEST_METHOD(AnEventInThePastIsRefused)
  {
    GameLogic::EventQueue queue;
    const SimTime now = SimTime::Start() + SimDuration::Hours(5);
    Assert::IsFalse(queue.Schedule(now, now - SimDuration::Milliseconds(1), EventKind::PoolDelivery, 0, 0).has_value());
    Assert::IsTrue(queue.Schedule(now, now, EventKind::PoolDelivery, 0, 0).has_value());
    Assert::AreEqual(std::size_t{1}, queue.Size());
  }

  TEST_METHOD(ACanceledEventDoesNotFire)
  {
    GameLogic::EventQueue queue;
    const SimTime now = SimTime::Start();
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(1), EventKind::PoolDelivery, 0, 1));
    const std::optional<GameLogic::EventHandle> doomed = queue.Schedule(now, now + SimDuration::Hours(2), EventKind::PoolDelivery, 0, 2);
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(3), EventKind::PoolDelivery, 0, 3));

    if (!doomed.has_value())
    {
      throw std::logic_error("An event in the future was refused.");
    }
    Assert::IsTrue(queue.Contains(*doomed));
    Assert::IsTrue(queue.Cancel(*doomed));
    Assert::IsFalse(queue.Contains(*doomed));
    Assert::IsFalse(queue.Cancel(*doomed));
    Assert::IsTrue(DrainValues(queue, now + SimDuration::Days(1)) == std::vector<std::int64_t>{1, 3});
  }

  TEST_METHOD(AQueueSurvivesASave)
  {
    GameLogic::EventQueue queue;
    const SimTime now = SimTime::Start();
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(2), EventKind::PoolRate, 4, -7));
    static_cast<void>(queue.Schedule(now, now + SimDuration::Hours(1), EventKind::PoolLow, 1, 0));
    const std::optional<GameLogic::EventHandle> gone = queue.Schedule(now, now + SimDuration::Hours(1), EventKind::PoolEmpty, 2, 0);
    Assert::IsTrue(gone.has_value() && queue.Cancel(*gone));

    auto writer = NeuronCore::SaveArchive::ForWriting();
    queue.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    GameLogic::EventQueue restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());

    // The restored queue holds the same events, and hands out the same sequence numbers after them.
    const std::optional<GameLogic::EventHandle> nextOriginal = queue.Schedule(now, now, EventKind::PoolDelivery, 0, 0);
    const std::optional<GameLogic::EventHandle> nextRestored = restored.Schedule(now, now, EventKind::PoolDelivery, 0, 0);
    Assert::IsTrue(nextOriginal.has_value() && nextOriginal == nextRestored);
    for (SimTime limit = now; limit <= now + SimDuration::Hours(3); limit += SimDuration::Hours(1))
    {
      while (const std::optional<GameLogic::Event> expected = queue.PopThrough(limit))
      {
        const std::optional<GameLogic::Event> actual = restored.PopThrough(limit);
        Assert::IsTrue(actual.has_value() && actual->Handle() == expected->Handle() && actual->kind == expected->kind &&
                       actual->subject == expected->subject && actual->value == expected->value);
      }
    }
    Assert::AreEqual(std::size_t{0}, restored.Size());
  }

  TEST_METHOD(AnUnknownKindIsRefusedOnLoad)
  {
    GameLogic::EventQueue queue;
    static_cast<void>(queue.Schedule(SimTime::Start(), SimTime::Start(), EventKind::PoolDelivery, 0, 0));
    auto writer = NeuronCore::SaveArchive::ForWriting();
    queue.Serialize(writer);

    // next sequence (8), count (8), time (8), sequence (8), then the kind.
    std::vector<std::byte> bytes = writer.Bytes();
    bytes[32] = std::byte{GameLogic::EVENT_KIND_COUNT};
    auto reader = NeuronCore::SaveArchive::ForReading(bytes);
    GameLogic::EventQueue restored;
    restored.Serialize(reader);
    Assert::IsFalse(reader.IsGood());
  }

  // ADR-006: the events are saved in firing order, so a save that has them in any other order,
  // or has one twice, did not come from this code.
  TEST_METHOD(EventsOutOfFiringOrderAreRefusedOnLoad)
  {
    GameLogic::EventQueue queue;
    static_cast<void>(queue.Schedule(SimTime::Start(), SimTime::Start() + SimDuration::Hours(1), EventKind::PoolDelivery, 0, 5));
    static_cast<void>(queue.Schedule(SimTime::Start(), SimTime::Start() + SimDuration::Hours(2), EventKind::PoolDelivery, 0, 7));
    auto writer = NeuronCore::SaveArchive::ForWriting();
    queue.Serialize(writer);

    // next sequence (8), count (8), then two events of 29 bytes each.
    constexpr std::ptrdiff_t FIRST = 16;
    constexpr std::ptrdiff_t SECOND = FIRST + 29;
    const std::vector<std::byte> written = writer.Bytes();
    Assert::AreEqual(std::size_t{SECOND + 29}, written.size());

    const auto header = written.begin();
    const auto first = written.begin() + FIRST;
    const auto second = written.begin() + SECOND;

    std::vector<std::byte> swapped(header, first);
    swapped.insert(swapped.end(), second, written.end());
    swapped.insert(swapped.end(), first, second);

    std::vector<std::byte> twice(header, second);
    twice.insert(twice.end(), first, second);

    const auto loads = [](std::vector<std::byte> _bytes)
    {
      auto reader = NeuronCore::SaveArchive::ForReading(std::move(_bytes));
      GameLogic::EventQueue restored;
      restored.Serialize(reader);
      return reader.IsGood() && restored.Size() == 2;
    };
    Assert::IsTrue(loads(written));
    Assert::IsFalse(loads(swapped));
    Assert::IsFalse(loads(twice));
  }
};

} // namespace GameLogicTests
