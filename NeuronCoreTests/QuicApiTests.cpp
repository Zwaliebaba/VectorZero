#include "pch.h"

#include "QuicApi.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronCoreTests
{

// These prove what ADR-003 depends on: that the MsQuic package restores, links and puts msquic.dll
// beside the binary on this platform, and that the operating system accepts the API.
TEST_CLASS(QuicApiTests)
{
public:
  TEST_METHOD(OpensAndClosesTheTable)
  {
    NeuronCore::QuicApi api;
    Assert::IsTrue(api.Open(), L"MsQuicOpen2 failed: msquic.dll is missing beside the test DLL, or the OS refused it.");
    Assert::IsTrue(api.IsOpen());
    Assert::IsNotNull(api.Table());

    api.Close();
    Assert::IsFalse(api.IsOpen());
    Assert::IsNull(api.Table());
  }

  TEST_METHOD(OpeningTwiceKeepsOneTable)
  {
    NeuronCore::QuicApi api;
    Assert::IsTrue(api.Open());
    const QUIC_API_TABLE* first = api.Table();

    Assert::IsTrue(api.Open());
    Assert::IsTrue(first == api.Table());
  }

  TEST_METHOD(ClosingAClosedTableDoesNothing)
  {
    NeuronCore::QuicApi api;
    api.Close();
    Assert::IsFalse(api.IsOpen());
  }
};

} // namespace NeuronCoreTests
