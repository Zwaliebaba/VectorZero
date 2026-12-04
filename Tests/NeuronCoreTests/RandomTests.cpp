#include "pch.h"

#include "Random.h"
#include "SaveArchive.h"

#include <array>
#include <cstdint>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronCoreTests
{

TEST_CLASS(RandomTests)
{
public:
  // The first six outputs of pcg32-demo in O'Neill's pcg-c-basic, seeded with state 42 and stream
  // 54: the published reference this generator has to reproduce (MvpPlan S1.6).
  TEST_METHOD(MatchesThePublishedReferenceSequence)
  {
    constexpr std::array<std::uint32_t, 6> REFERENCE = {0xA15C02B7, 0x7B47F409, 0xBA1D3330, 0x83D2F293, 0xBFA4784B, 0xCBED606E};

    NeuronCore::Random random(42, 54);
    for (const std::uint32_t expected : REFERENCE)
    {
      Assert::AreEqual(expected, random.Next());
    }
  }

  TEST_METHOD(SameSeedSameSequence)
  {
    NeuronCore::Random first(2026, 12);
    NeuronCore::Random second(2026, 12);
    for (int draw = 0; draw < 1000; ++draw)
    {
      Assert::AreEqual(first.Next(), second.Next());
    }
  }

  TEST_METHOD(DifferentStreamsDiffer)
  {
    NeuronCore::Random first(2026, 1);
    NeuronCore::Random second(2026, 2);
    int same = 0;
    for (int draw = 0; draw < 100; ++draw)
    {
      same += first.Next() == second.Next() ? 1 : 0;
    }
    Assert::IsTrue(same < 5);
  }

  TEST_METHOD(BelowStaysInRangeAndReachesEveryValue)
  {
    NeuronCore::Random random(7, 7);
    std::array<int, 6> seen{};
    for (int draw = 0; draw < 6000; ++draw)
    {
      const std::uint32_t face = random.Below(6);
      Assert::IsTrue(face < 6);
      ++seen[face];
    }
    for (const int count : seen)
    {
      Assert::IsTrue(count > 800 && count < 1200);
    }
  }

  TEST_METHOD(BelowZeroDrawsNothing)
  {
    NeuronCore::Random random(7, 7);
    const NeuronCore::Random before = random;
    Assert::AreEqual(0u, random.Below(0));
    Assert::IsTrue(random == before);
  }

  TEST_METHOD(ASavedGeneratorContinuesTheSameSequence)
  {
    NeuronCore::Random original(99, 3);
    for (int draw = 0; draw < 17; ++draw)
    {
      static_cast<void>(original.Next());
    }

    auto writer = NeuronCore::SaveArchive::ForWriting();
    original.Serialize(writer);
    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    NeuronCore::Random restored;
    restored.Serialize(reader);
    Assert::IsTrue(reader.IsGood() && reader.AtEnd());

    for (int draw = 0; draw < 100; ++draw)
    {
      Assert::AreEqual(original.Next(), restored.Next());
    }
  }

  TEST_METHOD(AnEvenIncrementIsRefused)
  {
    auto writer = NeuronCore::SaveArchive::ForWriting();
    std::uint64_t state = 1;
    std::uint64_t increment = 2;
    writer.Value(state);
    writer.Value(increment);

    auto reader = NeuronCore::SaveArchive::ForReading(writer.Bytes());
    NeuronCore::Random restored;
    restored.Serialize(reader);
    Assert::IsFalse(reader.IsGood());
  }
};

} // namespace NeuronCoreTests
