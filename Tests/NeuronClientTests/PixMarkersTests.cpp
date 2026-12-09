#include "pch.h"

#include "PixMarkers.h"

#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using NeuronClient::CpuScope;
using NeuronClient::GpuScope;
using NeuronClient::QueueScope;

namespace NeuronClientTests
{

// vstest has no PIX attached, so these prove only that the markers are harmless without it: that
// they begin and end, nest, and report. The markers are on in Debug and Release alike (ADR-046).
TEST_CLASS(PixMarkersTests)
{
public:
  TEST_METHOD(CpuScopesNestAndEnd)
  {
    int reached = 0;
    {
      const CpuScope outer("Tests.Outer");
      {
        const CpuScope middle("Tests.Middle");
        {
          const CpuScope inner("Tests.Inner");
          ++reached;
        }
        ++reached;
      }
      ++reached;
    }
    Assert::AreEqual(3, reached);
  }

  TEST_METHOD(ScopesEndInTurnWhenHeldInAnOptional)
  {
    // The renderer holds its draw group's event this way: reset, then emplace the next.
    std::optional<CpuScope> group;
    group.emplace("Tests.First");
    group.reset();
    group.emplace("Tests.Second");
    group.reset();
    Assert::IsFalse(group.has_value());
  }

  TEST_METHOD(NullCommandListAndQueueMarkNothing)
  {
    const CpuScope outer("Tests.Outer");
    {
      const GpuScope commands(nullptr, "Tests.Commands");
      const QueueScope queue(nullptr, "Tests.Queue");
    }
  }

  TEST_METHOD(CountersReport)
  {
    for (int frame = 0; frame < 3; ++frame)
    {
      NeuronClient::ReportCounter(L"Tests.Counter", static_cast<float>(frame));
    }
  }
};

} // namespace NeuronClientTests
