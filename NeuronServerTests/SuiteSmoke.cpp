#include "pch.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronServerTests
{

// vstest reports "no tests found" as a pass, so an empty suite would be a green tick over a library
// nobody exercised (AGENTS.md section 3). This placeholder is deleted when the first real test lands.
TEST_CLASS(SuiteSmoke)
{
public:
  TEST_METHOD(SuiteLoads)
  {
    Assert::IsTrue(true);
  }
};

} // namespace NeuronServerTests
